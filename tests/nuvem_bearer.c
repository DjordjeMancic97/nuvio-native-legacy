// Offline regression: a valid login must reach the profile RPC and tables intact.
#include "nuvem.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char *expected;
static int calls;
static char *capture(const char *const *headers, int *status) {
  const char prefix[] = "Authorization: Bearer ";
  assert(headers && headers[0] && headers[1] && !headers[2]);
  assert(!strncmp(headers[1], prefix, sizeof prefix - 1));
  assert(!strcmp(headers[1] + sizeof prefix - 1, expected));
  calls++;
  *status = 200;
  return NULL;
}
static int rateLimited;
char *rede_postar_st_retry(const char *url, int seconds, const char *const *headers,
                     const char *body, int *status, int *retry) {
  assert(*retry == 0);
  if (rateLimited) { *status = 429; *retry = 75; return NULL; }
  assert(strstr(url, "/rpc/sync_pull_profiles") && seconds > 0 && !strcmp(body, "{}"));
  return capture(headers, status);
}
char *rede_baixar_st(const char *url, int seconds, const char *const *headers, int *status) {
  assert(strstr(url, "/rest/v1/addons?") && seconds > 0);
  return capture(headers, status);
}
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; (void)r; assert(0); return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
const char *rede_ultimo_erro(void) { return ""; }
int main(void) {
  const size_t sizes[] = {0, 100, 1277, 1278, 1800, 2999, 3000};
  char token[3001];
  assert(nuvem_configurar(NULL));
  for (size_t i=0; i<sizeof sizes/sizeof sizes[0]; i++) {
    int st = -1, before = calls;
    memset(token, 'x', sizes[i]);
    token[sizes[i]]=0;
    expected = sizes[i] ? token : "anonymous";
    nuvem_rpc_com("sync_pull_profiles", "{}", token, &st);
    assert(st == (sizes[i] < 3000 ? 200 : 0));
    st = -1;
    nuvem_tabela("addons", "select=*", token, &st);
    assert(st == (sizes[i] < 3000 ? 200 : 0));
    assert(calls == before + (sizes[i] < 3000 ? 2 : 0));
  }
  int st = 0;
  rateLimited = 1;
  nuvem_rpc_com("sync_pull_profiles", "{}", NULL, &st);
  assert(st == 429 && nuvem_ultimo_retry() == 75);
  rateLimited = 0;
  expected = "anonymous";
  nuvem_rpc_com("sync_pull_profiles", "{}", NULL, &st);
  assert(st == 200 && !nuvem_ultimo_retry());
  puts("PASS Retry-After delivered and cleared");
  puts("PASS complete authorization headers, anonymous fallback and oversized rejection");
}
