// Synthetic accounts only. An unverified local match never authorizes the server.
#define NV_BP_FILTER "23086e9cbbbe263c9b39976881ee562f52d717b74294bc8bbd7549eb1a3b08e3"
#include "../src/bingepile.c"
#include <assert.h>
static int profile=1;
static const char *user="fixture";
static int posted;
void teclado_fechar_imediato(void){}
const char *sessao_usuario(void){return user;}
int perfis_ativo(void){return profile;}
int sessao_token_copiar(char *dst,size_t n){snprintf(dst,n,"%s",user);return !!*user;}
int sessao_identidade_local_copiar(char *name,size_t n,char *jwt,size_t cap){
 snprintf(name,n,"%s",user);return sessao_token_copiar(jwt,cap);
}
int sessao_token_email(const char *jwt,char *dst,size_t n){
 snprintf(dst,n,"%s@EXAMPLE.test",jwt);return !!*jwt;
}
char *rede_postar_seguro_st(const char *url,int t,const char *const *headers,const char *body,int *status){
 assert(!strcmp(url,BP_URL)&&!strcmp(headers[1],"Authorization: Bearer fixture"));
 char query[128];assert(js_texto_raiz(body,"query",query,sizeof query)&&!strcmp(query,"A \"mystery\""));
 assert(!strstr(body,"fixture"));posted++;*status=200;return NULL;
}
int cat_n(void){return 1;}
int cat_indice_busca(const CatItem *x){return -1;}
const CatItem *cat_item(int i){return NULL;}
int cat_visto(const CatItem *x){return 0;}
int cat_historico_estado_id(const char *a,const char *b){return 0;}
int vistoep_contar(const char *id){return !strcmp(id,"tt1234567");}
int prog_ler(ProgRegistro *r,int max){
 assert(max>1);
 r[0]=(ProgRegistro){.contentId="tmdb:t74",.tipo="series",.tocou=-1,.posSeg=60,.episodio=2};
 r[1]=(ProgRegistro){.contentId="tmdb:t73",.tipo="series",.tocou=1,.posSeg=60,.episodio=1};
 return 2;
}
int prog_tocou(const char *id){return !strcmp(id,"tmdb:72")?1:-1;}
int cat_acrescentar_lote(const CatItem *v,int n,int *ids){
 assert(n==1&&!strcmp(v->tipo,"movie")&&!strcmp(v->imdb,"tt1234569"));
 ids[0]=42;return 1;
}
static const char *feed="{\"state\":\"ready\",\"joint\":1,\"custom\":[],\"weekly\":["
 "{\"title\":\"Watched\",\"poster\":\"/1.jpg\",\"kind\":\"tv\",\"tmdbId\":71,\"imdb\":\"tt1234567\"},"
 "{\"title\":\"Started\",\"poster\":\"/2.jpg\",\"kind\":\"tv\",\"tmdbId\":72,\"imdb\":\"tt1234568\"},"
 "{\"title\":\"Partway\",\"poster\":\"/2.jpg\",\"kind\":\"tv\",\"tmdbId\":74,\"imdb\":\"tt1234570\"},"
 "{\"title\":\"Valid\",\"poster\":\"/3.jpg\",\"kind\":\"movie\",\"tmdbId\":73,\"imdb\":\"tt1234569\"},"
 "{\"title\":\"Bad\"}]}";
static void sendFixture(const char *action,const char *text,unsigned gen){
 Job j={.generation=gen,.status=200,.body=(char *)text};
 strcpy(j.action,action);received(&j,100);
}
int main(void){
 scope();assert(ui.enabled&&ui.screen==BP_OFF);
 Job ask={.action="ask",.query="A \"mystery\""};
 sendJob(&ask);assert(posted==1);
 sendFixture("feed",feed,generation);
 int indices[10];
 assert(counts[0]==4&&bp_row(0,indices,10)==1&&indices[0]==42);
 unsigned old=generation;profile=2;scope();
 sendFixture("feed",feed,old);
 assert(ui.enabled&&!cards&&!bp_row(0,indices,10));
 ui.screen=BP_LOADING;
 sendFixture("ask","{\"state\":\"ready\",\"custom\":[{\"title\":\"Valid\",\"poster\":\"/3.jpg\",\"kind\":\"movie\",\"tmdbId\":73,\"imdb\":\"tt1234569\"}]}",generation);
 assert(ui.screen==BP_READY&&bp_row(1,indices,6)==1);
 bp_close();
 sendFixture("feed",feed,generation);assert(cards);
 Job denied={.generation=generation,.action="feed",.status=403};received(&denied,0);
 assert(!cards);
 strcpy(queued,"old query");user="other";scope();assert(!ui.enabled&&!*queued);
 sendJob(&ask);assert(posted==1);
 user="";scope();assert(!ui.enabled);
 puts("PASS household scope, typed playback IDs, stale profile, revocation and Ask escaping");
}
