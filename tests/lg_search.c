/* Offline D-pad regression for Explore and the LG two-column Search layout. */
#define desc_busca_n_alvos fixture_targets
#define desc_busca_alvo_n fixture_count
#define desc_busca_alvo_item fixture_item
#define desc_busca_alvo_titulo fixture_title
#define desc_busca_chegou fixture_ready
#define spotpessoa_pedir fixture_people
#include "../src/busca.c"
#include "explorar.h"
#include "paraagora.h"
#include <assert.h>

static int targets;
static const CatItem results[] = {
  {.titulo="Bleach", .imdb="tt0434665", .tipo="series", .origem="org.first"},
  {.titulo="Bleach", .imdb="tt0434665", .tipo="series", .poster="https://test.invalid/poster",
   .backdrop="https://test.invalid/back", .origem="org.second"},
  {.titulo="Bleach", .imdb="kitsu:999999", .tipo="series"},
  {.titulo="Bleach", .imdb="tmdb:9", .tipo="movie"},
  {.titulo="Bleach", .imdb="tmdb:9", .tipo="series"},
  {.titulo="Bleach", .imdb="tt0434665", .tipo="series"}
};
int fixture_targets(void) { return targets; }
int fixture_count(int a, const char *q) { return 1; }
int fixture_item(int a, int i, CatItem *dst) { *dst = results[a]; return 1; }
int fixture_ready(const char *q) { return 1; }
const char *fixture_title(int a) { return "Test"; }
void fixture_people(const char *q, unsigned now) {}

static void check_results(void) {
  static const CatItem existing = {.titulo="Bleach", .imdb="tt0434665", .tipo="movie"};
  for (int warm = 0; warm < 2; ++warm) {
    cat_definir_tudo(&existing, 1, NULL, 0);
    strcpy(consulta, "Bleach");
    if (warm) {
      targets = 1;
      refiltrarCorpo();
      assert(nFil == 1 && !strcmp(cat_item(fil[0].itens[0])->tipo, "series"));
    }
    targets = sizeof results / sizeof results[0];
    refiltrarCorpo();
    assert(nFil == 4 && cat_n() == 5);
    for (int i = 0; i < nFil; ++i) assert(fil[i].n == 1);
    const CatItem *series = cat_item(fil[0].itens[0]);
    assert(!strcmp(series->tipo, "series") && !strcmp(series->origem, "org.first"));
    assert(!strcmp(series->poster, results[1].poster) && !strcmp(series->backdrop, results[1].backdrop));
    assert(!cat_item(0)->poster[0]);
    assert(!strcmp(cat_item(fil[1].itens[0])->imdb, "kitsu:999999"));
    assert(!strcmp(cat_item(fil[2].itens[0])->tipo, "movie"));
    assert(!strcmp(cat_item(fil[3].itens[0])->tipo, "series"));
    refiltrarCorpo();
    assert(nFil == 4 && cat_n() == 5);
  }
  puts("LG Search: Bleach, mixed IDs, late artwork and repeated results: PASS");
}

static void direction(SDL_Keycode key) {
  SDL_Event event = { .type = SDL_KEYDOWN };
  event.key.keysym.sym = key;
  explorar_evento(&event);
}

void lg_test_search(void) {
  gfx_escala_txt_definir(0.85f);
  TXT_INI();
  kbMontar();
  GfxRect first = retanguloTecla(0,0), next = retanguloTecla(0,1);
  assert(BU_COL_BASE == 520 && BU_CAMPO_H == 76);
  assert(first.w == 66 && next.x - first.x == 76);
  for (int c = 0; c < KB_COLUNAS[kbFil]; ++c) {
    GfxRect key = retanguloTecla(kbFil, c);
    assert(key.x >= BU_KB_X && key.x + key.w <= BU_KB_X + BU_COL_W);
  }
  TXT_FIM();
  explorar_iniciar();
  assert(!paraagora_ativo());
  // Even before the catalog loads, the last tile opens the new features.
  direction(SDLK_RETURN);
  assert(paraagora_ativo());
  direction(SDLK_ESCAPE);
  assert(!paraagora_ativo() && !explorar_quer_sair());
  direction(SDLK_LEFT);
  assert(explorar_quer_sair());
  explorar_encerrar();
  check_results();
  puts("LG classic Search keyboard and Explore entry: PASS");
}
