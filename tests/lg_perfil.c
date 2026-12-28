// Perfil da LG: o resumo e suas portas usam o mesmo snapshot e o mesmo roteador.
#include "perfil.h"
#include "dados.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  perfil_evento(&e);
}

void lg_test_perfil(void) {
  PerfilDados d = {.ano=2026, .mes=9, .filmes=1, .nDias=30, .nDestaques=1,
                   .destaques={{.id="tt1234567", .titulo="Teste"}}};
  PerfilDestaque item;
  const char *pasta = getenv("NUVIO_TESTE_DIR");
  assert(pasta && *pasta && getenv("NUVIO_DADOS") && !strcmp(getenv("NUVIO_DADOS"), pasta));
  dados_iniciar(NULL);
  assert(!strcmp(dados_dir(), pasta));
  perfil_iniciar();
  perfil_abrir();
  perfil_definir_dados(&d);
  tecla(SDLK_RIGHT);
  assert(!strcmp(perfil_foco_chave(), "perfil:destaques"));
  perfil_focar_chave("perfil:destaques");
  assert(!strcmp(perfil_foco_chave(), "perfil:destaques"));
  tecla(SDLK_RETURN);
  assert(perfil_item_selecionado(&item) && !strcmp(item.id, "tt1234567"));
  assert(!perfil_item_selecionado(&item));
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!strncmp(perfil_foco_chave(), "amigo:", 6));
  tecla(SDLK_ESCAPE);
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  assert(!strcmp(perfil_foco_chave(), "perfil:mes"));
  tecla(SDLK_ESCAPE);
  assert(!perfil_quer_sair());
  assert(!strcmp(perfil_foco_chave(), "perfil:mais"));
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(perfil_pediu_diario());
  d.nDestaques = 0;
  perfil_definir_dados(&d);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!strncmp(perfil_foco_chave(), "amigo:", 6));
  tecla(SDLK_ESCAPE);
  tecla(SDLK_ESCAPE);
  assert(perfil_quer_sair());
  perfil_encerrar();
}
