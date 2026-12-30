#include "bingepile.h"
#if NV_LG_CLASSIC_UI
#include "catalogo.h"
#include "ctxlista.h"
#include "perfis.h"
#include "sessao.h"
#include "layout.h"
#include "nuvem.h"
#include "teclado.h"
#include "jsw.h"
#include "sha256.h"
#include <ctype.h>
#ifndef NV_BP_FILTER
#define NV_BP_FILTER ""
#endif
#include "js.h"
#include "rede.h"
#include "progresso.h"
#include "vistoep.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

// Only successful exchanges are eligible for the next request. Hold a private
// copy per worker so changing profiles cannot change an in-flight prompt.
enum { MAX_TURNS=4 };
typedef struct {
  char question[321], answer[1921], titles[6][160], focus[160];
  int count;
} Turn;
static Turn turns[MAX_TURNS];
static int turnCount, inputMode;
typedef struct {
  Turn turns[MAX_TURNS];
  int turnCount;
  char action[12], query[321];
  unsigned generation;
  int status, done;
  char *body;
} Job;
// The renderer owns all state except the worker's private result until done.
static Job *request;
static BpPanel ui;
static char account[128];
static int profileId;
static char queued[321];
static Uint32 due;
static unsigned generation, revision, itemRevision, watchedRevision, progressRevision;
static CatItem *cards;
static int counts[2];
static char reasons[6][721];
static int selection=-1;
static CtxHold posterHold;
static int menuPending;

static void cancelHold(void){
  ctxhold_cancelar(&posterHold);
  menuPending=0;
}
static unsigned pickItems, pickWatched, pickProgress;

static void resetPicks(void) {
  cancelHold();
  memset(ui.picks,0,sizeof ui.picks);
  ui.count=ui.current=0;
  selection=-1;
}

static void forgetChat(void){
  ui.canReview=ui.reviewing=0;
  counts[1]=turnCount=0;
  memset(turns,0,sizeof turns);
}
static void rememberTurn(void){
  if(turnCount==MAX_TURNS){
    memmove(turns,turns+1,sizeof(Turn)*(MAX_TURNS-1));
    turnCount--;
  }
  Turn *t=&turns[turnCount++];
  memset(t,0,sizeof *t);
  strcpy(t->question,ui.query);
  strcpy(t->answer,ui.answer);
  t->count=ui.count;
  for(int i=0;i<ui.count;i++)snprintf(t->titles[i],sizeof t->titles[i],"%s",ui.picks[i].title);
  if(ui.current<ui.count)strcpy(t->focus,t->titles[ui.current]);
}
static void clearCards(void) {
  forgetChat();
  ui.answer[0]=0;
  resetPicks();
  memset(reasons,0,sizeof reasons);
  ui.saved=BP_OFF;
  ui.query[0]=0;
  free(cards); cards=NULL; counts[0]=counts[1]=0; revision++;
}
// Avoid contacting the household service for other accounts. Only the
// service may authorize a request, using a fresh check against Nuvio.
static int matches(const char *jwt) {
  char email[320],hash[65];
  unsigned char digest[32];
  static const char prefix[]="nuvio-lg-household:";
  if(!*NV_BP_FILTER || !sessao_token_email(jwt,email,sizeof email))return 0;
  for(char *c=email;*c;c++)*c=(char)tolower((unsigned char)*c);
  Sha sha;
  sha_ini(&sha);
  sha_add(&sha,(const unsigned char *)prefix,sizeof prefix-1);
  sha_add(&sha,(const unsigned char *)email,strlen(email));
  sha_fim(&sha,digest);hex(digest,32,hash);
  return !strcmp(hash,NV_BP_FILTER);
}
static void scope(void) {
  const char *name=sessao_usuario();
  int id=perfis_ativo();
  if(!name || strlen(name)>=sizeof account)name="";
  if(!strcmp(name,account)&&profileId==id)return;
  generation++; clearCards(); due=0;queued[0]=0;
  if(ui.screen==BP_INPUT)teclado_fechar_imediato();
  memset(&ui,0,sizeof ui);
  strcpy(account,name);profileId=id;
  char user[sizeof account],jwt[NV_TOKEN_CAP];
  ui.enabled=*name && sessao_identidade_local_copiar(user,sizeof user,jwt,sizeof jwt)
             && !strcmp(user,name) && matches(jwt);
}
static void *sendJob(void *arg) {
  Job *j=arg;
  char jwt[NV_TOKEN_CAP],auth[NV_TOKEN_CAP+32];
  if(sessao_token_copiar(jwt,sizeof jwt)&&matches(jwt)&&!strpbrk(jwt,"\r\n")){
    snprintf(auth,sizeof auth,"Authorization: Bearer %s",jwt);
    const char *headers[]={"Content-Type: application/json",auth,NULL};
    Jsw w;jsw_iniciar(&w);jsw_obj_ini(&w);
    jsw_cs(&w,"action",j->action);
    if(*j->query){
      jsw_cs(&w,"query",j->query);
      jsw_chave(&w,"turns");jsw_arr_ini(&w);
      for(int i=0;i<j->turnCount;i++){
        const Turn *t=&j->turns[i];
        jsw_obj_ini(&w);
        jsw_cs(&w,"question",t->question);jsw_cs(&w,"answer",t->answer);
        jsw_cs(&w,"focus",t->focus);
        jsw_chave(&w,"titles");jsw_arr_ini(&w);
        for(int k=0;k<t->count;k++)jsw_str(&w,t->titles[k]);
        jsw_arr_fim(&w);jsw_obj_fim(&w);
      }
      jsw_arr_fim(&w);
    }
    jsw_obj_fim(&w);
    const char *body=jsw_texto_final(&w);
    if(body)j->body=rede_postar_seguro_st(BP_URL,85,headers,body,&j->status);
    jsw_livre(&w);
  }else j->status=403;
  __atomic_store_n(&j->done,1,__ATOMIC_RELEASE);
  return NULL;
}
static void display(BpScreen state, const char *msg, int focus) {
  ui.saved=state;
  ui.message=msg;
  ui.focus=focus;
  if(ui.screen!=BP_OFF)ui.screen=state;
}
static void errorPanel(const char *msg) {
  display(BP_ERROR,msg,BP_RETRY);
}
static void start(const char *action,const char *query) {
  int asking=!strcmp(action,"ask");
  if(request)return;
  Job *j=calloc(1,sizeof *j);
  if(!j){if(asking)errorPanel("Please try again.");return;}
  j->generation=generation;
  if(asking){
    j->turnCount=turnCount;
    memcpy(j->turns,turns,turnCount*sizeof(Turn));
  }
  snprintf(j->action,sizeof j->action,"%s",action);
  snprintf(j->query,sizeof j->query,"%s",query);
  pthread_t worker;
  if(pthread_create(&worker,NULL,sendJob,j)){free(j);if(asking)errorPanel("Please try again.");return;}
  pthread_detach(worker); request=j;
}
static int parseCards(const char *json,const char *field,CatItem *out,int max) {
  int n=0;
  for(const char *p=js_array(json,NULL,field);p && *p=='{' && n<max;) {
    const char *end=js_fim(p);
    if(!end || end<=p)break;
    char kind[12],art[180],background[180];
    CatItem *c=out+n;
    memset(c,0,sizeof *c);
    c->tmdb=js_int(p,end,"tmdbId",0);
    if(c->tmdb>0 && js_texto(p,end,"imdb",c->imdb,sizeof c->imdb) &&
       !strncmp(c->imdb,"tt",2) && strlen(c->imdb)>=9 && strspn(c->imdb+2,"0123456789")==strlen(c->imdb)-2 &&
       js_texto(p,end,"title",c->titulo,sizeof c->titulo) && c->titulo[0] &&
       js_texto(p,end,"kind",kind,sizeof kind) && (!strcmp(kind,"tv")||!strcmp(kind,"movie")) &&
       js_texto(p,end,"poster",art,sizeof art) && art[0]=='/') {
      strcpy(c->tipo,!strcmp(kind,"tv")?"series":"movie");
      snprintf(c->poster,sizeof c->poster,"https://image.tmdb.org/t/p/w500%s",art);
      if(js_texto(p,end,"backdrop",background,sizeof background)&&background[0]=='/')
        snprintf(c->backdrop,sizeof c->backdrop,"https://image.tmdb.org/t/p/w1280%s",background);
      if(!strcmp(field,"custom")){
        reasons[n][0]=0;
        js_texto(p,end,"reason",reasons[n],sizeof reasons[n]);
      }
      n++;
    }
    p=js_prox(end);
  }
  return n;
}
// Keep the source card alongside its catalog index. Filtering out a watched
// title must also skip its artwork and explanation.
static int buildRow(int custom,int *out,int capacity);
static void refreshPicks(void) {
  int ids[6];
  int slot=ui.focus>=0&&ui.focus<ui.count?ui.picks[ui.focus].slot:-1;
  ui.count=buildRow(1,ids,6);
  if(slot<0 || ui.focus>=ui.count || ui.picks[ui.focus].slot!=slot)cancelHold();
  if(ui.current>=ui.count)ui.current=0;
  if(ui.focus>=ui.count)ui.focus=ui.count?ui.current:BP_FOLLOW;
  pickItems=cat_revisao_itens();
  pickWatched=vistoep_revisao();
  pickProgress=prog_revisao();
}
static void received(const Job *j,Uint32 now) {
  if(j->generation!=generation)return;
  int asking=!strcmp(j->action,"ask");
  char state[20]="";
  due=now+120000;
  if(j->status==403||j->status==401){
    clearCards();
    if(!asking && ui.screen!=BP_INPUT && !*queued)ui.screen=BP_OFF;
    if(asking)snprintf(ui.query,sizeof ui.query,"%s",j->query);
  }
  if(j->status!=200||!j->body||!js_texto_raiz(j->body,"state",state,sizeof state)||strcmp(state,"ready")){
    if(asking)errorPanel(j->status==429?"Request limit reached. Try later.":
      j->status==403||j->status==401?"Could not verify your Nuvio sign-in.":"BingePile unavailable. Please try again.");
    return;
  }
  if(!cards)cards=calloc(22,sizeof *cards);
  if(!cards){if(asking)errorPanel("Please try again.");return;}
  counts[0]=parseCards(j->body,"weekly",cards,16);
  revision++;
  due=now+15*60000;
  // The household feed can include someone else's last answer. Only an
  // explicit Ask response belongs to the question on this Search screen.
  if(asking){
    resetPicks();
    ui.answer[0]=0;
    js_texto_raiz(j->body,"answer",ui.answer,sizeof ui.answer);
    const char *recommendations=js_valor_raiz_em(j->body,NULL,"recommendations");
    ui.reviewing=0;
    ui.canReview=turnCount && counts[1] && recommendations && !strncmp(recommendations,"false",5);
    if(!ui.canReview){
      counts[1]=parseCards(j->body,"custom",cards+16,6);
      refreshPicks();
    }
    if(!ui.count && (!*ui.answer || (recommendations&&!strncmp(recommendations,"true",4))))
      strcpy(ui.answer,"I couldn’t find a new match. Try a different genre or a broader request.");
    display(BP_READY,NULL,ui.count?0:BP_FOLLOW);
  }
}
const BpPanel *bp_panel(void){return &ui;}
void bp_close(void){
  cancelHold();
  if(ui.screen==BP_INPUT)teclado_fechar_imediato();
  ui.screen=BP_OFF;
  selection=-1;
}
static void editQuestion(int mode){
  inputMode=mode;
  ui.screen=BP_INPUT;
  const char *hint=mode==BP_FOLLOW?"Try “Only shorter shows” or “Who made the first one?”":
    "Try “Find something similar to Dark”";
  teclado_abrir_com(mode==BP_FOLLOW?"Follow up":"Ask BingePile",hint,320,
                    "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ?!.,'-:()&/\"",mode==BP_EDIT?ui.query:"");
  teclado_aceitar_utf8(1);
}
void bp_open(void){
  scope();
  if(!ui.enabled||ui.screen!=BP_OFF||teclado_aberto())return;
  if(ui.saved==BP_OFF)editQuestion(BP_NEW);
  else {
    ui.screen=ui.saved;
    if(ui.screen==BP_READY&&(!ui.canReview||ui.reviewing))refreshPicks();
  }
}
static void submit(void){
  ui.answer[0]=0;
  resetPicks();
  ui.screen=BP_LOADING;
  display(BP_LOADING,NULL,BP_BACKGROUND);
  if(request)snprintf(queued,sizeof queued,"%s",ui.query);
  else start("ask",ui.query);
}
void bp_input(float dt,Uint32 now){
  if(ui.screen!=BP_INPUT)return;
  teclado_atualizar(dt,now);
  int result=teclado_resultado();
  if(result==TECLADO_NADA)return;
  if(result==TECLADO_PRONTO&&ui.enabled&&teclado_texto()[strspn(teclado_texto()," \t\r\n")]){
    if(inputMode==BP_NEW)forgetChat();
    else if(inputMode==BP_FOLLOW)rememberTurn();
    snprintf(ui.query,sizeof ui.query,"%s",teclado_texto());
    submit();
  }else ui.screen=ui.saved;
  teclado_esquecer();
}
static int validTarget(int t){
  if(ui.screen==BP_LOADING)return t==BP_BACKGROUND;
  if(ui.screen!=BP_READY&&ui.screen!=BP_ERROR)return 0;
  if(t==BP_EDIT||t==BP_CLOSE)return 1;
  if(ui.screen==BP_ERROR)return t==BP_RETRY;
  if(t==BP_FOLLOW||t==BP_NEW)return 1;
  if(t==BP_TOGGLE)return ui.canReview;
  return t>=0&&t<ui.count;
}
void bp_focus(int target){
  if(!validTarget(target))return;
  if(ui.focus!=target)cancelHold();
  ui.focus=target;
  if(target>=0)ui.current=target;
}
void bp_activate(int target){
  if(!validTarget(target))return;
  bp_focus(target);
  if(target==BP_CLOSE||target==BP_BACKGROUND)bp_close();
  else if(target==BP_EDIT||target==BP_NEW||target==BP_FOLLOW)editQuestion(target);
  else if(target==BP_TOGGLE){
    ui.reviewing=!ui.reviewing;
    if(ui.reviewing){
      refreshPicks();
      if(!ui.count)ui.reviewing=ui.canReview=0;
    }else resetPicks();
    ui.focus=ui.count?0:BP_FOLLOW;
  }else if(target==BP_RETRY){
    if(*ui.query)submit();else editQuestion(BP_NEW);
  }else selection=target;
}
int bp_take_selection(void){
  int pos=selection;
  selection=-1;
  if(pos<0||ui.screen!=BP_READY||pos>=ui.count)return -1;
  if(pickItems!=cat_revisao_itens()){
    // Never open a different title after a catalog replacement.
    int slot=ui.picks[pos].slot;
    refreshPicks();
    for(int i=0;i<ui.count;i++)if(ui.picks[i].slot==slot)return ui.picks[i].index;
    return -1;
  }
  return ui.picks[pos].index;
}
// Return a poster position only once. The Search screen owns its geometry.
int bp_take_menu(Uint32 now,int *released){
  if(ui.screen!=BP_READY||ui.focus<0||ui.focus>=ui.count)return -1;
  if(!menuPending&&!ctxhold_passo(&posterHold,now,1))return -1;
  // A synthetic pointer hold can arrive as a completed down/up pair.
  if(released)*released=menuPending;
  cancelHold();
  return ui.focus;
}
int bp_event(const SDL_Event *e) {
  if(e->type==SDL_QUIT)return 0;
  if(ui.screen==BP_INPUT){teclado_evento(e);return 1;}
  if(ui.screen==BP_READY&&ui.focus>=0&&ui.focus<ui.count){
    switch(ctxhold_evento(&posterHold,e,1)){
      case CTXH_CONSUMIDO:return 1;
      case CTXH_LONGO:menuPending=1;return 1;
      case CTXH_TOQUE:bp_activate(ui.focus);return 1;
    }
  }
  if(e->type!=SDL_KEYDOWN)return ui.screen!=BP_OFF;
  SDL_Keycode key=e->key.keysym.sym;
  if(ui.screen==BP_OFF) {
    if(teclado_aberto()||(e->key.keysym.scancode!=NV_SCANCODE_GREEN&&key!=SDLK_F2))return 0;
    if(!e->key.repeat)bp_open();
    return ui.enabled;
  }
  if(key==SDLK_ESCAPE||key==SDLK_AC_BACK||key==SDLK_BACKSPACE||
     e->key.keysym.scancode==NV_SCANCODE_BACK){
    if(!e->key.repeat)bp_close();
  }else if(key==SDLK_RETURN||key==SDLK_KP_ENTER){
    if(!e->key.repeat)bp_activate(ui.focus);
  }else if(key==SDLK_UP&&ui.count&&ui.focus>=0)bp_focus(BP_FOLLOW);
  else if(key==SDLK_DOWN&&ui.count)bp_focus(ui.current);
  else if(key==SDLK_LEFT||key==SDLK_RIGHT){
    int dir=key==SDLK_RIGHT?1:-1;
    if(ui.focus>=0){
      int pos=ui.focus+dir;
      if(pos>=0&&pos<ui.count)bp_focus(pos);
    }else if(ui.screen==BP_READY){
      static const int actions[]={BP_FOLLOW,BP_TOGGLE,BP_EDIT,BP_NEW,BP_CLOSE};
      for(int i=0;i<5;i++)if(actions[i]==ui.focus){
        for(int j=i+dir;j>=0&&j<5;j+=dir)if(validTarget(actions[j])){bp_focus(actions[j]);break;}
        break;
      }
    }else if(ui.focus==BP_EDIT)bp_focus(dir>0?BP_CLOSE:BP_RETRY);
    else if((ui.focus==BP_CLOSE&&dir<0)||(ui.focus==BP_RETRY&&dir>0))bp_focus(BP_EDIT);
  }
  return 1;
}
unsigned bp_tick(Uint32 now,int home) {
  scope();
  if(request&&__atomic_load_n(&request->done,__ATOMIC_ACQUIRE)){
    received(request,now);free(request->body);free(request);request=NULL;
    if(*queued && ui.enabled){
      snprintf(ui.query,sizeof ui.query,"%s",queued);
      ui.saved=BP_LOADING;
      start("ask",queued);
      memset(queued,0,sizeof queued);
    }
  }
  if(!home && ui.screen==BP_READY && (!ui.canReview||ui.reviewing) && selection<0 &&
     (pickItems!=cat_revisao_itens()||pickWatched!=vistoep_revisao()||pickProgress!=prog_revisao()))
  {
    refreshPicks();
    if(ui.reviewing&&!ui.count)ui.canReview=ui.reviewing=0;
  }
  if(home && cards && (itemRevision!=cat_revisao_itens() || watchedRevision!=vistoep_revisao() ||
                       progressRevision!=prog_revisao())){
    itemRevision=cat_revisao_itens(); watchedRevision=vistoep_revisao();
    progressRevision=prog_revisao(); revision++;
  }
  if(home && ui.enabled && !request && ui.screen==BP_OFF && (!due||(Sint32)(now-due)>=0)){
    due=now+120000; start("feed","");
  }
  return revision;
}
int bp_weekly(int *out,int capacity){
  return buildRow(0,out,capacity);
}
static int buildRow(int custom,int *out,int capacity){
  if(!cards||!cat_n()||!ui.enabled||capacity<1)return 0;
  if(capacity>(custom?6:16))capacity=custom?6:16;
  int n=0,missing=0,slots[16],ids[16];
  CatItem *batch=NULL;
  // Read this profile only. A series can have episode progress without a
  // series-level record or an episode marked complete.
  ProgRegistro *rows=calloc(PROG_MAX,sizeof *rows);
  if(!rows)return 0;
  int history=prog_ler(rows,PROG_MAX);
  for(int i=0;i<counts[custom]&&n<capacity;i++){
    CatItem *c=cards+(custom?16:0)+i;
    int idx=cat_indice_busca(c);
    const CatItem *known=idx>=0?cat_item(idx):NULL;
    char alias[40];snprintf(alias,sizeof alias,"tmdb:%ld",c->tmdb);
    char typed[40];snprintf(typed,sizeof typed,"tmdb:%c%ld",!strcmp(c->tipo,"movie")?'m':'t',c->tmdb);
    int started=0;
    for(int r=0;r<history && !started;r++){
      const ProgRegistro *record=rows+r;
      if(record->posSeg<=0 || !record->tocou)continue;
      started=!strcmp(record->contentId,c->imdb)||!strcmp(record->contentId,typed)||
              (!strcmp(record->contentId,alias)&&!strcmp(record->tipo,c->tipo));
    }
    if(started||cat_visto(c)||vistoep_contar(c->imdb)>0||prog_tocou(c->imdb)>0||
       cat_historico_estado_id(typed,c->tipo)==1||vistoep_contar(typed)>0||
       (known&&known->progresso>0)||prog_tocou(alias)>0||vistoep_contar(alias)>0||
       cat_historico_estado_id(alias,c->tipo)==1)continue;
    if(idx<0){
      if(!batch)batch=calloc(capacity,sizeof *batch);
      if(!batch)break;
      slots[missing]=n;batch[missing++]=*c;
    }
    if(custom)ui.picks[n]=(BpPick){c->titulo,c->poster,reasons[i],c->tipo,idx,i};
    out[n++]=idx;
  }
  free(rows);
  if(missing){
    int added=cat_acrescentar_lote(batch,missing,ids);
    for(int i=0;i<added;i++)out[slots[i]]=ids[i];
    if(added<missing){
      int kept=0;
      for(int i=0;i<n;i++)if(out[i]>=0){
        if(custom)ui.picks[kept]=ui.picks[i];
        out[kept++]=out[i];
      }
      n=kept;
    }
    free(batch);
  }
  if(custom)for(int i=0;i<n;i++)ui.picks[i].index=out[i];
  return n;
}
#endif
