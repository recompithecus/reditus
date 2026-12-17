// Toast: a short line of text over the picture for about 1.5 s ("SAVED"), in the game's
// own font (its BG3 tiles in VRAM) at one canvas pixel per font pixel, so it shows at the
// picture's integer scale k. Placement: Qol_ToastPlan (qol.c), bottom centre of the
// picture. The timer runs in game frames, so every refresh of motion interpolation draws
// the same toast; it draws screen-fixed (no layer shift). Drawing reads state only.
#include <string.h>

#include "smw_qol.h"
#include "smw_collect_draw.h"
#include "snes/ppu.h"

enum {
  kToastFrames = 90,  // 1.5 s at 60 fps
  kToastFadeFrames = 15,
  kToastMaxChars = 24,
  kToastQueue = 4,  // toasts that wait while one shows (more are dropped)
};

static char g_text[kToastMaxChars + 1];
static int g_frames_left;
static char g_queue[kToastQueue][kToastMaxChars + 1];
static int g_queued;

// The game's BG3 font: digits 0x00-0x09, letters 0x0A-0x23 (the status bar's "TIME" is
// 1D 12 16 0E), blank 0xFC.
static int FontTile(char ch) {
  if (ch >= '0' && ch <= '9') return ch - '0';
  if (ch >= 'A' && ch <= 'Z') return 0x0a + ch - 'A';
  if (ch >= 'a' && ch <= 'z') return 0x0a + ch - 'a';
  return 0xfc;
}

void SmwQolToast_Show(const char *text) {
  if (g_frames_left > 0) {  // one shows: this one waits its turn
    if (g_queued < kToastQueue) {
      strncpy(g_queue[g_queued], text, kToastMaxChars);
      g_queue[g_queued++][kToastMaxChars] = 0;
    }
    return;
  }
  strncpy(g_text, text, kToastMaxChars);
  g_text[kToastMaxChars] = 0;
  g_frames_left = kToastFrames;
}

void SmwQolToast_Tick(void) {
  if (g_frames_left > 0 && --g_frames_left == 0 && g_queued > 0) {
    char next[kToastMaxChars + 1];
    memcpy(next, g_queue[0], sizeof(next));
    memmove(g_queue[0], g_queue[1], sizeof(g_queue[0]) * (size_t)(kToastQueue - 1));
    g_queued--;
    SmwQolToast_Show(next);
  }
}

bool SmwQolToast_Visible(void) {
  return g_frames_left > 0;
}

void SmwQolToast_Draw(struct Ppu *ppu, Canvas *c) {
  if (g_frames_left <= 0)
    return;
  int n = (int)strlen(g_text);
  QolRect r = Qol_ToastPlan(c->w, c->h, n);
  int fade = g_frames_left < kToastFadeFrames ? g_frames_left * 256 / kToastFadeFrames : 256;
  // A dark box under the text, then the glyphs, both on the same fade (the text never
  // leaves an empty box behind). White text: colour 3 of the font is the body, colour 1
  // its outline.
  Collect_FillRect(c, r.x, r.y, r.x + r.w, r.y + r.h, 0x0000, 160 * fade / 256);
  static const uint16 kWhite[4] = { 0, 0x0000, 0x5ef7, 0x7fff };
  for (int i = 0; i < n; i++)
    Collect_DrawGlyphAlpha(c, ppu, r.x + kQolToastPad + i * 8, r.y + kQolToastPad, FontTile(g_text[i]), kWhite,
                           kGlyph_Normal, 15, fade);
}
