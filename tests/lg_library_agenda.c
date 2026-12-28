// LG Agenda keeps the episode list beside its artwork, with either rail.
#include "../src/agendaui.c"
#include <assert.h>

float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_ui_base(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
static float rail;
float ajustes_rail_largura_fixa(void) { return rail; }

int main(void) {
  assert(fabsf(agEscala() - 1.2f) < .01f);
  for (rail = 0; rail <= 144; rail += 144) {
    AgC1 L = c1();
    assert(fabsf(L.pnX * agEscala() - (930 + rail * 934 / 1768)) < .01f);
    assert(fabsf((L.pnX + L.pnW) * agEscala() - 1864) < .01f);
    assert(L.x0 + L.artW < L.pnX && L.artW > 0);
    AgMes M = agMesMedir();
    assert(M.x + 7 * M.celW + 6 * M.espacX < M.painel.x);
    assert(M.gradeY + 6 * M.celH + 5 * M.espacY <= NV_TELA_H);
    assert(M.painel.x + M.painel.w <= NV_TELA_W);
    assert(L.lsX >= L.pnX && L.lsY >= L.pnY && L.lsY + L.lsH < NV_TELA_H);
  }
  return 0;
}
