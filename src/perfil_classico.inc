// Resumo da LG (2.0.8). O relatório mensal, os serviços e as demais páginas
// continuam sendo os do Hub. Não há uma segunda busca nem um cache paralelo.
enum { PC_RITMO, PC_TITULOS, PC_AMIGOS, PC_MAIS };
static int pcPainel, pcLinha, pcHub;

static int pcResumo(void) {
  return pagAtual == 0 && !emTravas && !companionAberto && !perfil_infantil_ativo()
      && temDados && (estado == PERFIL_ESTADO_PRONTO || estado == PERFIL_ESTADO_ATUALIZANDO);
}

static int pcTitulos(void) {
  return dados.nDestaques > PERFIL_MAX_DESTAQUES ? PERFIL_MAX_DESTAQUES : dados.nDestaques;
}

static void pcFocar(int painel, int linha) {
  pcPainel = painel;
  pcLinha = linha;
}

static void pcEvento(SDL_Keycode k, int ok, int voltar) {
  int n = pcTitulos();
  if (voltar) { perfil_fechar(); return; }
  if (k == SDLK_LEFT) {
    if (pcPainel == PC_RITMO || pcPainel == PC_MAIS) sair = 1;
    else pcPainel = pcPainel == PC_AMIGOS && n ? PC_TITULOS : PC_RITMO;
  } else if (k == SDLK_RIGHT) {
    if (pcPainel < PC_AMIGOS) pcPainel = pcPainel == PC_RITMO && n ? PC_TITULOS : PC_AMIGOS;
  } else if (k == SDLK_UP) {
    if (pcPainel == PC_MAIS) {
      if (ajustes_menu_topo()) sair = 1;
      else pediuRelogio = 1;
    } else if (pcPainel == PC_TITULOS && pcLinha) pcLinha--;
    else pcPainel = PC_MAIS;
  } else if (k == SDLK_DOWN) {
    if (pcPainel == PC_MAIS) pcPainel = PC_RITMO;
    else if (pcPainel == PC_TITULOS && pcLinha + 1 < n) pcLinha++;
  } else if (ok) {
    if (pcPainel == PC_RITMO) pedirDiario = 1;
    else if (pcPainel == PC_TITULOS && pcLinha < n) escolhido = pcLinha;
    else if (pcPainel == PC_AMIGOS) pmTopoAgir(1);
    else { pcHub = 1; focoZ1 = Z1_MES; }
  }
}

static void pcTexto(TxtEstilo estilo, const char *s, float escala, float x, float y,
                    float w, int cinza, float a) {
  float r, g, b;
  acento(&r, &g, &b);
  TxtLinha t = txt_linha_corta_bruta(estilo, s,
      cinza < 0 ? r * 255 : cinza, cinza < 0 ? g * 255 : cinza,
      cinza < 0 ? b * 255 : cinza, 255, w / escala);
  txt_desenhar_rect(t, (GfxRect){roundf(x), roundf(y), t.w * escala, t.h * escala}, 1, 1, 1, a);
}

static void pcCartao(GfxRect r, float a) {
  if (ajustes_vidro()) gfx_cor(r, 24.f / r.h, .92f, .93f, 1, .06f * a);
  else gfx_cor(r, 24.f / r.h, .082f, .086f, .102f, a);
}

static void pcDesenhar(Uint32 ms, float a) {
  float x = ajustes_conteudo_x(), w = NV_TELA_W - x - NV_LEGACY_CONTENT_RIGHT;
  float y = 56.f, py, ph;
  if (menu_pilula_rect(NULL, &py, NULL, &ph)) y = fmaxf(y, py + ph + 20.f);
  int foco = hubComFoco() ? pcPainel : -1;
  const char *nome = dados.nome[0] ? dados.nome : dados.usuario;
  desenharAvatarDisco((GfxRect){x, y, 120, 120}, perfis_ativo(), dados.avatar, nome, 0, a);
  pcTexto(TXT_TITULO2, nome, 53.f / NV_FT_TITULO2, x + 148, y + 14, w - 490, 245, a);
  pcTexto(TXT_CAPTION2, dados.periodo, 1, x + 148, y + 82, w - 490, 168, a);
  GfxRect mais = {x + w - 300, y + 28, 300, 64};
  pcCartao(mais, a);
  if (foco == PC_MAIS) gfx_anel(mais, 24.f / mais.h, 4, 1, 1, 1, a);
  pcTexto(TXT_ROW_TITULO, i18n("Mais opções"), 23.f / NV_FT_ROW_TITULO,
          mais.x + 24, mais.y + 18, mais.w - 48, 245, a);
  alvoHub(mais.x, mais.y, mais.w, mais.h, pcFocar, NULL, PC_MAIS, 0);

  const char *rot[] = {dados.minutos ? "assistidos" : "reproduções", "filmes", "episódios",
      dados.streakCompleto ? "dias em sequência" : "dias em sequência no mês", "recomendações"};
  int valores[] = {dados.plays, dados.filmes, dados.episodios, dados.streakAtual, recomenda_n()};
  int n = recomenda_ativo() ? 5 : 4;
  float largura = (w - 20 * (n - 1)) / n;
  for (int i = 0; i < n; i++) {
    GfxRect r = {x + i * (largura + 20), y + 156, largura, 120};
    char valor[64];
    if (!i && dados.minutos) formatarDuracaoMeta(dados.minutos, valor, sizeof valor);
    else snprintf(valor, sizeof valor, "%d", valores[i]);
    pcCartao(r, a);
    pcTexto(TXT_TITULO3, valor, 45.f / NV_FT_TITULO3, r.x + 26, r.y + 17, largura - 52, i == 3 ? -1 : 245, a);
    pcTexto(TXT_CAPTION2, i18n(rot[i]), 17.f / NV_FT_CAPTION2, r.x + 26, r.y + 79, largura - 52, 170, a);
  }

  const char *titulos[] = {"Ritmo de atividade", "Mais vistos", "Amigos"};
  largura = (w - 448) * .5f;
  for (int i = 0; i < 3; i++) {
    GfxRect r = {i ? x + 424 + (i - 1) * (largura + 24) : x, y + 300, i ? largura : 400, 392};
    float tx = r.x + 26, ty = r.y + 74, tw = r.w - 52;
    pcCartao(r, a);
    pcTexto(TXT_ROW_TITULO, i18n(titulos[i]), 23.f / NV_FT_ROW_TITULO, tx, r.y + 22, tw, 245, a);
    if (i != PC_TITULOS) {
      if (foco == i) gfx_anel(r, 24.f / r.h, 4, 1, 1, 1, a);
      alvoHub(r.x, r.y, r.w, r.h, pcFocar, NULL, i, 0);
    }
    if (i == PC_RITMO) {
      float cr, cg, cb;
      acento(&cr, &cg, &cb);
      int max = 0, dias = dados.nDias > PERFIL_MAX_DIAS ? PERFIL_MAX_DIAS : dados.nDias;
      for (int j = 0; j < dias; j++) if (dados.atividade[j] > max) max = dados.atividade[j];
      for (int j = 0; j < dias; j++) {
        GfxRect dia = {tx + j % 7 * 42, ty + j / 7 * 42, 34, 34};
        int v = dados.atividade[j];
        if (v) gfx_cor(dia, .26f, cr, cg, cb, (3*v <= max ? .25f : 3*v <= 2*max ? .5f : .9f) * a);
        else gfx_cor(dia, .26f, 1, 1, 1, .06f * a);
      }
      char s[128];
      snprintf(s, sizeof s, i18n("%d de %d dias ativos no mês"), dados.diasAtivosMes, dias);
      pcTexto(TXT_CAPTION2, s, 17.f / NV_FT_CAPTION2, tx, ty + 260, tw, 175, a);
    } else if (i == PC_TITULOS) {
      if (!pcTitulos()) pcTexto(TXT_CAPTION2, i18n("Nenhum destaque neste período."), 1, tx, ty, tw, 175, a);
      for (int j = 0; j < pcTitulos(); j++) {
        const DestCache *d = destResolver(j, &dados.destaques[j], ms >> 8);
        GfxRect linha = {tx, ty + 74*j, tw, 68}, mini = {tx + 12, linha.y + 10, 84, 48};
        alvoHub(tx, linha.y, tw, linha.h, pcFocar, NULL, i, j);
        if (foco == i && pcLinha == j) plrui_linha_foco(linha, 14, a);
        GLuint tex = d->art[0] ? tex_obter_larg(d->art, mini.w) : 0;
        if (tex) {
          gfx_tex_aspect_atual = tex_aspecto(d->art);
          gfx_rect(mini, tex, GFX_CARD, 0, 0, 0, 8.f / mini.h, 1, 1, 1, a);
          gfx_tex_aspect_atual = 0;
        } else gfx_cor(mini, .17f, 1, 1, 1, .08f * a);
        pcTexto(TXT_ROW_TITULO, d->tit, 20.5f / NV_FT_ROW_TITULO, tx + 112, linha.y + 9, tw - 124, 245, a);
        pcTexto(TXT_CAPTION2, d->meta, 16.5f / NV_FT_CAPTION2, tx + 112, linha.y + 37, tw - 124, 175, a);
      }
    } else {
      int amigos = socialvis_n_amigos();
      for (int j = 0; j < amigos && j*88 + 76 <= tw; j++)
        svd_rosto((GfxRect){tx + j*88, ty, 72, 72}, socialvis_amigo(j), 0, a, ms);
      if (!amigos) txt_bloco(TXT_CAPTION2,
          "Descubra o que seus amigos estão vendo.\nUma nova recomendação pode começar aqui.",
          175, 175, 175, tx, ty, tw, 28, a, 3);
    }
  }
  if (dados.aviso[0]) pcTexto(TXT_CAPTION2, dados.aviso, .85f, x, y + 718, w, 165, a);
}
