#include "netplay.h"
#include "coop.h"
#include <stdio.h>
#include "frame_pacer.h"
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <SDL.h>
#ifdef _WIN32
#include "platform/win32/volume_control.h"
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#include "assets/smw_assets.h"

#include "snes/ppu.h"

#include "types.h"
#include "smw_rtl.h"
#include "common_cpu_infra.h"
#include "config.h"
#include "util.h"
#include "smw_spc_player.h"
#include "screen_shape.h"
#include "smw_screen_shape.h"
#include "motion_interp.h"
#include "motion_ppu.h"
#include "smw_motion.h"
#include "smw_collect.h"
#include "smw_qol.h"
#include "qol_present.h"

#include "snes/snes.h"
#ifdef __SWITCH__
#include "switch_impl.h"
#endif

#include "assets/smw_assets.h"

typedef struct GamepadInfo {
  uint32 modifiers;
  SDL_JoystickID joystick_id;
  uint8 index;
  uint8 axis_buttons;
  uint16 last_cmd[kGamepadBtn_Count];
  Sint16 last_axis_x, last_axis_y;
} GamepadInfo;


static void SDLCALL AudioCallback(void *userdata, Uint8 *stream, int len);
static void LoadAssets();
static void SwitchDirectory();
static void RenderNumber(uint8 *dst, size_t pitch, int n, uint8 big);
static void OpenOneGamepad(int i);
static uint32 GetActiveControllers(void);
static void HandleVolumeAdjustment(int volume_adjustment);
static void HandleGamepadAxisInput(GamepadInfo *gi, int axis, Sint16 value);
static int RemapSdlButton(int button);
static void HandleGamepadInput(GamepadInfo *gi, int button, bool pressed);
static void HandleInput(int keyCode, int keyMod, bool pressed);
static void HandleCommand(uint32 j, bool pressed);
void OpenGLRenderer_Create(struct RendererFuncs *funcs);

bool g_debug_flag;
bool g_want_dump_memmap_flags;
bool g_new_ppu = true;
bool g_other_image = true;
struct SpcPlayer *g_spc_player;

static uint8_t g_pixels[256 * 4 * 240];
static uint8_t g_my_pixels[256 * 4 * 240];

// Screen shape: the canvas the game draws into this frame (sized from the window, grown
// on demand), and where it goes in the window.
static uint8_t *g_canvas;
static size_t g_canvas_size;
static ScreenShape g_shape = {
  .scale = 1, .canvas_width = 256, .canvas_height = 224,
  .picture_width = 256, .picture_height = 224, .dst_w = 256, .dst_h = 224,
};
SDL_Rect g_present_rect = { 0, 0, 256, 224 };

int g_got_mismatch_count;

enum {
  kDefaultFullscreen = 0,
  kMaxWindowScale = 10,
  kDefaultFreq = 44100,
  kDefaultChannels = 2,
  kDefaultSamples = 2048,
};

static const char kWindowTitle[] = "SMW";
static uint32 g_win_flags = SDL_WINDOW_RESIZABLE;
static SDL_Window *g_window;
static SDL_Renderer *g_renderer;

static uint8 g_paused, g_turbo, g_replay_turbo = true, g_cursor = true;
static bool g_rewind_held;  // the Rewind button is down (Rewind enhancement)
// MotionInterpolation = On and the renderer supports it (motion_interp.h).
static bool g_motion_on;
// Joypad buttons pressed since the last logic step (motion interpolation latches them, so
// a tap between two steps still reaches the game).
static uint32 g_input_latched;
static uint8 g_current_window_scale;
static uint32 g_input_state;
static bool g_display_perf;
static int g_curr_fps;
static int g_ppu_render_flags = 0;
static int g_snes_width, g_snes_height;
static int g_sdl_audio_mixer_volume = SDL_MIX_MAXVOLUME;
static struct RendererFuncs g_renderer_funcs;

static GamepadInfo g_gamepad[2];

extern Snes *g_snes;

void NORETURN Die(const char *error) {
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kWindowTitle, error, NULL);
  fprintf(stderr, "Error: %s\n", error);
  exit(1);
}

void Warning(const char *error) {
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, kWindowTitle, error, NULL);
  fprintf(stderr, "Warning: %s\n", error);
}

static GamepadInfo *GetGamepadInfo(SDL_JoystickID id) {
  return (g_gamepad[0].joystick_id == id) ? &g_gamepad[0] :
    (g_gamepad[1].joystick_id == id) ? &g_gamepad[1] : NULL;
}

void ChangeWindowScale(int scale_step) {
  if ((SDL_GetWindowFlags(g_window) & (SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MINIMIZED | SDL_WINDOW_MAXIMIZED)) != 0)
    return;
  int screen = SDL_GetWindowDisplayIndex(g_window);
  if (screen < 0) screen = 0;
  int max_scale = kMaxWindowScale;
  SDL_Rect bounds;
  int bt = -1, bl, bb, br;
  // note this takes into effect Windows display scaling, i.e., resolution is divided by scale factor
  if (SDL_GetDisplayUsableBounds(screen, &bounds) == 0) {
    // this call may take a while before it is reported by Windows (or not at all in my testing)
    if (SDL_GetWindowBordersSize(g_window, &bt, &bl, &bb, &br) != 0) {
      // guess based on Windows 10/11 defaults
      bl = br = bb = 1;
      bt = 31;
    }
    // Allow a scale level slightly above the max that fits on screen
    int mw = (bounds.w - bl - br + g_snes_width / 4) / g_snes_width;
    int mh = (bounds.h - bt - bb + g_snes_height / 4) / g_snes_height;
    max_scale = IntMin(mw, mh);
  }
  int new_scale = IntMax(IntMin(g_current_window_scale + scale_step, max_scale), 1);
  g_current_window_scale = new_scale;
  int w = new_scale * g_snes_width;
  int h = new_scale * g_snes_height;

  //SDL_RenderSetLogicalSize(g_renderer, w, h);
  SDL_SetWindowSize(g_window, w, h);
  if (bt >= 0) {
    // Center the window on top of the mouse
    int mx, my;
    SDL_GetGlobalMouseState(&mx, &my);
    int wx = IntMax(IntMin(mx - w / 2, bounds.x + bounds.w - bl - br - w), bounds.x + bl);
    int wy = IntMax(IntMin(my - h / 2, bounds.y + bounds.h - bt - bb - h), bounds.y + bt);
    SDL_SetWindowPosition(g_window, wx, wy);
  } else {
    SDL_SetWindowPosition(g_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  }
}

#define RESIZE_BORDER 20
static SDL_HitTestResult HitTestCallback(SDL_Window *win, const SDL_Point *pt, void *data) {
  uint32 flags = SDL_GetWindowFlags(win);
  if ((flags & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0 || (flags & SDL_WINDOW_FULLSCREEN) != 0)
    return SDL_HITTEST_NORMAL;

  if ((SDL_GetModState() & KMOD_CTRL) != 0)
    return SDL_HITTEST_DRAGGABLE;

  int w, h;
  SDL_GetWindowSize(win, &w, &h);

  if (pt->y < RESIZE_BORDER) {
    return (pt->x < RESIZE_BORDER) ? SDL_HITTEST_RESIZE_TOPLEFT :
      (pt->x >= w - RESIZE_BORDER) ? SDL_HITTEST_RESIZE_TOPRIGHT : SDL_HITTEST_RESIZE_TOP;
  } else if (pt->y >= h - RESIZE_BORDER) {
    return (pt->x < RESIZE_BORDER) ? SDL_HITTEST_RESIZE_BOTTOMLEFT :
      (pt->x >= w - RESIZE_BORDER) ? SDL_HITTEST_RESIZE_BOTTOMRIGHT : SDL_HITTEST_RESIZE_BOTTOM;
  } else {
    if (pt->x < RESIZE_BORDER) {
      return SDL_HITTEST_RESIZE_LEFT;
    } else if (pt->x >= w - RESIZE_BORDER) {
      return SDL_HITTEST_RESIZE_RIGHT;
    }
  }
  return SDL_HITTEST_NORMAL;
}

// Solves the screen shape from the drawable size. A minimised window keeps the last one.
static void UpdateScreenShape(void) {
  int w = 0, h = 0;
  if (g_config.output_method == kOutputMethod_OpenGL)
    SDL_GL_GetDrawableSize(g_window, &w, &h);
  else if (SDL_GetRendererOutputSize(g_renderer, &w, &h) != 0)
    w = h = 0;
  if (SDL_GetWindowFlags(g_window) & SDL_WINDOW_MINIMIZED)
    w = h = 0;
  bool smw = g_rtl_game_info->game_id == kGameID_SMW;
  int cap = smw ? kSmwScreenShapeNoCap : 0;
  // The overworld extends only its tiled border, never the playable area.
  bool sealed = Net_Playing() && !SmwScreenShape_IsOverworld();
  ScreenShape_Solve(w, h, sealed ? net_extra_x : cap, sealed ? net_extra_y : cap,
                    (ScreenShapeMode)g_config.screen_shape, &g_shape);
  g_snes_width = g_shape.picture_width;
  g_snes_height = g_shape.picture_height;
  g_present_rect = (SDL_Rect){ g_shape.dst_x, g_shape.dst_y, g_shape.dst_w, g_shape.dst_h };
}

static Ppu *ppu_for_dump(void) {
  return g_other_image ? g_my_ppu : g_snes->ppu;
}

static void DrawPpuFrameToCanvas(size_t cpitch, int ch) {
  memset(g_canvas, 0, cpitch * ch);
  Ppu *ppu = g_other_image ? g_my_ppu : g_snes->ppu;
  ppu->extended = false;
  ppu->extraLeftCur = ppu->extraRightCur = ppu->extraLeftRight = 0;
  ppu->marginRows = 0;
  ppu->renderPitch = (uint32)cpitch;
  ppu->renderBuffer = g_canvas + g_shape.extra_y * cpitch + g_shape.extra_x * 4;
  g_screen_extra_x = g_shape.extra_x;
  g_screen_extra_y = g_shape.extra_y;
  g_rtl_game_info->draw_ppu_frame();
}

// The canvas as ghost-FRAME-TAG.ppm in SMW_PROBE_GHOST_DUMP's folder.
static void WriteCanvasPpm(const char *tag, int cw, int ch) {
  char path[512];
  snprintf(path, sizeof(path), "%s/ghost-%d-%s.ppm", getenv("SMW_PROBE_GHOST_DUMP"), g_ghost_dump_frame, tag);
  FILE *f = fopen(path, "wb");
  if (!f)
    return;
  fprintf(f, "P6\n%d %d\n255\n", cw, ch);
  for (int i = 0; i < cw * ch; i++) {
    const uint8 *p = g_canvas + i * 4;  // BGRX
    uint8 rgb[3] = { p[2], p[1], p[0] };
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

void RtlDrawPpuFrame(uint8 *pixel_buffer, size_t pitch, uint32 render_flags) {
  // The game draws into a picture-sized canvas. A native frame lands in its middle and
  // the rest stays black; an extended frame (SMW levels) fills the margins.
  int cw = g_shape.picture_width, ch = g_shape.picture_height;
  size_t cpitch = (size_t)cw * 4;
  if (cpitch * ch > g_canvas_size) {
    free(g_canvas);
    g_canvas_size = cpitch * ch;
    g_canvas = malloc(g_canvas_size);
    if (!g_canvas)
      Die("out of memory for the canvas");
  }
  // Test aid (SMW_PROBE_GHOST_DUMP): the game side may ask for this frame drawn both ways.
  // A draw changes PPU, DMA, IRQ and RAM state (the status bar IRQ), so each draw starts
  // from the state saved before the first.
  static struct { Ppu ppu; Dma dma; bool irq_on; uint16 irq_line; uint8 ram[0x20000]; } *saved;
  bool dump = getenv("SMW_PROBE_GHOST_DUMP") != NULL;
  if (dump) {
    if (!saved && !(saved = malloc(sizeof(*saved))))
      Die("out of memory");
    saved->ppu = *ppu_for_dump(); saved->dma = *g_dma;
    saved->irq_on = g_snes->vIrqEnabled; saved->irq_line = g_snes->vTimer;
    memcpy(saved->ram, g_ram, sizeof(saved->ram));
  }
  DrawPpuFrameToCanvas(cpitch, ch);
  if (dump && g_ghost_dump_frame >= 0) {
    WriteCanvasPpm("after", cw, ch);
    for (int pass = 0; pass < 2; pass++) {
      *ppu_for_dump() = saved->ppu; *g_dma = saved->dma;
      g_snes->vIrqEnabled = saved->irq_on; g_snes->vTimer = saved->irq_line;
      memcpy(g_ram, saved->ram, sizeof(saved->ram));
      g_ghost_old_decode = pass == 0;
      DrawPpuFrameToCanvas(cpitch, ch);
      if (pass == 0)
        WriteCanvasPpm("before", cw, ch);
    }
    g_ghost_old_decode = false;
    g_ghost_dump_frame = -1;
  }

  for (int y = 0; y < ch; y++)
    memcpy((uint8 *)pixel_buffer + y * pitch, g_canvas + y * cpitch, cpitch);
}

// SMW_FRAME_LOG=FILE: one line per frame with the time each step took, for pacing work.
// Columns: frame, ms since start, frame interval, game update, PPU render + copy, present,
// sleep (all ms).
extern uint64 g_perf_game_ticks;
static SDL_threadID g_main_thread_id;
static uint64 PacerNow(void *ctx) { return SDL_GetPerformanceCounter(); }
static void PacerSleepMs(void *ctx, uint32_t ms) { SDL_Delay(ms); }
static void PacerYield(void *ctx) { SDL_Delay(0); }

static FILE *g_frame_log;
static uint64 g_frame_log_t0, g_frame_log_prev;
static double g_frame_log_render_ms, g_frame_log_present_ms;

static double FrameLogMs(uint64 a, uint64 b) {
  return (double)(b - a) * 1000.0 / (double)SDL_GetPerformanceFrequency();
}

static void DrawPpuFrameWithPerf(void) {
  uint64 frame_log_t = SDL_GetPerformanceCounter();
  UpdateScreenShape();
  int render_scale = PpuGetCurrentRenderScale(g_ppu, g_ppu_render_flags);
  uint8 *pixel_buffer = 0;
  int pitch = 0;

  g_renderer_funcs.BeginDraw(g_snes_width * render_scale,
                             g_snes_height * render_scale,
                             &pixel_buffer, &pitch);
  if (g_display_perf || g_config.display_perf_title) {
    static float history[64], average;
    static int history_pos;
    uint64 before = SDL_GetPerformanceCounter();
    RtlDrawPpuFrame(pixel_buffer, pitch, g_ppu_render_flags);
    uint64 after = SDL_GetPerformanceCounter();
    float v = (double)SDL_GetPerformanceFrequency() / (after - before);
    average += v - history[history_pos];
    history[history_pos] = v;
    history_pos = (history_pos + 1) & 63;
    g_curr_fps = average * (1.0f / 64);
  } else {
    RtlDrawPpuFrame(pixel_buffer, pitch, g_ppu_render_flags);
  }
  if (g_display_perf)
    RenderNumber(pixel_buffer + pitch * render_scale, pitch, g_curr_fps, render_scale == 4);

  if (g_got_mismatch_count)
    RenderNumber(pixel_buffer + pitch * render_scale, pitch, g_got_mismatch_count, render_scale == 4);

  uint64 frame_log_present = SDL_GetPerformanceCounter();
  g_renderer_funcs.EndDraw();
  g_frame_log_render_ms = FrameLogMs(frame_log_t, frame_log_present);
  g_frame_log_present_ms = FrameLogMs(frame_log_present, SDL_GetPerformanceCounter());
}

static SDL_mutex *g_audio_mutex;
static uint8 *g_audiobuffer, *g_audiobuffer_cur, *g_audiobuffer_end;
static int g_frames_per_block;
static uint8 g_audio_channels;
static SDL_AudioDeviceID g_audio_device;

// Ticks the main thread waited for the audio thread's lock this frame (frame log).
static uint64 g_apu_lock_wait_ticks;

void RtlApuLock(void) {
  if (SDL_TryLockMutex(g_audio_mutex) == 0)
    return;
  uint64 t = SDL_GetPerformanceCounter();
  SDL_LockMutex(g_audio_mutex);
  if (SDL_ThreadID() == g_main_thread_id)
    g_apu_lock_wait_ticks += SDL_GetPerformanceCounter() - t;
}

void RtlApuUnlock(void) {
  SDL_UnlockMutex(g_audio_mutex);
}

static void SDLCALL AudioCallback(void *userdata, Uint8 *stream, int len) {
  if (SDL_LockMutex(g_audio_mutex)) Die("Mutex lock failed!");
  while (len != 0) {
    if (g_audiobuffer_end - g_audiobuffer_cur == 0) {
      RtlRenderAudio((int16 *)g_audiobuffer, g_frames_per_block, g_audio_channels);
      g_audiobuffer_cur = g_audiobuffer;
      g_audiobuffer_end = g_audiobuffer + g_frames_per_block * g_audio_channels * sizeof(int16);
    }
    int n = IntMin(len, g_audiobuffer_end - g_audiobuffer_cur);
    if (g_sdl_audio_mixer_volume == SDL_MIX_MAXVOLUME) {
      memcpy(stream, g_audiobuffer_cur, n);
    } else {
      SDL_memset(stream, 0, n);
      SDL_MixAudioFormat(stream, g_audiobuffer_cur, AUDIO_S16, n, g_sdl_audio_mixer_volume);
    }
    g_audiobuffer_cur += n;
    stream += n;
    len -= n;
  }
  SDL_UnlockMutex(g_audio_mutex);
}


// State for sdl renderer
static SDL_Texture *g_texture;
static SDL_Rect g_sdl_renderer_rect;

static bool SdlRenderer_Init(SDL_Window *window) {
  if (g_config.shader)
    fprintf(stderr, "Warning: Shaders are supported only with the OpenGL backend\n");

  SDL_Renderer *renderer = SDL_CreateRenderer(g_window, -1,
                                              g_config.output_method == kOutputMethod_SDLSoftware ? SDL_RENDERER_SOFTWARE :
                                              SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (renderer == NULL) {
    printf("Failed to create renderer: %s\n", SDL_GetError());
    return false;
  }
  SDL_RendererInfo renderer_info;
  SDL_GetRendererInfo(renderer, &renderer_info);
  if (kDebugFlag) {
    printf("Supported texture formats:");
    for (Uint32 i = 0; i < renderer_info.num_texture_formats; i++)
      printf(" %s", SDL_GetPixelFormatName(renderer_info.texture_formats[i]));
    printf("\n");
  }
  g_renderer = renderer;
  // No logical size: the screen shape places the picture at integer scale itself.
  if (g_config.linear_filtering)
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "best");

  // The streaming texture is created at the first frame's size and grows with the window
  // (SdlRenderer_BeginDraw).
  return true;
}

static void SdlRenderer_Destroy(void) {
  SDL_DestroyTexture(g_texture);
  SDL_DestroyRenderer(g_renderer);
}

static int g_texture_w, g_texture_h;

static void SdlRenderer_BeginDraw(int width, int height, uint8 **pixels, int *pitch) {
  if (width > g_texture_w || height > g_texture_h) {
    if (g_texture)
      SDL_DestroyTexture(g_texture);
    g_texture_w = IntMax(width, g_texture_w);
    g_texture_h = IntMax(height, g_texture_h);
    g_texture = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
                                  g_texture_w, g_texture_h);
    if (g_texture == NULL)
      Die("Failed to create texture");
  }
  g_sdl_renderer_rect.w = width;
  g_sdl_renderer_rect.h = height;
  if (SDL_LockTexture(g_texture, &g_sdl_renderer_rect, (void **)pixels, pitch) != 0) {
    printf("Failed to lock texture: %s\n", SDL_GetError());
    return;
  }
}

static MotionPicture CurrentMotionPicture(void);

static void SdlRenderer_EndDraw(void) {
  //  uint64 before = SDL_GetPerformanceCounter();
  SDL_UnlockTexture(g_texture);
  //  uint64 after = SDL_GetPerformanceCounter();
  //  float v = (double)(after - before) / SDL_GetPerformanceFrequency();
  //  printf("%f ms\n", v * 1000);
  MotionPicture pic = CurrentMotionPicture();
  QolPresent_Before(g_renderer, &pic);  // enhancement picture options (CRT)
  SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 255);
  SDL_RenderClear(g_renderer);
  SDL_RenderCopy(g_renderer, g_texture, &g_sdl_renderer_rect, &g_present_rect);
  QolPresent_After(g_renderer, &pic);
  SDL_RenderPresent(g_renderer); // vsyncs to 60 FPS?
}

static const struct RendererFuncs kSdlRendererFuncs = {
  &SdlRenderer_Init,
  &SdlRenderer_Destroy,
  &SdlRenderer_BeginDraw,
  &SdlRenderer_EndDraw,
};


// Joypad state for the next logic step.
static uint32 PlainInputs(void) {
  // Clear gamepad inputs when joypad directional inputs to avoid wonkiness
  if (g_input_state & 0xf0)
    g_gamepad[0].axis_buttons = 0;
  if (g_input_state & 0xf0000)
    g_gamepad[1].axis_buttons = 0;
  return g_input_state | g_gamepad[0].axis_buttons | g_gamepad[1].axis_buttons << 12;
}

// Enhancement extra frames (MapSpeed): game frames run unseen before the next one, with
// the same input, while the game side asks for them.
static void RunExtraFrames(uint32 inputs, uint32 *frame_ctr);

// SMW_RAM_HASH_LOG=FILE: one line per logic step, "frame fnv1a64-of-RAM replaying", to
// check that presentation never changes the game's state (replaying = 1 while a replay
// feeds the input).
static void RamHashLog_Step(uint8 is_replay) {
  static FILE *f;
  static int enabled = -1;
  if (enabled < 0) {
    const char *path = getenv("SMW_RAM_HASH_LOG");
    f = path ? fopen(path, "w") : NULL;
    enabled = f != NULL;
  }
  if (!enabled)
    return;
  uint64 h = 0xcbf29ce484222325ull;
  for (size_t i = 0; i < 0x20000; i++)
    h = (h ^ g_ram[i]) * 0x100000001b3ull;
  fprintf(f, "%d %016llx %d\n", snes_frame_counter, (unsigned long long)h, is_replay);
  fflush(f);
}

static MotionPicture CurrentMotionPicture(void) {
  return (MotionPicture){ g_present_rect, g_shape.scale, g_shape.picture_width, g_shape.picture_height };
}

// Draws the current PPU state again for an in-between picture.
static void MotionRenderInBetween(uint8_t *buf, size_t pitch) {
  RtlDrawPpuFrame(buf, pitch, g_ppu_render_flags);
}

// One display refresh with motion interpolation: 0, 1 or 2 logic steps, each rendered as
// the plain path renders a frame, then one present (vsync).
static uint8 MotionRefresh(uint32 *frame_ctr) {
  MotionTick tick = MotionInterp_BeginRefresh();
  uint64 t0 = SDL_GetPerformanceCounter();
  g_apu_lock_wait_ticks = 0;
  g_snes->disableRender = false;
  uint8 is_replay = 0;
  uint64 update_ticks = 0, render_ticks = 0;
  for (int i = 0; i < tick.steps && MotionInterp_MayStep(&tick, i); i++) {
    uint64 a = SDL_GetPerformanceCounter();
    uint32 inputs = PlainInputs() | g_input_latched;
    g_input_latched = 0;
    RunExtraFrames(inputs, frame_ctr);
    is_replay = RtlRunFrame(inputs | GetActiveControllers());
    RamHashLog_Step(is_replay);
    (*frame_ctr)++;
    uint64 b = SDL_GetPerformanceCounter();
    UpdateScreenShape();
    MotionPicture pic = CurrentMotionPicture();
    size_t pitch;
    uint8 *buf = MotionInterp_StepBuffer(&pic, &pitch);
    RtlDrawPpuFrame(buf, pitch, g_ppu_render_flags);
    MotionInterp_StepRendered(&pic);
    update_ticks += b - a;
    render_ticks += SDL_GetPerformanceCounter() - b;
  }
  // The window can change between logic steps (live resize): every refresh uses its shape.
  UpdateScreenShape();
  MotionPicture pic = CurrentMotionPicture();
  MotionInterp_Present(&pic, tick, &MotionRenderInBetween);
  if (g_frame_log) {
    MotionLogInfo li = MotionInterp_LogInfo();
    const MotionClock *c = MotionInterp_Clock();
    // The plain path's ten columns (frame = refresh here; sleep = 0, vsync blocks in the
    // present), then: logic steps this refresh, alpha, present done (ms since start),
    // snaps (total), APU queue (logic frames), logic frames (total), in-between draw ms,
    // measured refresh Hz, resyncs, dropped steps, paced, planes drawn (-1 = the step
    // picture as is), why it was not blended, then debug: line 120 BG1 and line 100 BG2
    // (current H, previous H, whole px, screen px), then the in-between parts (ms): PPU
    // render with state copies, plane build, upload and draw, then sprite pixels in the
    // last shifted picture.
    const int *dbg = MotionPpu_Debug();
    fprintf(g_frame_log, "%u %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %02x %d %.4f %.3f %u %d %u %.3f %.3f %u %u %d %d %s %d %d %d %d %d %d %d %d %.3f %.3f %.3f %d\n",
            (unsigned)c->refreshes, FrameLogMs(g_frame_log_t0, t0), FrameLogMs(g_frame_log_prev, li.presented_at),
            FrameLogMs(0, update_ticks), FrameLogMs(0, render_ticks), li.present_ms, 0.0,
            FrameLogMs(0, g_perf_game_ticks), FrameLogMs(0, g_apu_lock_wait_ticks), g_ram[0x100],
            tick.steps, tick.snap ? 1.0 : tick.alpha, FrameLogMs(g_frame_log_t0, li.presented_at), li.snaps,
            RtlApuQueueSize(), *frame_ctr, li.interp_ms, li.refresh_hz, c->resyncs, c->dropped_steps, li.paced,
            li.planes, li.snap_reason ? li.snap_reason : "-", dbg[0], dbg[1], dbg[2], dbg[3], dbg[4], dbg[5], dbg[6], dbg[7],
            li.inbetween_render_ms, li.planes_ms, li.draw_ms, MotionPpu_ObjPixels());
    g_frame_log_prev = li.presented_at;
  }
  return is_replay;
}

// Motion interpolation needs the SDL renderer (it draws the picture in layers).
static bool StartMotionInterp(SDL_Window *window) {
  if (g_config.output_method == kOutputMethod_OpenGL) {
    fprintf(stderr, "MotionInterpolation needs OutputMethod = SDL; running without it\n");
    return false;
  }
  SDL_DisplayMode mode;
  int display = SDL_GetWindowDisplayIndex(window);
  double hz = SDL_GetCurrentDisplayMode(display < 0 ? 0 : display, &mode) == 0 ? mode.refresh_rate : 0;
  fprintf(stderr, "Motion interpolation on: display %d Hz, logic %.4f Hz\n", (int)hz, kMotionLogicHz);
  MotionPpu_SetCanvas(&g_canvas);
  MotionInterp_SetPresentHooks(&QolPresent_Before, &QolPresent_After);
  return MotionInterp_Init(g_renderer, hz);
}

// The options menu turns motion interpolation on or off during play (once started, it
// stays ready). False when it cannot run (the OpenGL output).
bool Frontend_SetMotionInterpolation(bool on) {
  static bool ready;
  if (on && !ready && !g_motion_on)
    ready = StartMotionInterp(g_window);
  ready |= g_motion_on;
  bool was_on = g_motion_on;
  g_motion_on = on && ready;
  MotionInterp_Reset();
  if (g_motion_on && !was_on)
    MotionInterp_StateRestored();  // the steps it saw last are from before it was off
  return g_motion_on == on;
}

void MkDir(const char *s) {
#if defined(_WIN32)
  _mkdir(s);
#else
  mkdir(s, 0755);
#endif
}

// Command line: [--config FILE] [--debug] [--screen-shape MODE] [--motion-interpolation
// MODE] [--<enhancement> [VALUE] (qol.c)] [ROM]. Reads the config (FILE, or smw.ini found
// near the working folder). Returns the ROM path, or NULL.
static const char *ParseCommandLine(int argc, char **argv) {
  argc--, argv++;
  const char *config_file = NULL;
  if (argc >= 2 && strcmp(argv[0], "--config") == 0) {
    config_file = argv[1];
    argc -= 2, argv += 2;
  } else {
    SwitchDirectory();
  }
  if (argc >= 1 && strcmp(argv[0], "--debug") == 0) {
    g_debug_flag = true;
    argc -= 1, argv += 1;
  }
  // One-launch overrides of the ini, in any order: --screen-shape fill|original,
  // --motion-interpolation on|off, and --collect-<key> VALUE for each [Collectibles] key
  // (--collect-coins ghost).
  const char *screen_shape_arg = NULL, *motion_arg = NULL;
  char *collect_args[16];
  int collect_n = 0;
  bool coop = false;
  while (argc >= 1) {
    char msg[128];
    int used = Net_Arg(argc, argv);
    if (!used) used = Qol_TakeFlag(argc, argv, msg, sizeof(msg));  // [Enhancements] flags
    if (used < 0)
      Die(msg);
    if (used > 0) {
      argc -= used, argv += used;
      continue;
    }
    if (strcmp(argv[0], "--coop") == 0) {
      coop = true;
      argc--, argv++;
      continue;
    }
    if (argc < 2)
      break;
    if (strcmp(argv[0], "--screen-shape") == 0) {
      screen_shape_arg = argv[1];
    } else if (strcmp(argv[0], "--motion-interpolation") == 0) {
      motion_arg = argv[1];
    } else if (strncmp(argv[0], "--collect-", 10) == 0 && collect_n < 16) {
      collect_args[collect_n++] = argv[0] + 10;
      collect_args[collect_n++] = argv[1];
    } else {
      break;
    }
    argc -= 2, argv += 2;
  }
  ParseConfigFile(config_file);
  Qol_ApplyFlags();
  g_coop_enabled |= coop;
  if (screen_shape_arg) {
    ScreenShapeMode m;
    if (!ScreenShape_ParseMode(screen_shape_arg, &m))
      Die("--screen-shape takes Fill or Original");
    g_config.screen_shape = (uint8)m;
  }
  for (int i = 0; i < collect_n; i += 2) {
    if (!ConfigSetCollectible(collect_args[i], collect_args[i + 1])) {
      char msg[128];
      snprintf(msg, sizeof(msg), "--collect-%s: bad key or value %s", collect_args[i], collect_args[i + 1]);
      Die(msg);
    }
  }
  if (motion_arg && !ParseBool(motion_arg, &g_config.motion_interpolation))
    Die("--motion-interpolation takes On or Off");
  return argv[0];
}

// Picture, window and audio settings from the config, with out-of-range values reset.
static void ApplyConfig(void) {
  g_gamepad[0].joystick_id = g_gamepad[1].joystick_id = -1;
  g_snes_width = (g_config.extended_aspect_ratio * 2 + 256);
  g_snes_height = 224;// (g_config.extend_y ? 240 : 224);
  g_ppu_render_flags = g_config.new_renderer * kPpuRenderFlags_NewRenderer |
    //    g_config.enhanced_mode7 * kPpuRenderFlags_4x4Mode7 |
    g_config.extend_y * kPpuRenderFlags_Height240 |
    g_config.no_sprite_limits * kPpuRenderFlags_NoSpriteLimits;

  if (g_config.fullscreen == 1)
    g_win_flags ^= SDL_WINDOW_FULLSCREEN_DESKTOP;
  else if (g_config.fullscreen == 2)
    g_win_flags ^= SDL_WINDOW_FULLSCREEN;

  // Window scale (1=100%, 2=200%, 3=300%, etc.)
  g_current_window_scale = (g_config.window_scale == 0) ? 2 : IntMin(g_config.window_scale, kMaxWindowScale);

  // audio_freq: Use common sampling rates (see user config file. values higher than 48000 are not supported.)
  if (g_config.audio_freq < 11025 || g_config.audio_freq > 48000)
    g_config.audio_freq = kDefaultFreq;

  // Currently, the SPC/DSP implementation only supports up to stereo.
  if (g_config.audio_channels < 1 || g_config.audio_channels > 2)
    g_config.audio_channels = kDefaultChannels;

  // audio_samples: power of 2
  if (g_config.audio_samples <= 0 || ((g_config.audio_samples & (g_config.audio_samples - 1)) != 0))
    g_config.audio_samples = kDefaultSamples;
}

// Loads the ROM (when given) and starts the SNES. False when there is no ROM to run.
static bool StartSnes(const char *rom_path) {
  if (rom_path) {
    size_t size;
    kRom = ReadWholeFile(rom_path, &size);
    kRom_SIZE = (uint32)size;
    if (!kRom)
      goto error_reading;
  }

  Snes *snes = SnesInit(kRom, kRom_SIZE);
  if (snes && g_rtl_game_info->game_id == kGameID_SMW) {
    g_rtl_want_mine_only = &SmwQol_WantMineOnly;  // screen shape's choice, then the enhancements'
    SmwQol_Init(g_rtl_game_info->title);
    MotionPpu_SetOwnerFunc(&SmwMotion_Owners);
    SmwCollect_Init(g_rtl_game_info->title);
  }
  if (snes == NULL) {
error_reading:;
#ifdef __SWITCH__
    ThrowMissingROM();
#else
    char buf[256];
    snprintf(buf, sizeof(buf), "unable to load rom");
    Die(buf);
#endif
    return false;
  }
  return true;
}

// The SPC player and the audio device. False when the device does not open.
static bool StartAudio(void) {
  g_audio_mutex = SDL_CreateMutex();
  if (!g_audio_mutex) Die("No mutex");

  if (g_rtl_game_info->game_id == kGameID_SMB1 ||
      g_rtl_game_info->game_id == kGameID_SMBLL)
    g_spc_player = SmasSpcPlayer_Create();
  else if (g_rtl_game_info->game_id == kGameID_SMW)
    g_spc_player = SmwSpcPlayer_Create();

  g_spc_player->initialize(g_spc_player);

  bool enable_audio = true;
  if (enable_audio) {
    SDL_AudioSpec want = { 0 }, have;
    want.freq = g_config.audio_freq;
    want.format = AUDIO_S16;
    want.channels = 2;
    want.samples = g_config.audio_samples;
    want.callback = &AudioCallback;
    g_audio_device = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (g_audio_device == 0) {
      printf("Failed to open audio device: %s\n", SDL_GetError());
      return false;
    }
    g_audio_channels = 2;
    g_frames_per_block = (534 * have.freq) / 32000;
    g_audiobuffer = (uint8 *)calloc(g_frames_per_block * have.channels * sizeof(int16), 1);
  }
  return true;
}

// Handles the pending SDL events. False when the window closes.
static bool PollEvents(void) {
  bool running = true;
  GamepadInfo *gi;
  SDL_Event event;

  while (SDL_PollEvent(&event)) {
    switch (event.type) {
    case SDL_CONTROLLERDEVICEADDED:
      OpenOneGamepad(event.cdevice.which);
      break;
    case SDL_CONTROLLERDEVICEREMOVED:
      gi = GetGamepadInfo(event.cdevice.which);
      if (gi) {
        memset(gi, 0, sizeof(GamepadInfo));
        gi->joystick_id = -1;
      }
      break;
    case SDL_CONTROLLERAXISMOTION:
      gi = GetGamepadInfo(event.caxis.which);
      if (gi)
        HandleGamepadAxisInput(gi, event.caxis.axis, event.caxis.value);
      break;
    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP: {
      gi = GetGamepadInfo(event.cbutton.which);
      if (gi) {
        int b = RemapSdlButton(event.cbutton.button);
        if (b >= 0)
          HandleGamepadInput(gi, b, event.type == SDL_CONTROLLERBUTTONDOWN);
      }
      break;
    }
    case SDL_MOUSEWHEEL:
      if (SDL_GetModState() & KMOD_CTRL && event.wheel.y != 0)
        ChangeWindowScale(event.wheel.y > 0 ? 1 : -1);
      break;
    case SDL_MOUSEBUTTONDOWN:
      if (event.button.button == SDL_BUTTON_LEFT && event.button.state == SDL_PRESSED && event.button.clicks == 2) {
        if ((g_win_flags & SDL_WINDOW_FULLSCREEN_DESKTOP) == 0 && (g_win_flags & SDL_WINDOW_FULLSCREEN) == 0 && SDL_GetModState() & KMOD_SHIFT) {
          g_win_flags ^= SDL_WINDOW_BORDERLESS;
          SDL_SetWindowBordered(g_window, (g_win_flags & SDL_WINDOW_BORDERLESS) == 0 ? SDL_TRUE : SDL_FALSE);
        }
      }
      break;
    case SDL_KEYDOWN:
      HandleInput(event.key.keysym.sym, event.key.keysym.mod, true);
      break;
    case SDL_KEYUP:
      HandleInput(event.key.keysym.sym, event.key.keysym.mod, false);
      break;
    case SDL_QUIT:
      running = false;
      break;
    }
  }
  return running;
}

// Enhancement fast-forward (SkipTally): while the game asks for it, run its frames back to
// back with no picture and no pacing (at most kMaxFastForward per call), then snap the
// motion interpolation to the new picture.
static void RunFastForward(uint32 *frame_ctr) {
  enum { kMaxFastForward = 2000 };
  for (int n = 0; n < kMaxFastForward && SmwQol_WantFastForward(); n++) {
    RamHashLog_Step(RtlRunFrame(PlainInputs() | GetActiveControllers()));
    (*frame_ctr)++;
  }
  if (g_motion_on) {
    MotionInterp_Reset();
    MotionInterp_StateRestored();  // the steps before it are not this picture's neighbours
  }
}

static void RunExtraFrames(uint32 inputs, uint32 *frame_ctr) {
  if (g_rtl_game_info->game_id != kGameID_SMW)
    return;
  for (int n = SmwQol_ExtraFrames(); n > 0 && SmwQol_ExtraFrames() > 0; n--) {
    RamHashLog_Step(RtlRunFrame(inputs | GetActiveControllers()));
    (*frame_ctr)++;
  }
}

typedef struct PlainLoop {
  FramePacer pacer;
  uint32 frame_ctr;
  bool has_bug_in_title;
  uint8 last_is_replay;
  bool rewinding;
} PlainLoop;

// Rewind enhancement: while the button is held, each shown frame is the state before (the
// game does not run); letting go resumes from it.
static bool RunRewindFrame(PlainLoop *loop) {
  bool want = g_qol.rewind && g_rewind_held && g_rtl_game_info->game_id == kGameID_SMW;
  if (!want) {
    if (loop->rewinding)
      SmwQolRewind_Resume();
    loop->rewinding = false;
    return false;
  }
  loop->rewinding = true;
  if (g_motion_on)
    MotionInterp_Reset();  // snap to the loaded picture
  if (SmwQolRewind_StepBack() && g_motion_on)
    MotionInterp_StateRestored();
  DrawPpuFrameWithPerf();
  if (!g_config.disable_frame_delay)
    FramePacer_Wait(&loop->pacer);
  return true;
}

// One frame of the 60 fps loop: input, one logic step, the picture, then the pacer.
static void RunPlainFrame(PlainLoop *loop) {
  uint32 inputs = PlainInputs();
  uint64 frame_log_start = SDL_GetPerformanceCounter();
  g_frame_log_render_ms = g_frame_log_present_ms = 0;
  g_apu_lock_wait_ticks = 0;
  RunExtraFrames(inputs, &loop->frame_ctr);
  uint8 is_replay = RtlRunFrame(inputs | GetActiveControllers());
  loop->last_is_replay = is_replay;
  RamHashLog_Step(is_replay);
  double frame_log_update_ms = FrameLogMs(frame_log_start, SDL_GetPerformanceCounter());
  double frame_log_sleep_ms = 0;

  loop->frame_ctr++;
  g_snes->disableRender = (g_turbo ^ (is_replay & g_replay_turbo)) && (loop->frame_ctr & (g_turbo ? 0xf : 0x7f)) != 0;
  // Test aid, off unless set: SMW_TEST_NO_DRAW=A:B runs game frames A..B without drawing
  // them, as Turbo and fast-forward do, at an exact frame.
  static int no_draw_a = -2, no_draw_b;
  if (no_draw_a == -2 && !(getenv("SMW_TEST_NO_DRAW") && sscanf(getenv("SMW_TEST_NO_DRAW"), "%d:%d", &no_draw_a, &no_draw_b) == 2))
    no_draw_a = -1;
  if (snes_frame_counter >= no_draw_a && snes_frame_counter <= no_draw_b)
    g_snes->disableRender = true;

  if (!g_snes->disableRender)
    DrawPpuFrameWithPerf();

  bool want_bug_in_title = (g_got_mismatch_count != 0);
  if (want_bug_in_title != loop->has_bug_in_title) {
    loop->has_bug_in_title = want_bug_in_title;
    char title[60];
    if (want_bug_in_title) {
      snprintf(title, sizeof(title), "%s | BUG FOUND!", kWindowTitle);
      SDL_SetWindowTitle(g_window, title);
    } else {
      SDL_SetWindowTitle(g_window, kWindowTitle);
    }
  }

  // if vsync isn't working, delay manually
  // 60 fps on the high-resolution counter (upstream slept 17, 17, 16 whole ms on
  // SDL_GetTicks, which gave +-1 ms of frame-to-frame jitter).
  if (!g_snes->disableRender && !g_config.disable_frame_delay)
    frame_log_sleep_ms = FrameLogMs(0, FramePacer_Wait(&loop->pacer));
  else
    FramePacer_Reset(&loop->pacer);
  if (g_frame_log) {
    uint64 now = SDL_GetPerformanceCounter();
    // Extra columns: game part of the update, main-thread wait for the audio lock (ms),
    // and the game mode byte (SMW: $0100).
    fprintf(g_frame_log, "%u %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %02x\n", loop->frame_ctr, FrameLogMs(g_frame_log_t0, frame_log_start),
            FrameLogMs(g_frame_log_prev, now), frame_log_update_ms, g_frame_log_render_ms, g_frame_log_present_ms,
            frame_log_sleep_ms, FrameLogMs(0, g_perf_game_ticks), FrameLogMs(0, g_apu_lock_wait_ticks), g_ram[0x100]);
    g_frame_log_prev = now;
  }
}

#ifdef NETPLAY
static bool PresentWait(unsigned seconds) {
  if (!net_guest) { DrawPpuFrameWithPerf(); return PollEvents(); }
  if (!PollEvents() || ((g_input_state | g_input_latched) & 1)) return false;  // mapped B
  g_input_latched = 0;
  UpdateScreenShape();
  uint8 *pixels = NULL;
  int pitch;
  g_renderer_funcs.BeginDraw(g_snes_width, g_snes_height, &pixels, &pitch);
  if (!pixels) Die("Failed to draw waiting screen");
  SmwQolMenu_DrawWait(pixels, pitch, g_snes_width, g_snes_height, net_guest, seconds);
  g_renderer_funcs.EndDraw();
  return true;
}
#endif

#undef main
int main(int argc, char** argv) {
#ifdef __SWITCH__
  SwitchImpl_Init();
#endif
  const char *rom_path = ParseCommandLine(argc, argv);

  Net_Config();
  LoadAssets();
  ApplyConfig();

  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");

  // set up SDL
  if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
    printf("Failed to init SDL: %s\n", SDL_GetError());
    return 1;
  }

  bool custom_size = g_config.window_width != 0 && g_config.window_height != 0;
  int window_width = custom_size ? g_config.window_width : g_current_window_scale * g_snes_width;
  int window_height = custom_size ? g_config.window_height : g_current_window_scale * g_snes_height;

  if (g_config.output_method == kOutputMethod_OpenGL) {
    g_win_flags |= SDL_WINDOW_OPENGL;
    OpenGLRenderer_Create(&g_renderer_funcs);
  } else {
    g_renderer_funcs = kSdlRendererFuncs;
  }

  if (!StartSnes(rom_path))
    return 1;

  SDL_Window *window = SDL_CreateWindow(kWindowTitle, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, window_width, window_height, g_win_flags);
  if(window == NULL) {
    printf("Failed to create window: %s\n", SDL_GetError());
    return 1;
  }
  g_window = window;
  SDL_SetWindowHitTest(window, HitTestCallback, NULL);

  if (!g_renderer_funcs.Initialize(window))
    return 1;

  g_motion_on = g_config.motion_interpolation && StartMotionInterp(window);

  if (!StartAudio())
    return 1;

  PpuBeginDrawing(g_snes->ppu, g_pixels, 256 * 4, 0);
  PpuBeginDrawing(g_my_ppu, g_my_pixels, 256 * 4, 0);

  if (g_config.save_playthrough)
    MkDir("playthrough");
  if (!net_guest) MkDir("saves");
    
  if (!net_guest) RtlReadSram();
  for (int i = 0; i < SDL_NumJoysticks(); i++)
    OpenOneGamepad(i);
  if (net_active) {
    UpdateScreenShape();
    Net_Start(&g_shape, kRom, kRom_SIZE, PresentWait);
    UpdateScreenShape();
  }

  if (g_config.autosave)
    HandleCommand(kKeys_Load + 0, true);

  if (getenv("SMW_FRAME_LOG")) {
    g_frame_log = fopen(getenv("SMW_FRAME_LOG"), "w");
    g_frame_log_t0 = g_frame_log_prev = SDL_GetPerformanceCounter();
  }
  bool running = true;
  g_main_thread_id = SDL_ThreadID();
  // SMW_PACE_FPS=N runs the game at N frames per second (test harness slow motion).
  int pace_fps = getenv("SMW_PACE_FPS") ? atoi(getenv("SMW_PACE_FPS")) : 60;
  PlainLoop loop = { .frame_ctr = 0, .has_bug_in_title = false, .last_is_replay = 0 };
  FramePacer_Init(&loop.pacer, (FramePacerClock){ PacerNow, PacerSleepMs, PacerYield, NULL, SDL_GetPerformanceFrequency() },
                  pace_fps >= 1 && pace_fps <= 240 ? pace_fps : 60);
  uint8 audiopaused = true;

  while (running) {
    running = PollEvents();
    if (!running && net_active) break;

    if (g_paused != audiopaused) {
      audiopaused = g_paused;
      if (g_audio_device)
        SDL_PauseAudioDevice(g_audio_device, audiopaused);
    }

    if (g_paused) {
      SDL_Delay(16);
      FramePacer_Reset(&loop.pacer);
      if (g_motion_on)
        MotionInterp_Reset();
      continue;
    }

    if (RunRewindFrame(&loop))
      continue;

    if (g_rtl_game_info->game_id == kGameID_SMW && SmwQol_WantFastForward()) {
      RunFastForward(&loop.frame_ctr);
      FramePacer_Reset(&loop.pacer);
    }

    // Motion interpolation presents every refresh; turbo and turbo replays keep the plain path.
    if (g_motion_on && !g_turbo && !(loop.last_is_replay && g_replay_turbo)) {
      loop.last_is_replay = MotionRefresh(&loop.frame_ctr);
      FramePacer_Reset(&loop.pacer);
      continue;
    }
    if (g_motion_on)
      MotionInterp_Reset();

    RunPlainFrame(&loop);
  }

  if (g_config.autosave)
    HandleCommand(kKeys_Save + 0, true);

  Net_Close();
  // clean sdl
  SDL_PauseAudioDevice(g_audio_device, 1);
  SDL_CloseAudioDevice(g_audio_device);
  SDL_DestroyMutex(g_audio_mutex);
  free(g_audiobuffer);

  g_renderer_funcs.Destroy();

#ifdef __SWITCH__
  SwitchImpl_Exit();
#endif

  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}

static void RenderDigit(uint8 *dst, size_t pitch, int digit, uint32 color, bool big) {
  static const uint8 kFont[] = {
    0x1c, 0x36, 0x63, 0x63, 0x63, 0x63, 0x63, 0x63, 0x36, 0x1c,
    0x18, 0x1c, 0x1e, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x7e,
    0x3e, 0x63, 0x60, 0x30, 0x18, 0x0c, 0x06, 0x03, 0x63, 0x7f,
    0x3e, 0x63, 0x60, 0x60, 0x3c, 0x60, 0x60, 0x60, 0x63, 0x3e,
    0x30, 0x38, 0x3c, 0x36, 0x33, 0x7f, 0x30, 0x30, 0x30, 0x78,
    0x7f, 0x03, 0x03, 0x03, 0x3f, 0x60, 0x60, 0x60, 0x63, 0x3e,
    0x1c, 0x06, 0x03, 0x03, 0x3f, 0x63, 0x63, 0x63, 0x63, 0x3e,
    0x7f, 0x63, 0x60, 0x60, 0x30, 0x18, 0x0c, 0x0c, 0x0c, 0x0c,
    0x3e, 0x63, 0x63, 0x63, 0x3e, 0x63, 0x63, 0x63, 0x63, 0x3e,
    0x3e, 0x63, 0x63, 0x63, 0x7e, 0x60, 0x60, 0x60, 0x30, 0x1e,
  };
  const uint8 *p = kFont + digit * 10;
  if (!big) {
    for (int y = 0; y < 10; y++, dst += pitch) {
      int v = *p++;
      for (int x = 0; v; x++, v >>= 1) {
        if (v & 1)
          ((uint32 *)dst)[x] = color;
      }
    }
  } else {
    for (int y = 0; y < 10; y++, dst += pitch * 2) {
      int v = *p++;
      for (int x = 0; v; x++, v >>= 1) {
        if (v & 1) {
          ((uint32 *)dst)[x * 2 + 1] = ((uint32 *)dst)[x * 2] = color;
          ((uint32 *)(dst + pitch))[x * 2 + 1] = ((uint32 *)(dst + pitch))[x * 2] = color;
        }
      }
    }
  }
}


static void RenderNumber(uint8 *dst, size_t pitch, int n, uint8 big) {
  char buf[32], *s;
  int i;
  sprintf(buf, "%d", n);
  for (s = buf, i = 2 * 4; *s; s++, i += 8 * 4)
    RenderDigit(dst + ((pitch + i + 4) << big), pitch, *s - '0', 0x404040, big);
  for (s = buf, i = 2 * 4; *s; s++, i += 8 * 4)
    RenderDigit(dst + (i << big), pitch, *s - '0', 0xffffff, big);
}

// A load or a replay restores the state: interpolated pictures must not show the one before.
static void RestoreState(int cmd, int slot) {
  RtlSaveLoad(cmd, slot);
  if (g_motion_on)
    MotionInterp_StateRestored();
}

static void HandleCommand(uint32 j, bool pressed) {
  static const uint8 kKbdRemap[] = { 4, 5, 6, 7, 2, 3, 8, 0, 9, 1, 10, 11 };
  if (j < kKeys_Controls)
    return;

  if (j <= kKeys_Controls_Last) {
    uint32 m = 1 << kKbdRemap[j - kKeys_Controls];
    g_input_state = pressed ? (g_input_state | m) : (g_input_state & ~m);
    g_input_latched |= pressed ? m : 0;
    return;
  }

  if (j <= kKeys_ControlsP2_Last) {
    uint32 m = 0x1000 << kKbdRemap[j - kKeys_ControlsP2];
    g_input_state = pressed ? (g_input_state | m) : (g_input_state & ~m);
    g_input_latched |= pressed ? m : 0;
    return;
  }

  if (net_active && !Net_Command(j)) return;
  if (j == kKeys_Turbo) {
    g_turbo = pressed;
    return;
  }
  if (j == kKeys_Rewind) {
    g_rewind_held = pressed;
    return;
  }

  if (!pressed)
    return;
  if (j <= kKeys_Load_Last) {
    RestoreState(kSaveLoad_Load, j - kKeys_Load);
  } else if (j <= kKeys_Save_Last) {
    RtlSaveLoad(kSaveLoad_Save, j - kKeys_Save);
  } else if (j <= kKeys_Replay_Last) {
    RestoreState(kSaveLoad_Replay, j - kKeys_Replay);
  } else if (j <= kKeys_LoadRef_Last) {
    RestoreState(kSaveLoad_Load, 256 + j - kKeys_LoadRef);
  } else if (j <= kKeys_ReplayRef_Last) {
    RestoreState(kSaveLoad_Replay, 256 + j - kKeys_ReplayRef);
  } else {
    switch (j) {
    case kKeys_CheatLife: RtlCheat('w'); break;
    case kKeys_CheatJump: RtlCheat('q'); break;
    case kKeys_ToggleWhichFrame:
      g_other_image = !g_other_image;
      printf("Image=%d\n", g_other_image);
      break;
    case kKeys_ClearKeyLog: RtlClearKeyLog(); break;
    case kKeys_StopReplay: RtlStopReplay(); break;
    case kKeys_Fullscreen:
      g_win_flags ^= SDL_WINDOW_FULLSCREEN_DESKTOP;
      SDL_SetWindowFullscreen(g_window, g_win_flags & SDL_WINDOW_FULLSCREEN_DESKTOP);
      g_cursor = !g_cursor;
      SDL_ShowCursor(g_cursor);
      break;
    case kKeys_Reset:
      RtlReset(1);
      break;
    case kKeys_Pause: g_paused = !g_paused; break;
    case kKeys_PauseDimmed:
      g_paused = !g_paused;
      // SDL_RenderPresent may not be called more than once per frame.
      // Seems to work on Windows still. Temporary measure until it's fixed.
#ifdef _WIN32
      if (g_paused) {
        SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(g_renderer, 0, 0, 0, 159);
        SDL_RenderFillRect(g_renderer, NULL);
        SDL_RenderPresent(g_renderer);
      }
#endif
      break;
    case kKeys_ReplayTurbo: g_replay_turbo = !g_replay_turbo; break;
    case kKeys_WindowBigger: ChangeWindowScale(1); break;
    case kKeys_WindowSmaller: ChangeWindowScale(-1); break;
    case kKeys_DisplayPerf: g_display_perf ^= 1; break;
    case kKeys_ToggleRenderer:
      g_ppu_render_flags ^= kPpuRenderFlags_NewRenderer; 
      printf("New renderer = %x\n", g_ppu_render_flags & kPpuRenderFlags_NewRenderer);
      g_new_ppu = (g_ppu_render_flags & kPpuRenderFlags_NewRenderer) != 0;
      break;
    case kKeys_NativeFrame: QolPresent_ToggleNative(); break;
    case kKeys_VolumeUp:
    case kKeys_VolumeDown: HandleVolumeAdjustment(j == kKeys_VolumeUp ? 1 : -1); break;
    default: assert(0);
    }
  }
}

static void HandleInput(int keyCode, int keyMod, bool pressed) {
  int j = FindCmdForSdlKey(keyCode, (SDL_Keymod)keyMod);
  if (j != 0)
    HandleCommand(j, pressed);
}

static uint32 GetActiveControllers() {
  uint32 ctrl = g_config.has_keyboard_controls;
  ctrl |= g_gamepad[0].joystick_id != -1 ? 1 : 0;
  ctrl |= g_gamepad[1].joystick_id != -1 ? 2 : 0;
  return ctrl << 30;
}

static void OpenOneGamepad(int i) {
  if (SDL_IsGameController(i)) {
    SDL_GameController *controller = SDL_GameControllerOpen(i);
    if (!controller) {
      fprintf(stderr, "Could not open gamepad %d: %s\n", i, SDL_GetError());
      return;
    }

    uint32 joystick_id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controller));
    if (GetGamepadInfo(joystick_id))
      return;

    uint8 scan_order[3] = { SDL_GameControllerGetPlayerIndex(controller), 0, 1 };

    const char *name = SDL_GameControllerName(controller);
    if (g_coop_enabled && name && strncmp(name, "Korri Seat P", 12) == 0) {
      if (name[12] != '1' && name[12] != '2') {
        SDL_GameControllerClose(controller);
        return;
      }
      scan_order[0] = name[12] - '1';
    }
    int found_idx = -1;
    for (int i = 0; i < 3; i++) {
      uint8 j = scan_order[i];
      if (j < 2 && g_config.enable_gamepad[j] && (i == 0 || g_gamepad[j].joystick_id == -1)) {
        found_idx = j;
        break;
      }
    }

    printf("Found controller '%s' assigning to player %d\n", SDL_GameControllerName(controller), found_idx + 1);
    if (found_idx >= 0) {
      GamepadInfo *gi = &g_gamepad[found_idx];
      memset(gi, 0, sizeof(GamepadInfo));
      gi->index = found_idx;
      gi->joystick_id = joystick_id;
    }
  }
}

static int RemapSdlButton(int button) {
  switch (button) {
  case SDL_CONTROLLER_BUTTON_A: return kGamepadBtn_A;
  case SDL_CONTROLLER_BUTTON_B: return kGamepadBtn_B;
  case SDL_CONTROLLER_BUTTON_X: return kGamepadBtn_X;
  case SDL_CONTROLLER_BUTTON_Y: return kGamepadBtn_Y;
  case SDL_CONTROLLER_BUTTON_BACK: return kGamepadBtn_Back;
  case SDL_CONTROLLER_BUTTON_GUIDE: return kGamepadBtn_Guide;
  case SDL_CONTROLLER_BUTTON_START: return kGamepadBtn_Start;
  case SDL_CONTROLLER_BUTTON_LEFTSTICK: return kGamepadBtn_L3;
  case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return kGamepadBtn_R3;
  case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return kGamepadBtn_L1;
  case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return kGamepadBtn_R1;
  case SDL_CONTROLLER_BUTTON_DPAD_UP: return kGamepadBtn_DpadUp;
  case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return kGamepadBtn_DpadDown;
  case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return kGamepadBtn_DpadLeft;
  case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return kGamepadBtn_DpadRight;
  default: return -1;
  }
}

static void HandleGamepadInput(GamepadInfo *gi, int button, bool pressed) {
  if (!!(gi->modifiers & (1 << button)) == pressed)
    return;
  gi->modifiers ^= 1 << button;
  if (pressed)
    gi->last_cmd[button] = FindCmdForGamepadButton(button + gi->index * kGamepadBtn_Count, gi->modifiers);
  if (gi->last_cmd[button] != 0)
    HandleCommand(gi->last_cmd[button], pressed);
}

static void HandleVolumeAdjustment(int volume_adjustment) {
#if SYSTEM_VOLUME_MIXER_AVAILABLE
  int current_volume = GetApplicationVolume();
  int new_volume = IntMin(IntMax(0, current_volume + volume_adjustment * 5), 100);
  SetApplicationVolume(new_volume);
  printf("[System Volume]=%i\n", new_volume);
#else
  g_sdl_audio_mixer_volume = IntMin(IntMax(0, g_sdl_audio_mixer_volume + volume_adjustment * (SDL_MIX_MAXVOLUME >> 4)), SDL_MIX_MAXVOLUME);
  printf("[SDL mixer volume]=%i\n", g_sdl_audio_mixer_volume);
#endif
}

// Approximates atan2(y, x) normalized to the [0,4) range
// with a maximum error of 0.1620 degrees
// normalized_atan(x) ~ (b x + x^2) / (1 + 2 b x + x^2)
static float ApproximateAtan2(float y, float x) {
  uint32 sign_mask = 0x80000000;
  float b = 0.596227f;
  // Extract the sign bits
  uint32 ux_s = sign_mask & *(uint32 *)&x;
  uint32 uy_s = sign_mask & *(uint32 *)&y;
  // Determine the quadrant offset
  float q = (float)((~ux_s & uy_s) >> 29 | ux_s >> 30);
  // Calculate the arctangent in the first quadrant
  float bxy_a = b * x * y;
  if (bxy_a < 0.0f) bxy_a = -bxy_a;  // avoid fabs
  float num = bxy_a + y * y;
  float atan_1q = num / (x * x + bxy_a + num + 0.000001f);
  // Translate it to the proper quadrant
  uint32_t uatan_2q = (ux_s ^ uy_s) | *(uint32 *)&atan_1q;
  return q + *(float *)&uatan_2q;
}

static void HandleGamepadAxisInput(GamepadInfo *gi, int axis, Sint16 value) {
  if (axis == SDL_CONTROLLER_AXIS_LEFTX || axis == SDL_CONTROLLER_AXIS_LEFTY) {
    *(axis == SDL_CONTROLLER_AXIS_LEFTX ? &gi->last_axis_x : &gi->last_axis_y) = value;
    int buttons = 0;
    if (gi->last_axis_x * gi->last_axis_x + gi->last_axis_y * gi->last_axis_y >= 10000 * 10000) {
      // in the non deadzone part, divide the circle into eight 45 degree
      // segments rotated by 22.5 degrees that control which direction to move.
      // todo: do this without floats?
      static const uint8 kSegmentToButtons[8] = {
        1 << 4,           // 0 = up
        1 << 4 | 1 << 7,  // 1 = up, right
        1 << 7,           // 2 = right
        1 << 7 | 1 << 5,  // 3 = right, down
        1 << 5,           // 4 = down
        1 << 5 | 1 << 6,  // 5 = down, left
        1 << 6,           // 6 = left
        1 << 6 | 1 << 4,  // 7 = left, up
      };
      uint8 angle = (uint8)(int)(ApproximateAtan2(gi->last_axis_y, gi->last_axis_x) * 64.0f + 0.5f);
      buttons = kSegmentToButtons[(uint8)(angle + 16 + 64) >> 5];
    }
    gi->axis_buttons = buttons;
  } else if ((axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT || axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) {
    if (value < 12000 || value >= 16000)  // hysteresis
      HandleGamepadInput(gi, axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ? kGamepadBtn_L2 : kGamepadBtn_R2, value >= 12000);
  }
}

const uint8 *g_asset_ptrs[kNumberOfAssets];
uint32 g_asset_sizes[kNumberOfAssets];

static bool VerifyAssetsFile(const uint8 *data, size_t length) {
  static const char kAssetsSig[] = { kAssets_Sig };
  if (length < 16 + 32 + 32 + 8 + kNumberOfAssets * 4 ||
    memcmp(data, kAssetsSig, 48) != 0 ||
    *(uint32 *)(data + 80) != kNumberOfAssets)
    return false;
  return true;
}

static const char *kAssetFileCandidates[] = {
  "smw_assets.dat",
  "assets/smw_assets.dat"
};

static void LoadAssets() {
  size_t length = 0;
  uint8 *data = NULL;
  for (int i = 0; i < 2 && data == NULL; i++)
    data = ReadWholeFile(kAssetFileCandidates[i], &length);

  if (!data) {
    size_t bps_length, bps_src_length;
    uint8 *bps, *bps_src;

    bps = ReadWholeFile("smw_assets.bps", &bps_length);
    if (!bps)
      Die("Failed to read smw_assets.dat. Please see the README for information about how you get this file.");
    
    bps_src = ReadWholeFile("smw.sfc", &bps_src_length);
    if (!bps_src)
      Die("Missing file: smw.sfc");
    if (bps_src_length != 524288)
      Die("smw.sfc needs to be the unheadered ROM");

    data = ApplyBps(bps_src, bps_src_length, bps, bps_length, &length);
    if (!data)
      Die("Unable to apply smw_assets.bps");
  }

  Net_Assets(data, length);
  if (!VerifyAssetsFile(data, length))
    Die("Mismatching assets file - Please re run 'python assets/restool.py'");
    
  uint32 offset = 88 + kNumberOfAssets * 4 + *(uint32 *)(data + 84);

  for (size_t i = 0; i < kNumberOfAssets; i++) {
    uint32 size = *(uint32 *)(data + 88 + i * 4);
    offset = (offset + 3) & ~3;
    if ((uint64)offset + size > length)
      Die("Assets file corruption");
    g_asset_sizes[i] = size;
    g_asset_ptrs[i] = data + offset;
    offset += size;
  }
}

MemBlk FindInAssetArray(int asset, int idx) {
  return FindIndexInMemblk((MemBlk) { g_asset_ptrs[asset], g_asset_sizes[asset] }, idx);
}

const uint8 *FindPtrInAsset(int asset, uint32 addr) {
  return FindAddrInMemblk((MemBlk){g_asset_ptrs[asset], g_asset_sizes[asset]}, addr);
}

// Go some steps up and find smw.ini
static void SwitchDirectory(void) {
  char buf[4096];
  if (!getcwd(buf, sizeof(buf) - 32))
    return;
  size_t pos = strlen(buf);

  for (int step = 0; pos != 0 && step < 3; step++) {
    memcpy(buf + pos, "/smw.ini", 9);
    FILE *f = fopen(buf, "rb");
    if (f) {
      fclose(f);
      buf[pos] = 0;
      if (step != 0) {
        printf("Found smw.ini in %s\n", buf);
        int err = chdir(buf);
        (void)err;
      }
      return;
    }
    pos--;
    while (pos != 0 && buf[pos] != '/' && buf[pos] != '\\')
      pos--;
  }
}
