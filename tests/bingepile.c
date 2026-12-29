// Offline TV contract. The invitations and responses are fixtures.
#include "../src/bingepile.c"
#include <assert.h>
static int profile=1;
static char storage[64];
const char *sessao_usuario(void){return "fixture";}
int perfis_ativo(void){return profile;}
int dados_gravar(const char *p,const char *s){assert(!strcmp(p,"bp-fixture-1.dat"));strcpy(storage,s);return 1;}
char *dados_ler(const char *p){return profile==1 && storage[0]?strdup(storage):NULL;}
int dados_apagar(const char *p){storage[0]=0;return 1;}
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
 scope();
 sendFixture("start","{\"token\":\"0123456789abcdefghijklmnopqrstuv\",\"ticket\":\"abcdefghijklmnopqrstuvwxyz012345\"}",generation);
 assert(ui.screen==BP_SCAN&&ui.qr.lado>0&&!storage[0]);
 sendFixture("poll","{\"state\":\"together\"}",generation);
 assert(ui.screen==BP_CONFIRM&&ui.joint&&!storage[0]);
 sendFixture("confirm","{\"state\":\"linked\"}",generation);
 assert(ui.linked&&storage[0]);
 sendFixture("feed",feed,generation);
 int indices[10];
 assert(counts[0]==4&&bp_row(0,indices,10)==1&&indices[0]==42);
 unsigned old=generation;profile=2;scope();
 sendFixture("feed",feed,old);
 assert(!ui.linked&&!cards&&!bp_row(0,indices,10));
 profile=1;scope();assert(ui.linked);
 Job denied={.generation=generation,.action="feed",.status=403};received(&denied,0);
 assert(!storage[0]&&!ui.linked);
 puts("PASS pairing, typed playback IDs, two progress aliases, stale profile, revocation");
}
