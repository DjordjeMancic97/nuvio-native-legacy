#include "../src/guia.c"
#include <assert.h>

void lg_test_guide(void) {
  guia_abrir();
  assert(guia_visivel() && !g5ui_active());
  topoAcionar(G_TOPO_OPCOES);
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = SDLK_DOWN;
  for (int i = G_TOPO_ADDONS; i < G_TOPO_V5; ++i) guia_evento(&e);
  assert(opcoesAberto && opcoesFoco == G_TOPO_V5);
  e.key.keysym.sym = SDLK_RETURN;
  guia_evento(&e);
  assert(!opcoesAberto && g5ui_active());
  g5ui_close();
  guia_fechar();
  puts("LG classic Guide and 2.1 entry: PASS");
}
