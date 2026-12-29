#ifndef NV_BINGEPILE_H
#define NV_BINGEPILE_H
#include "lgclassic.h"
#if NV_LG_CLASSIC_UI
#include "qr.h"
#include <SDL.h>
#define BP_URL "https://us-central1-bingepile.cloudfunctions.net/nuvioPicks"
typedef enum { BP_OFF, BP_LOADING, BP_SCAN, BP_CONFIRM, BP_LINKED, BP_REMOVE, BP_ERROR } BpScreen;
typedef struct {
  BpScreen screen;
  int joint, linked;
  Qr qr;
  const char *message;
} BpPanel;
const BpPanel *bp_panel(void);
int bp_event(const SDL_Event *e);
void bp_close(void);
unsigned bp_tick(Uint32 now, int home);
int bp_row(int custom, int *out, int capacity);
#endif
#endif
