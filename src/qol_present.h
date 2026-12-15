#ifndef SMW_QOL_PRESENT_H_
#define SMW_QOL_PRESENT_H_

// Enhancement picture options on the SDL renderer, run by the present hooks of both the
// plain path (main.c) and motion interpolation (MotionInterp_SetPresentHooks).

#include <SDL.h>
#include "motion_interp.h"

void QolPresent_Before(SDL_Renderer *renderer, const MotionPicture *pic);
void QolPresent_After(SDL_Renderer *renderer, const MotionPicture *pic);

// CRT look (qol_crt.c).
void QolCrt_Before(SDL_Renderer *renderer, const MotionPicture *pic);
void QolCrt_After(SDL_Renderer *renderer, const MotionPicture *pic);

#endif  // SMW_QOL_PRESENT_H_
