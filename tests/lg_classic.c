/* Exercise the actual remote event handler without a window or an account. */
#include "../src/ajustes.c"
#include <assert.h>

void check_classic_player(void);

static void press(SDL_Keycode key) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = key;
  ajustes_evento(&e);
  e.type = SDL_KEYUP;
  ajustes_evento(&e);
}

int main(int argc, char **argv) {
  assert(argc == 2 && NV_LG_CLASSIC_UI);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  ajustes_dir(argv[1]);
  ajustes_iniciar();
  assert(!triBladeLayout() && !r2Ativo() && !aj2Lista());
  assert(focoIndice && uxIndice == 2 && aj2Degrau() == 0);
  press(SDLK_RIGHT);
  assert(focoIndice && aj2GrupoDe(secAtual) == 1);
  press(SDLK_RETURN);
  assert(!focoIndice && aj2Degrau() == 1 && focoOp == AJ_HOME_LAYOUT);
  int first = focoItem;
  press(SDLK_DOWN);
  assert(focoItem > first);
  press(SDLK_UP);
  assert(focoItem == first);
  press(SDLK_RETURN);
  assert(uxEditor && uxOp == AJ_HOME_LAYOUT);
  press(SDLK_ESCAPE);
  assert(!uxEditor && !focoIndice && focoItem == first);
  press(SDLK_ESCAPE);
  assert(focoIndice && aj2Degrau() == 0 && !sair);
  press(SDLK_LEFT);
  assert(uxIndice == 2);
  press(SDLK_UP);
  press(SDLK_UP);
  assert(uxTopo == AJ2_T_BUSCA);
  press(SDLK_RIGHT);
  press(SDLK_RETURN);
  assert(triUtil == TRI_U_PRESETS && !focoIndice);
  press(SDLK_ESCAPE);
  assert(!triUtil && focoIndice && uxTopo == AJ2_T_PRESETS);
  press(SDLK_RIGHT);
  press(SDLK_RETURN);
  assert(triUtil == TRI_U_PARENTAL && !focoIndice);
  press(SDLK_ESCAPE);
  assert(!triUtil && focoIndice && uxTopo == AJ2_T_PARENTAL);
  press(SDLK_DOWN);
  press(SDLK_DOWN);
  assert(uxIndice == 2);
  /* The alternate list preference should still move through categories. */
  valor[AJ_LAYOUT_AJUSTES] = 1;
  assert(aj2Lista());
  press(SDLK_DOWN);
  assert(focoIndice && uxIndice == 3);
  press(SDLK_RETURN);
  press(SDLK_LEFT);
  assert(focoIndice && !sair);
  check_classic_player();
  SDL_Quit();
  puts("LG classic settings navigation and transport controls: PASS");
  return 0;
}
