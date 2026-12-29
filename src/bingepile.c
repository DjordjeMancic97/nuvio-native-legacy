#include "bingepile.h"
#if NV_LG_CLASSIC_UI
#include "catalogo.h"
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

typedef struct {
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

static void clearCards(void) {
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
    if(*j->query)jsw_cs(&w,"query",j->query);
    jsw_obj_fim(&w);
    const char *body=jsw_texto_final(&w);
    if(body)j->body=rede_postar_seguro_st(BP_URL,85,headers,body,&j->status);
    jsw_livre(&w);
  }else j->status=403;
  __atomic_store_n(&j->done,1,__ATOMIC_RELEASE);
  return NULL;
}
static void errorPanel(const char *msg) {
  ui.message=msg;
  if(ui.screen!=BP_OFF)ui.screen=BP_ERROR;
}
static void start(const char *action,const char *query) {
  if(request) {errorPanel("Another request is running. Try again shortly.");return;}
  Job *j=calloc(1,sizeof *j);
  if(!j){errorPanel("Please try again.");return;}
  j->generation=generation;
  snprintf(j->action,sizeof j->action,"%s",action);
  snprintf(j->query,sizeof j->query,"%s",query);
  pthread_t worker;
  if(pthread_create(&worker,NULL,sendJob,j)){free(j);errorPanel("Please try again.");return;}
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
      n++;
    }
    p=js_prox(end);
  }
  return n;
}
static void received(const Job *j,Uint32 now) {
  if(j->generation!=generation)return;
  char state[20]="";
  due=now+120000;
  if(j->status==403||j->status==401)clearCards();
  if(j->status!=200||!j->body||!js_texto_raiz(j->body,"state",state,sizeof state)||strcmp(state,"ready")){
    if(ui.screen==BP_LOADING)errorPanel(j->status==429?"Request limit reached. Try later.":
      j->status==403?"Could not verify your Nuvio sign-in.":"BingePile unavailable. Please try again.");
    return;
  }
  CatItem *next=calloc(22,sizeof *next);
  if(!next){if(ui.screen==BP_LOADING)errorPanel("Please try again.");return;}
  clearCards();cards=next;
  counts[0]=parseCards(j->body,"weekly",cards,16);
  counts[1]=parseCards(j->body,"custom",cards+16,6);
  due=now+15*60000;
  if(ui.screen==BP_LOADING){
    ui.screen=BP_READY;
    ui.message=counts[1]?"Find your picks on Home under Ask BingePile.":"No new matches. Try a different question.";
  }
}
const BpPanel *bp_panel(void){return &ui;}
void bp_close(void){
  if(ui.screen==BP_INPUT)teclado_fechar_imediato();
  ui.screen=BP_OFF;
}
void bp_input(float dt,Uint32 now){
  if(ui.screen!=BP_INPUT)return;
  teclado_atualizar(dt,now);
  int result=teclado_resultado();
  if(result==TECLADO_NADA)return;
  ui.screen=BP_OFF;
  if(result==TECLADO_PRONTO&&ui.enabled&&*teclado_texto()){
    ui.screen=BP_LOADING;
    if(request&&!*queued)
      snprintf(queued,sizeof queued,"%s",teclado_texto());
    else start("ask",teclado_texto());
  }
  teclado_esquecer();
}
int bp_event(const SDL_Event *e) {
  if(e->type==SDL_QUIT)return 0;
  if(ui.screen==BP_INPUT){teclado_evento(e);return 1;}
  if(e->type!=SDL_KEYDOWN)return ui.screen!=BP_OFF;
  SDL_Keycode key=e->key.keysym.sym;
  if(ui.screen==BP_OFF) {
    if(teclado_aberto()||(e->key.keysym.scancode!=NV_SCANCODE_GREEN&&key!=SDLK_F2))return 0;
    scope();
    if(!ui.enabled)return 0;
    if(e->key.repeat)return 1;
    if(*queued || (request && !strcmp(request->action,"ask") && request->generation==generation)){
      ui.screen=BP_LOADING;
      return 1;
    }
    ui.screen=BP_INPUT;
    teclado_abrir_com("Ask BingePile","Try a mind-bending mystery miniseries",320,
                      "abcdefghijklmnopqrstuvwxyz0123456789 ",NULL);
    teclado_aceitar_utf8(1);
    return 1;
  }
  if(!e->key.repeat&&(key==SDLK_ESCAPE||key==SDLK_AC_BACK||key==SDLK_BACKSPACE||
     key==SDLK_RETURN||key==SDLK_KP_ENTER))bp_close();
  return 1;
}
unsigned bp_tick(Uint32 now,int home) {
  scope();
  if(request&&__atomic_load_n(&request->done,__ATOMIC_ACQUIRE)){
    int reopen=*queued && ui.screen==BP_LOADING;
    if(reopen)ui.screen=BP_OFF;
    received(request,now);free(request->body);free(request);request=NULL;
    if(*queued && ui.enabled){
      if(reopen)ui.screen=BP_LOADING;
      start("ask",queued);
      memset(queued,0,sizeof queued);
    }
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
int bp_row(int custom,int *out,int capacity){
  if(!cards||!cat_n()||!ui.enabled||capacity<1)return 0;
  if(capacity>16)capacity=16;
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
    out[n++]=idx;
  }
  free(rows);
  if(missing){
    int added=cat_acrescentar_lote(batch,missing,ids);
    for(int i=0;i<added;i++)out[slots[i]]=ids[i];
    if(added<missing){
      int kept=0;
      for(int i=0;i<n;i++)if(out[i]>=0)out[kept++]=out[i];
      n=kept;
    }
    free(batch);
  }
  return n;
}
#endif
