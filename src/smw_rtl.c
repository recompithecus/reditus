#include "coop.h"
#include "smw_rtl.h"
#include "variables.h"
#include <time.h>
#include "common_cpu_infra.h"
#include "snes/snes.h"
#include "src/funcs.h"
#include "smw_screen_shape.h"
#include "smw_collect.h"
#include "smw_qol.h"
#include "qol_present.h"
#include <limits.h>

const uint8 *ptr_layer1_data;
const uint8 *ptr_layer2_data;
uint8 ptr_layer2_is_bg;

uint8 *ptr_lo_map16_data;
uint8 *ptr_lo_map16_data_bak;

bool g_lunar_magic;


void AddSprXPos(uint8 k, uint16 x) {
  AddHiLo(&spr_xpos_hi[k], &spr_xpos_lo[k], x);
}

void AddSprYPos(uint8 k, uint16 y) {
  AddHiLo(&spr_ypos_hi[k], &spr_ypos_lo[k], y);
}

void AddSprXYPos(uint8 k, uint16 x, uint16 y) {
  AddHiLo(&spr_xpos_hi[k], &spr_xpos_lo[k], x);
  AddHiLo(&spr_ypos_hi[k], &spr_ypos_lo[k], y);
}

uint16 GetSprXPos(uint8 k) {
  return PAIR16(spr_xpos_hi[k], spr_xpos_lo[k]);
}

uint16 GetSprYPos(uint8 k) {
  return PAIR16(spr_ypos_hi[k], spr_ypos_lo[k]);
}

void SetSprXPos(uint8 k, uint16 x) {
  spr_xpos_hi[k] = x >> 8;
  spr_xpos_lo[k] = x;
}

void SetSprYPos(uint8 k, uint16 y) {
  spr_ypos_hi[k] = y >> 8;
  spr_ypos_lo[k] = y;
}

void SetSprXYPos(uint8 k, uint16 x, uint16 y) {
  SetHiLo(&spr_xpos_hi[k], &spr_xpos_lo[k], x);
  SetHiLo(&spr_ypos_hi[k], &spr_ypos_lo[k], y);
}

void SmwSavePlaythroughSnapshot() {
  char buf[128];
  snprintf(buf, sizeof(buf), "playthrough/%d_%d_%d.sav", ow_level_number_lo, misc_exit_level_action, (int)time(NULL));
  RtlSaveSnapshot(buf, false);
}

void UploadOAMBuffer() {  // 008449
  memcpy(g_ppu->oam, g_ram + 0x200, 0x220);
  RtlPpuWrite(OAMADDH, 0x80);
  RtlPpuWrite(OAMADDL, mirror_oamaddress_lo);
}


static void SmwHdmaLine(SimpleHdma *hdma_chans) {
  SimpleHdma_DoLine(&hdma_chans[0]);
  SimpleHdma_DoLine(&hdma_chans[1]);
  SimpleHdma_DoLine(&hdma_chans[2]);
}

void SmwDrawPpuFrame(void) {
  SimpleHdma hdma_chans[3];

  Dma *dma = g_dma;

  dma_startDma(dma, mirror_hdmaenable, true);

  SimpleHdma_Init(&hdma_chans[0], &dma->channel[5]);
  SimpleHdma_Init(&hdma_chans[1], &dma->channel[6]);
  SimpleHdma_Init(&hdma_chans[2], &dma->channel[7]);

  int trigger = g_snes->vIrqEnabled ? g_snes->vTimer + 1 : -1;
  int status_trigger = trigger;  // the status bar's last line + 1 (the IRQ split), for the collectibles

  // Screen shape: rows run from 1 - rows to 224 + rows. The status bar (BG3 above the
  // IRQ split) moves up by `rows` so it stays at the top of the canvas; HDMA only runs
  // on the native lines.
  SmwScreenShape_ProbeBg3(g_ppu);
  // The frontend points renderBuffer at the native view's corner in a symmetric picture.
  int pitch = (int)g_ppu->renderPitch;
  uint8 *canvas = g_ppu->renderBuffer - (ptrdiff_t)g_screen_extra_y * pitch - g_screen_extra_x * 4;
  int rows_after;
  int rows = SmwScreenShape_BeginFrame(g_ppu, &rows_after);
  // Native frame toggle: the status bar in its own place, as the 256x224 view shows it
  // (screen shape docks its groups to the picture's edges, outside that view).
  if (QolPresent_NativeShown()) {
    for (int g = 0; g < g_ppu->hudGroupCount; g++)
      g_ppu->hudGroups[g].shift = 0;
    g_ppu->objOffsetX[56] = 0;
  }
  int shift = (g_ppu->extended && trigger >= 0) ? rows : 0;
  int bg3_row = g_ppu->extended ? SmwScreenShape_Bg3RowOffset() : 0;
  g_ppu->bg3LineOffset = shift + bg3_row;
  g_ppu->bg3ClipToView = g_ppu->extended && (trigger >= 0 || SmwScreenShape_Bg3AlwaysInView());
  int first = 1 - rows, last = 224 + rows_after;
  int irq_line = trigger >= 0 ? trigger - shift : INT_MIN;

  SmwQolHud_BeforeDraw(g_ppu);  // before the collectibles' HUD, put back after it
  SmwCollect_BeforeDraw(g_ppu);
  ppu_runLine(g_ppu, 0);
  SmwHdmaLine(hdma_chans);
  for (int c = first - 1; c <= last; c++) {
    if (c >= first) {
      SmwScreenShape_LineWindow(g_ppu, c);
      if (c >= 1 && c <= 224) {
        ppu_runLine(g_ppu, c);
        SmwHdmaLine(hdma_chans);
      } else {
        ppu_runExtraLine(g_ppu, c);
      }
    }
    // An IRQ due before the first drawn line fires before it.
    if (c == irq_line || (c == first - 1 && irq_line != INT_MIN && irq_line < first)) {
      SmwVectorIRQ();
      g_ppu->bg3LineOffset = bg3_row;
      g_ppu->bg3ClipToView = g_ppu->extended && SmwScreenShape_Bg3AlwaysInView();
      trigger = g_snes->vIrqEnabled ? g_snes->vTimer + 1 : -1;
      irq_line = trigger > c ? trigger : INT_MIN;
    }
  }
  SmwScreenShape_EndFrame(g_ppu);
  // Collectibles over the finished frame: the view's corner is where BeginFrame put it.
  int view_x = g_ppu->extended ? g_ppu->extraLeftCur : g_screen_extra_x;
  int view_y = g_ppu->extended ? rows : g_screen_extra_y;
  QolPresent_SetNativeView(view_x, view_y);  // the native frame toggle shows this view
  Coop_Render(g_ppu, canvas, pitch, 256 + 2 * g_screen_extra_x, 224 + 2 * g_screen_extra_y,
              view_x - g_ppu->layerShiftX[0], view_y - g_ppu->layerShiftY[0]);
  // The status bar covers canvas rows up to the split (moved to the top with margins).
  SmwCollect_SetHudBottom(status_trigger < 0 ? 0 : (g_ppu->extended ? 0 : view_y) + status_trigger - 1);
  SmwCollect_Draw(g_ppu, canvas, pitch, 256 + 2 * g_screen_extra_x, 224 + 2 * g_screen_extra_y, view_x, view_y);
  SmwQolHud_AfterDraw(g_ppu);
  SmwQol_Draw(g_ppu, canvas, pitch, 256 + 2 * g_screen_extra_x, 224 + 2 * g_screen_extra_y, view_x, view_y);
}

void SmwRunOneFrameOfGame(void) {
  if (*(uint16 *)reset_sprites_y_function_in_ram == 0)
    SmwVectorReset();
  SmwRunOneFrameOfGame_Internal();
  SmwVectorNMI();
}


void LoadStripeImage_UploadToVRAM(const uint8 *pp) {  // 00871e
  while (1) {
    if ((*pp & 0x80) != 0)
      break;
    uint16 vram_addr = pp[0] << 8 | pp[1];
    if (g_lunar_magic)
      vram_addr = LmHook_LoadStripeImage(vram_addr);

    uint8 vmain = __CFSHL__(pp[2], 1);
    uint8 fixed_addr = (uint8)(pp[2] & 0x40) >> 3;
    uint16 num = (swap16(WORD(pp[2])) & 0x3FFF) + 1;
    pp += 4;

    if (fixed_addr) {
      if (vram_addr != 0xffff) {
        uint16 *dst = g_ppu->vram + vram_addr;
        uint16 src_data = WORD(*pp);
        int ctr = (num + 1) >> 1;
        if (vmain) {
          for (int i = 0; i < ctr; i++)
            dst[i * 32] = src_data;
        } else {
          // uhm...?
          uint8 *dst_b = (uint8 *)dst;
          for (int i = 0; i < num; i++)
            dst_b[i + ((i & 1) << 1)] = src_data;
          for (int i = 0; i < num; i += 2)
            dst_b[i + 1] = src_data >> 8;
        }
      }
      pp += 2;
    } else {
      if (vram_addr != 0xffff) {
        uint16 *dst = g_ppu->vram + vram_addr;
        uint16 *src = (uint16 *)pp;
        if (vmain) {
          for (int i = 0; i < (num >> 1); i++)
            dst[i * 32] = src[i];
        } else {
          for (int i = 0; i < (num >> 1); i++)
            dst[i] = src[i];
        }
      }
      pp += num;
    }
  }
}

