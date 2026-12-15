// Enhancement picture options: the present hooks call each option in turn.
#include "qol_present.h"

void QolPresent_Before(SDL_Renderer *renderer, const MotionPicture *pic) {
  QolCrt_Before(renderer, pic);
}

void QolPresent_After(SDL_Renderer *renderer, const MotionPicture *pic) {
  QolCrt_After(renderer, pic);
}
