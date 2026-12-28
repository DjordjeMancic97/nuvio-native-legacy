// Header and tile geometry of the LG library.
#include "../src/biblioteca.c"
#include <assert.h>

float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_poster_k(void) { return 1.0f; }

int main(void) {
  assert(!bibTv() && !bibCompacto());
  assert(fabsf(bibHS() - 1.2f) < .01f);
  assert(fabsf(bibCartaoGap() - 26.0f) < .01f);
  assert(fabsf(bibCartaoW() - 220.0f) < .01f);
  // Collections still open as groups on TV, independent of header style.
  assert(modoMosaico(MODO_COLECOES));
  modo = MODO_COLECOES;
  assert(sagasTv() && bibNPicks() == 0);
  assert(gradeY() > (faixaY() + BIB_SEG_H) * bibRel());
  return 0;
}
