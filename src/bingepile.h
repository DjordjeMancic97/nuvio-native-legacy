#ifndef NV_BINGEPILE_H
#define NV_BINGEPILE_H
#include "lgclassic.h"
#if NV_LG_CLASSIC_UI

#include <SDL.h>
#define BP_URL "https://us-central1-bingepile.cloudfunctions.net/nuvioPicks"
typedef enum { BP_OFF, BP_INPUT, BP_LOADING, BP_READY, BP_ERROR } BpScreen;
enum { BP_EDIT=-1, BP_CLOSE=-2, BP_RETRY=-3, BP_BACKGROUND=-4, BP_FOLLOW=-5, BP_NEW=-6, BP_TOGGLE=-7 };
typedef struct {
  const char *title, *poster, *reason, *kind;
  int index, slot;
} BpPick;
typedef struct {
  BpScreen screen, saved;
  char query[321], answer[1921];
  BpPick picks[6];
  int count, focus, current;
  int canReview, reviewing;
  int enabled;
  const char *message;
} BpPanel;
void bp_open(void);
void bp_focus(int target);
void bp_activate(int target);
int bp_take_selection(void);
int bp_take_menu(Uint32 now,int *released);
void bp_input(float dt, Uint32 now);
const BpPanel *bp_panel(void);
int bp_event(const SDL_Event *e);
void bp_close(void);
unsigned bp_tick(Uint32 now, int home);
int bp_weekly(int *out, int capacity);
#endif
#endif
