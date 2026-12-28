#include "../src/player.c"
#include <assert.h>

void check_classic_player(void) {
  PlrAcao actions[PLR_NBTNS];
  int n = transporteAcoes(actions);
  assert(!player_osd_novo() && n <= PLR_NBTNS);
  assert(actions[0].id == PLR_PLAY && actions[n - 1].id == PLR_OPTIONS);
  int cc = 0;
  while (cc < n && actions[cc].id != PLR_CC) cc++;
  assert(cc > 0 && cc + 3 < n && actions[cc - 1].id == PLR_REINICIAR);
  botao = PLR_CC;
  transporteMover(1);
  assert(botao == PLR_AUDIO);
  transporteMover(1);
  assert(botao == PLR_ASPECTO);
  transporteMover(1);
  assert(botao == PLR_FONTES);
}
