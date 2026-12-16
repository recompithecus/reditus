#ifndef SMW_QOL_PRESENT_H_
#define SMW_QOL_PRESENT_H_

// Enhancement picture options on the SDL renderer, run by the present hooks of both the
// plain path (main.c) and motion interpolation (MotionInterp_SetPresentHooks): the CRT
// look and the native frame toggle. Presentation only.

#include <SDL.h>
#include "motion_interp.h"

void QolPresent_Before(SDL_Renderer *renderer, const MotionPicture *pic);
void QolPresent_After(SDL_Renderer *renderer, const MotionPicture *pic);

// Native frame toggle: the game side tells where the original 256x224 view lies in the
// picture each time it draws (game pixels from the picture's top-left); the button
// switches between the whole picture and that view alone, centred at the same scale.
void QolPresent_SetNativeView(int view_x, int view_y);
void QolPresent_ToggleNative(void);
bool QolPresent_NativeShown(void);

// CRT look (qol_crt.c).
void QolCrt_DrawScanlines(SDL_Renderer *renderer, const MotionPicture *pic);
void QolCrt_DrawMask(SDL_Renderer *renderer, int width);
void QolCrt_DrawCurved(SDL_Renderer *renderer, SDL_Texture *tex, int tex_w, int tex_h, SDL_Rect src, SDL_Rect dst);

#endif  // SMW_QOL_PRESENT_H_
