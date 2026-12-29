#include "sessao.h"
#include <assert.h>
#include <string.h>
int main(void){
  char email[320];
  assert(!sessao_token_email("bad",email,sizeof email));
  assert(!sessao_token_email("stub.eyJtZXRhZGF0YSI6eyJlbWFpbCI6ImZha2UifX0.stub",email,sizeof email));
  assert(sessao_token_email("stub.eyJtZXRhZGF0YSI6eyJlbWFpbCI6Im90aGVyIn0sImVtYWlsIjoib3duZXJAZXhhbXBsZS50ZXN0In0.stub",email,sizeof email));
  assert(!strcmp(email,"owner@example.test"));
}
