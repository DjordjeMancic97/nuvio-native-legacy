// Synthetic accounts only. An unverified local match never authorizes the server.
#define NV_BP_FILTER "23086e9cbbbe263c9b39976881ee562f52d717b74294bc8bbd7549eb1a3b08e3"
#include "../src/bingepile.c"
#include <assert.h>
static int profile=1;
static const char *user="fixture";
static int posted;
static Uint32 clockMs=1000;
Uint32 SDL_GetTicks(void){return clockMs;}
static int pointerHeld;
int ponteiro_ok_longo(void){return pointerHeld;}
int ctx_aberto(void){return 0;}
void ilha_atividade(const char *text,float progress){}
const char *i18n(const char *s){return s;}
static void releaseOK(void){
 SDL_Event e={.type=SDL_KEYUP};
 e.key.keysym.sym=SDLK_RETURN;
 assert(bp_event(&e));
}
static char draft[321];
static int keyboardResult;
void teclado_atualizar(float dt,Uint32 now){}
int teclado_resultado(void){return keyboardResult;}
const char *teclado_texto(void){return draft;}
void teclado_esquecer(void){keyboardResult=TECLADO_NADA;}
void teclado_fechar_imediato(void){}
int teclado_aberto(void){return ui.screen==BP_INPUT;}
void teclado_evento(const SDL_Event *e){}
void teclado_aceitar_utf8(int enabled){}
void teclado_abrir_com(const char *title,const char *hint,int limit,const char *keys,const char *text){
 snprintf(draft,sizeof draft,"%s",text?text:"");
}
unsigned cat_revisao_itens(void){return 1;}
unsigned vistoep_revisao(void){return 1;}
unsigned prog_revisao(void){return 1;}
static void key(SDL_Keycode code){
 SDL_Event e={.type=SDL_KEYDOWN};
 e.key.keysym.sym=code;
 assert(bp_event(&e));
}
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
 assert(js_array_presente(body,NULL,"turns"));
 if(posted){
   assert(strstr(body,"\"titles\":[\"Valid\"]")&&strstr(body,"\"focus\":\"Valid\""));
   assert(!strstr(body,"Watched")&&!strstr(body,"tt1234569")&&!strstr(body,"/3.jpg"));
 }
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
 assert(counts[0]==4&&bp_weekly(indices,10)==1&&indices[0]==42);
 unsigned old=generation;profile=2;scope();
 sendFixture("feed",feed,old);
 assert(ui.enabled&&!cards&&!bp_weekly(indices,10));
 strcpy(ui.query,"A mystery");
 ui.saved=ui.screen=BP_LOADING;
 bp_activate(BP_BACKGROUND);
 assert(ui.screen==BP_OFF);
 sendFixture("ask","{\"state\":\"ready\",\"custom\":["
    "{\"title\":\"Watched\",\"poster\":\"/1.jpg\",\"kind\":\"tv\",\"tmdbId\":71,\"imdb\":\"tt1234567\",\"reason\":\"Skip\"},"
    "{\"title\":\"Valid\",\"poster\":\"/3.jpg\",\"kind\":\"movie\",\"tmdbId\":73,\"imdb\":\"tt1234569\",\"reason\":\"Twisty\"}]}",generation);
 assert(ui.screen==BP_OFF&&ui.saved==BP_READY);
 sendFixture("feed",feed,generation);
 key(SDLK_F2);
 assert(ui.screen==BP_READY&&ui.count==1&&ui.focus==0);
 assert(!strcmp(ui.picks[0].reason,"Twisty")&&!strcmp(ui.picks[0].title,"Valid"));
 key(SDLK_RETURN);assert(bp_take_selection()==-1);
 releaseOK();assert(bp_take_selection()==42&&bp_take_selection()==-1);
 key(SDLK_RETURN);
 assert(bp_take_menu(clockMs+NV_HOLD_MS-1,NULL)==-1);
 clockMs+=NV_HOLD_MS;
 int released=-1;
 assert(bp_take_menu(clockMs,&released)==0&&!released&&bp_take_menu(clockMs,NULL)==-1);
 releaseOK();
 assert(bp_take_selection()==-1&&ui.screen==BP_READY&&ui.focus==0);
 key(SDLK_RETURN);pointerHeld=1;releaseOK();pointerHeld=0;
 assert(bp_take_menu(clockMs,&released)==0&&released&&bp_take_selection()==-1);
 key(SDLK_RETURN);
 key(SDLK_UP);assert(ui.focus==BP_FOLLOW);
 releaseOK();
 assert(bp_take_menu(clockMs+NV_HOLD_MS,NULL)==-1&&bp_take_selection()==-1);
 key(SDLK_RIGHT);assert(ui.focus==BP_EDIT);
 key(SDLK_RIGHT);assert(ui.focus==BP_NEW);
 key(SDLK_RIGHT);assert(ui.focus==BP_CLOSE);
 key(SDLK_DOWN);assert(ui.focus==0);
 bp_activate(BP_EDIT);
 assert(ui.screen==BP_INPUT&&!strcmp(draft,"A mystery"));
 keyboardResult=TECLADO_CANCELOU;bp_input(0,0);
 bp_activate(BP_FOLLOW);assert(ui.screen==BP_INPUT&&!*draft);
 Job busy={.action="feed"};request=&busy;
 strcpy(draft,"What about the first one?");keyboardResult=TECLADO_PRONTO;bp_input(0,0);
 assert(ui.screen==BP_LOADING&&turnCount==1&&!strcmp(turns[0].focus,"Valid"));
 assert(turns[0].count==1&&!strcmp(turns[0].titles[0],"Valid"));
 ask.turnCount=turnCount;ask.turns[0]=turns[0];sendJob(&ask);assert(posted==2);
 request=NULL;queued[0]=0;
 sendFixture("ask","{\"state\":\"ready\",\"recommendations\":false,\"answer\":\"A mystery.\",\"custom\":[]}",generation);
 assert(ui.screen==BP_READY&&!ui.count&&!strcmp(ui.answer,"A mystery.")&&ui.focus==BP_FOLLOW);
 key(SDLK_RIGHT);assert(ui.focus==BP_TOGGLE);
 key(SDLK_RETURN);assert(ui.count==1&&!strcmp(ui.picks[0].title,"Valid"));
 key(SDLK_UP);key(SDLK_RIGHT);key(SDLK_RETURN);
 assert(!ui.count&&!strcmp(ui.answer,"A mystery."));
 bp_activate(BP_NEW);keyboardResult=TECLADO_CANCELOU;bp_input(0,0);
 assert(ui.screen==BP_READY&&turnCount==1);
 bp_activate(BP_NEW);request=&busy;strcpy(draft,"New topic");keyboardResult=TECLADO_PRONTO;bp_input(0,0);
 assert(!turnCount&&!*ui.answer);
 request=NULL;queued[0]=0;
 ui.screen=ui.saved=BP_LOADING;ui.focus=BP_BACKGROUND;
 sendFixture("ask","{\"state\":\"ready\",\"custom\":[]}",generation);
 assert(ui.screen==BP_READY&&!ui.count&&ui.focus==BP_FOLLOW);
 key(SDLK_ESCAPE);
 ui.screen=ui.saved=BP_LOADING;ui.focus=BP_BACKGROUND;
 key(SDLK_RETURN);
 sendFixture("ask","{}",generation);
 assert(ui.screen==BP_OFF&&ui.saved==BP_ERROR);
 key(SDLK_F2);assert(ui.screen==BP_ERROR&&ui.focus==BP_RETRY);
 key(SDLK_ESCAPE);
 sendFixture("feed",feed,generation);assert(cards);
 Job denied={.generation=generation,.action="feed",.status=403};received(&denied,0);
 assert(!cards&&ui.saved==BP_OFF&&!ui.count&&!*ui.query);
 for(int n=0;n<6;n++){snprintf(ui.query,sizeof ui.query,"q%d",n);rememberTurn();}
 assert(turnCount==4&&!strcmp(turns[0].question,"q2")&&!strcmp(turns[3].question,"q5"));
 strcpy(queued,"old query");user="other";scope();
 assert(!ui.enabled&&!*queued&&!turnCount&&!*turns[0].question);
 sendJob(&ask);assert(posted==2);
 user="";scope();assert(!ui.enabled);
 puts("PASS household scope, typed playback IDs, stale profile, revocation, bounded conversation, follow-up, edit, reset and Ask escaping");
}
