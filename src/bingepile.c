#include "bingepile.h"
#if NV_LG_CLASSIC_UI
#include "catalogo.h"
#include "perfis.h"
#include "sessao.h"
#include "layout.h"
#include "dados.h"
#include "js.h"
#include "rede.h"
#include "progresso.h"
#include "vistoep.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

typedef struct {
  char action[12], token[33];
  unsigned generation;
  int status, done;
  char *body;
} Job;
// The renderer owns all state except the worker's private result until done.
static Job *request;
static BpPanel ui;
static char file[128], device[33], pending[33];
static Uint32 due, expires;
static unsigned generation, revision, itemRevision, watchedRevision, progressRevision;
static CatItem *cards;
static int counts[2];

static void clearCards(void) {
  free(cards); cards=NULL; counts[0]=counts[1]=0; revision++;
}
static int valid(const char *s) {
  return s && strlen(s)==32 && strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==32;
}
static void scope(void) {
  char path[128]="";
  const char *name=sessao_usuario();
  if(name && *name && strlen(name)<80 && strspn(name,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==strlen(name))
    snprintf(path,sizeof path,"bp-%s-%d.dat",name,perfis_ativo());
  if(!strcmp(path,file)) return;
  generation++; clearCards(); due=0; pending[0]=device[0]=0;
  memset(&ui,0,sizeof ui);
  strcpy(file,path);
  if(*file) {
    char *value=dados_ler(file);
    if(valid(value)){strcpy(device,value);ui.linked=1;}
    free(value);
  }
}
static void *sendJob(void *arg) {
  Job *j=arg;
  char payload[128];
  const char *headers[]={"Content-Type: application/json",NULL};
  snprintf(payload,sizeof payload,"{\"action\":\"%s\",\"token\":\"%s\"}",j->action,j->token);
  j->body=rede_postar_seguro_st(BP_URL,!strcmp(j->action,"feed")?85:12,headers,payload,&j->status);
  __atomic_store_n(&j->done,1,__ATOMIC_RELEASE);
  return NULL;
}
static void errorPanel(const char *msg) {
  ui.message=msg;
  if(ui.screen!=BP_OFF)ui.screen=BP_ERROR;
}
static void start(const char *action,const char *token) {
  if(request) {errorPanel("Another request is running. Try again shortly.");return;}
  Job *j=calloc(1,sizeof *j);
  if(!j){errorPanel("Please try again.");return;}
  j->generation=generation;
  snprintf(j->action,sizeof j->action,"%s",action);
  snprintf(j->token,sizeof j->token,"%s",token);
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
static void unlinkLocal(void) {
  dados_apagar(file); device[0]=pending[0]=0; ui.linked=0;
  clearCards(); generation++; ui.screen=BP_OFF;
}
static void received(const Job *j,Uint32 now) {
  const char *json=j->body;
  char state[20]="";
  if(j->generation!=generation)return;
  if(j->status!=200||!json){
    if(j->status==403 && ui.linked){unlinkLocal();return;}
    if(!strcmp(j->action,"feed")){clearCards();due=now+120000;}
    errorPanel(j->status==429?"Too many attempts. Try later.":"BingePile unavailable. Check the connection and retry.");
    return;
  }
  js_texto(json,NULL,"state",state,sizeof state);
  if(!strcmp(j->action,"start")){
    char ticket[33]="",url[135];
    js_texto(json,NULL,"token",pending,sizeof pending);
    js_texto(json,NULL,"ticket",ticket,sizeof ticket);
    snprintf(url,sizeof url,BP_URL "#%s",ticket);
    if(!valid(ticket)||!valid(pending)||!qr_gerar(&ui.qr,url)){errorPanel("Invalid pairing response.");return;}
    ui.screen=BP_SCAN; expires=now+295000; due=now+3000;
  }else if(!strcmp(j->action,"poll")){
    if(!strcmp(state,"pending")){due=now+3000;return;}
    if(strcmp(state,"personal")&&strcmp(state,"together")){errorPanel("Scan again.");return;}
    ui.joint=!strcmp(state,"together"); ui.screen=BP_CONFIRM;
  }else if(!strcmp(j->action,"confirm")&&!strcmp(state,"linked")){
    if(!dados_gravar(file,pending)){errorPanel("Link could not be saved. Unlink on your phone.");return;}
    strcpy(device,pending);pending[0]=0;ui.linked=1;
    if(ui.screen!=BP_OFF)ui.screen=BP_LINKED;
    qr_gerar(&ui.qr,BP_URL);due=0;
  }else if(!strcmp(j->action,"unlink")&&!strcmp(state,"unlinked"))unlinkLocal();
  else if(!strcmp(j->action,"feed")&&!strcmp(state,"ready")){
    clearCards();cards=calloc(22,sizeof *cards);
    if(cards){
      counts[0]=parseCards(json,"weekly",cards,16);
      counts[1]=parseCards(json,"custom",cards+16,6);
    }
    ui.joint=js_int(json,NULL,"joint",0)!=0;
    due=now+15*60000;
  }else errorPanel("Unexpected response. Try again.");
}
const BpPanel *bp_panel(void){return &ui;}
void bp_close(void){
  if(ui.screen==BP_OFF)return;
  if(!ui.linked && ui.screen!=BP_LOADING)generation++;
  ui.screen=BP_OFF;due=0;
}
int bp_event(const SDL_Event *e) {
  if(e->type!=SDL_KEYDOWN)return ui.screen!=BP_OFF && e->type==SDL_KEYUP;
  SDL_Keycode key=e->key.keysym.sym;
  if(ui.screen==BP_OFF) {
    if(e->key.keysym.scancode!=NV_SCANCODE_GREEN&&key!=SDLK_F2)return 0;
    if(e->key.repeat)return 1;
    scope();
    ui.screen=BP_LOADING;
    if(!*file)errorPanel("Sign in to Nuvio first.");
    else if(ui.linked){ui.screen=BP_LINKED;qr_gerar(&ui.qr,BP_URL);}
    else start("start","");
    return 1;
  }
  if(e->key.repeat)return 1;
  if(key==SDLK_ESCAPE||key==SDLK_AC_BACK||key==SDLK_BACKSPACE){
    if(ui.screen==BP_REMOVE)ui.screen=BP_LINKED;
    else if(ui.screen==BP_LOADING && !ui.linked && !pending[0]){generation++;ui.screen=BP_OFF;}
    else bp_close();
  }else if(ui.screen==BP_LINKED && key==SDLK_DOWN)ui.screen=BP_REMOVE;
  else if(key==SDLK_RETURN||key==SDLK_KP_ENTER) {
    if(ui.screen==BP_CONFIRM){ui.screen=BP_LOADING;start("confirm",pending);}
    else if(ui.screen==BP_REMOVE){ui.screen=BP_LOADING;start("unlink",device);}
    else if(ui.screen==BP_LINKED||ui.screen==BP_ERROR)bp_close();
  }
  return 1;
}
unsigned bp_tick(Uint32 now,int home) {
  scope();
  if(request&&__atomic_load_n(&request->done,__ATOMIC_ACQUIRE)){
    received(request,now);free(request->body);free(request);request=NULL;
  }
  if(!request && ui.screen==BP_SCAN && (Sint32)(now-due)>=0){
    if((Sint32)(now-expires)>=0)errorPanel("Code expired. Close and scan again.");
    else start("poll",pending);
  }
  if(home && cards && (itemRevision!=cat_revisao_itens() || watchedRevision!=vistoep_revisao() ||
                       progressRevision!=prog_revisao())){
    itemRevision=cat_revisao_itens(); watchedRevision=vistoep_revisao();
    progressRevision=prog_revisao(); revision++;
  }
  if(home && ui.linked && !request && ui.screen==BP_OFF && (!due||(Sint32)(now-due)>=0)){
    due=now+120000; start("feed",device);
  }
  return revision;
}
int bp_row(int custom,int *out,int capacity){
  if(!cards||!cat_n()||!ui.linked||capacity<1)return 0;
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
