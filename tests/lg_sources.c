// Run the player sheet without a video device, debrid account or remote server.
#define player_aberto lgFixturePlayer
#include "../src/streams.c"
#include <assert.h>
int lgFixturePlayer(void) { return 1; }

static void sourceKey(SDL_Keycode key) {
  SDL_Event e={.type=SDL_KEYDOWN};
  e.key.keysym.sym=key;
  stream_folha_evento(&e);
  e.type=SDL_KEYUP;
  stream_folha_evento(&e);
  stream_folha_atualizar(.016f,SDL_GetTicks());
}

void lg_test_sources(void) {
  const int count=267;
  Stream *v=calloc(count,sizeof *v);
  assert(v);
  for(int j=0;j<count;j++){
    Stream *s=v+j;
    snprintf(s->url,sizeof s->url,"https://fixture.invalid/%d.mp4",j);
    snprintf(s->provedor,sizeof s->provedor,"Fixture %d",j%2);
    snprintf(s->arquivo,sizeof s->arquivo,"Test.%03d.mp4",j);
    snprintf(s->hashTorrent,sizeof s->hashTorrent,"%040d",j+1);
    s->fileIdx=-1; s->mp4=1; s->tamanhoMB=100+j;
    s->altura=j%2?1080:2160;
    s->semeadores=j; s->temSemeadores=j!=1;
  }
  v[266].emCache=1; // Claim alone never establishes a hit.
  lgRecord(&v[42],1,SDL_GetTicks());
  lgRecord(&v[77],1,SDL_GetTicks());
  lgRecord(&v[23],0,SDL_GetTicks());
  assert(lgEvidence(&v[42],v[42].lgTbChecked+120000)==0);
  assert(!lgEvidence(&v[266],SDL_GetTicks()));
  stream_definir_alvo("tt1234567");
  stream_definir_lista(v,count);
  free(v);
  stream_definir_atual(42);
  stream_folha_abrir();
  assert(lgSheet() && nOrdem==count);
  assert(ordem[0]==77 && ordem[1]==42 && ordem[2]==266 && ordem[count-1]==23);
  assert(filtrado(foco)==42);
  sourceKey(SDLK_F2);
  assert(grupo==-1 && botaoDe(foco)==BT_LG_QUALITY);
  sourceKey(SDLK_RETURN);
  assert(lgQuality==1 && nOrdem==134 && ordem[0]==42);
  sourceKey(SDLK_RIGHT);sourceKey(SDLK_RETURN);
  assert(lgSort==LG_SEEDS && ordem[0]==266);
  sourceKey(SDLK_RETURN);
  assert(lgSort==LG_SMALL && ordem[0]==0);
  sourceKey(SDLK_LEFT);sourceKey(SDLK_RETURN);
  assert(lgQuality==2 && nOrdem==133 && atual==42);
  while(foco<nBotoes()-1 && botaoDe(foco)!=BT_CACHE)sourceKey(SDLK_RIGHT);
  assert(botaoDe(foco)==BT_CACHE);
  sourceKey(SDLK_RETURN);
  assert(nOrdem==1 && ordem[0]==77);
  conferenciaPublicar(77,stream_lista_geracao(),FA_RUIM);
  stream_folha_atualizar(.016f,SDL_GetTicks());
  assert(!lgVerified(77) && nOrdem==0 && vazioF11()==FV_FILTRO);
  int exposed=filtroRevelado;
  mostrarTodas();
  montar(automaticaDaFolha());
  assert(nOrdem==count && filtroRevelado==exposed && !lgQuality && !soCache);
  assert(ordem[count-1]==77);
  sourceKey(SDLK_ESCAPE);
  stream_definir_lista(NULL,0);
  puts("LG Sources: 267 rows, seed and size order, quality, cache evidence and recovery PASS");
}
