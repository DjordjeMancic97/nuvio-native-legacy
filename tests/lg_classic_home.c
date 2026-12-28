#include "../src/home.c"
#include <assert.h>

void check_classic_home(void) {
  assert(NV_CONTENT_PAD == 104 && NV_CARD_GAP == 24);
  assert(NV_DIN_FILEIRA_GAP == 32 && NV_DIN_LARGA_W == 384 && NV_DIN_LARGA_H == 216);
  assert(NV_POSTER_G_H == 460);
  nFileiras = 1;
  fileiras[0].tipo = FILEIRA_CONTINUE;
  assert(!retomadaInicialTV() && !luzB(HOME_LAYOUT_DINAMICA));
  assert(escalaDe(FILEIRA_CONTINUE) == 0 && sobraDireitaFoco(0, 0) == NV_ANEL_FOCO);
  assert(subidaTrecho(0) == 0);
}
