#ifndef NV_BINGEPILE_H
#define NV_BINGEPILE_H
#include "lgclassic.h"
#if NV_LG_CLASSIC_UI

#include <SDL.h>
#define BP_URL "https://us-central1-bingepile.cloudfunctions.net/nuvioPicks"
typedef enum { BP_OFF, BP_INPUT, BP_LOADING, BP_READY, BP_ERROR } BpScreen;
typedef struct {
  BpScreen screen;
  int enabled;
  const char *message;
} BpPanel;
void bp_input(float dt, Uint32 now);
const BpPanel *bp_panel(void);
int bp_event(const SDL_Event *e);
void bp_close(void);
unsigned bp_tick(Uint32 now, int home);
int bp_row(int custom, int *out, int capacity);
#endif
#endif
