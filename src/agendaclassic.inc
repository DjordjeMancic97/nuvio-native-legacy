// Apresentacao da Agenda para LG, a partir da versao 2.0.8.
#define AG_LISTA_Y 218.0f
// O ROTULO EM CAIXA ALTA do mockup (.cap2: 15/600, letter-spacing .06em): o
// TXT_MINI (15 bold) espacado. `x` < 0 so mede.
static float kicker(const char *s, int r, int g, int b, float x, float y, float a) {
  return txt_tracking(TXT_MINI, s, r, g, b, x, y, a, 0.9f);
}

// O CHIP do mockup (.chip / .chip.on): pilula de 22/600; `on` = branco cheio
// com texto escuro. O sino Lucide (aj_bell) entra quando `sino`.
static float chipC1(const char *s, float x, float y, int on, int sino, float a) {
  float padX = P(22), padY = P(12), ic = sino ? P(23) + P(10) : 0.0f;
  int c = on ? 17 : 244;
  float tw = txC1(TXT_AJ_SEG, 20, s, c, c, c, -1.0f, 0, 22.0f, P(400), 1.0f);
  float th = hC1(TXT_AJ_SEG, 20, 22.0f, c);
  GfxRect r = { x, y, padX * 2.0f + ic + tw, padY * 2.0f + th };
  if (on) gfx_cor(r, 0.5f, 1, 1, 1, a);
  else if (ajustes_vidro()) gfx_cor(r, 0.5f, 1, 1, 1, 0.07f * a);
  else gfx_cor(r, 0.5f, .141f, .149f, .173f, a);
  if (sino)
    gfx_icone((GfxRect){ x + padX, y + (r.h - P(23)) * 0.5f, P(23), P(23) }, "aj_bell",
              c / 255.0f, c / 255.0f, c / 255.0f, a);
  txC1(TXT_AJ_SEG, 20, s, c, c, c, x + padX + ic, y + padY, 22.0f, P(400), a);
  return r.w;
}

// A ESQUERDA: a arte grande do item em foco (com o esvanecer da anterior), o
// selo, e embaixo o quando, o titulo, o episodio, a sinopse e os chips.
static void desenhaEsquerda(const AgC1 *L, float a) {
  const AgItem *it = arteCur.imdb[0] ? &arteCur : NULL;
  GfxRect art = { L->x0, L->artY, L->artW, L->artH };
  float t = arteT * arteT * (3.0f - 2.0f * arteT);
  float y = L->infoY, w = L->artW;
  const char *aviso = avisoFonte();
  char buf[400], marco[64];
  int maxSin;

  if (t < 1.0f && arteAnt.imdb[0]) arteItem(art, &arteAnt, 24.0f, a);
  arteItem(art, it, 24.0f, a * (arteAnt.imdb[0] ? t : 1.0f));
  if (!it) return;
  a *= 0.25f + 0.75f * t;

  // O selo: o marco do episodio; sem data, a situacao da serie.
  marco[0] = 0;
  if (!agenda_marco(it, marco, sizeof marco) && !temData(it) && situacaoTxt(it))
    snprintf(marco, sizeof marco, "%s", situacaoTxt(it));
  if (marco[0]) seloC1(marco, art.x + P(26), art.y + P(26), 1, a, 1);

  // O QUANDO, no acento clareado e em caixa alta: "QUA 16 · HOJE",
  // "QUA 4/11 · EM 7 SEMANAS". Sem data: "SEM DATA PREVISTA".
  { char cru[160], dl[48], falta[64];
    int kr, kg, kb;
    acentoClaro(0.45f, &kr, &kg, &kb);
    cru[0] = 0;
    if (temData(it)) {
      char sem[24];
      const char *hj = agenda_hoje();
      int d = agenda_dia(it->dataProx), m = agenda_mes(it->dataProx);
      snprintf(sem, sizeof sem, "%s", i18n(agenda_semana_nome(agenda_semana(it->dataProx))));
      if (hj && (agenda_mes(hj) != m || agenda_ano(hj) != agenda_ano(it->dataProx)))
        snprintf(dl, sizeof dl, "%s %d/%d", sem, d, m);
      else snprintf(dl, sizeof dl, "%s %d", sem, d);
      agenda_falta(it->dataProx, falta, sizeof falta);
      snprintf(cru, sizeof cru, falta[0] ? "%s \xc2\xb7 %s" : "%s", dl, falta);
    } else {
      // A situacao ja esta no selo da arte: aqui vai o que ela significa.
      snprintf(cru, sizeof cru, "%s", i18n("Sem data prevista"));
    }
    maiusc(buf, sizeof buf, cru);
    txt_tracking(TXT_AJ_CAPS13, buf, kr, kg, kb, L->x0, y, 0.8f * a, 1.8f);
    y += altLinha(TXT_AJ_CAPS13, kr) + P(10); }

  // O titulo, 46/700.
  txC1(TXT_ILHA_TITULO, 40, it->titulo[0] ? it->titulo : i18n("Série"), AG_INK,
       L->x0, y, 46.0f, w, a);
  y += hC1(TXT_ILHA_TITULO, 40, 46.0f, 244) + P(8);

  // "T3 E9 · The Last Empress · Apple TV+ · 58 min" (o marco ja esta no selo).
  { char ep[220], apoio[240];
    linhaEpisodio(it, ep, sizeof ep);
    agenda_apoio(it, apoio, sizeof apoio);
    if (ep[0] && apoio[0]) snprintf(buf, sizeof buf, "%s \xc2\xb7 %s", ep, apoio);
    else snprintf(buf, sizeof buf, "%s", ep[0] ? ep : apoio);
    if (buf[0]) {
      txC1(TXT_V2_24, 24, buf, AG_INK2, L->x0, y, 24.0f, w, a);
      y += hC1(TXT_V2_24, 24, 24.0f, 179) + P(12);
    } }

  // A sinopse (21, ate 3 linhas) e, quando ha, a ultima manchete como citacao
  // com a dica de abrir — o que o cartao focado dizia antes. OK abre o modal
  // da linha, e "Ultimas noticias" mora nele.
  { const Noticia *nt = noticias_item(it->imdb, 0);
    int temNot = nt && nt->titulo[0];
    maxSin = temNot ? 2 : 3;
    if (aviso) maxSin--;
    if (it->sinopse[0]) {
      float lead = sinopse_entrelinha(TXT_AJ_ESTADO, 30);
      float px = sinopse_entrelinha(TXT_AJ_ESTADO, 21);
      int max = sinopse_linhas(TXT_AJ_ESTADO, 30, maxSin);
      int k = blocoC1(TXT_AJ_ESTADO, 18, it->sinopse, L->x0, y, px, w, lead, max, AG_INK2, a);
      y += P(lead) * (float)k + P(6);
    }
    if (temNot) {
      const char *dica = i18n("OK para ler mais");
      float dw = txC1(TXT_ILHA_APOIO, 16, dica, AG_INK3, -1.0f, 0, 18.0f, w, 1.0f);
      float qw;
      snprintf(buf, sizeof buf, "\xe2\x80\x9c%s\xe2\x80\x9d", nt->titulo);
      qw = txC1(TXT_AJ_ESTADO, 18, buf, 205, 208, 214, L->x0, y, 21.0f, w - dw - P(14), a);
      txC1(TXT_ILHA_APOIO, 16, dica, AG_INK3, L->x0 + qw + P(14), y + P(3), 18.0f, dw + 1.0f, a);
      y += P(30) + P(6);
    } }

  // Os chips: o estado do lembrete e "Ver serie". Sao ESTADO, nao foco — o
  // D-pad mora na lista; OK abre o modal, onde ligar/desligar e abrir o titulo
  // continuam sendo acoes (mesmo caminho de antes).
  y += P(10);
  { float x = L->x0;
    if (temChip(it))
      x += chipC1(it->lembrete ? i18n("Lembrete ativo") : i18n("Lembrar-me"), x, y,
                  it->lembrete, 1, a) + P(12);
    chipC1(i18n("Ver série"), x, y, 0, 0, a); }

  if (aviso) {
    // Ambar apagado e nao o acento: e informacao, nao erro. No pe da coluna.
    float lh = P(23);
    int nl = agendaui_sinopse_linhas(TXT_ILHA_HORA, aviso, w / escDe(16.0f, 15), 2, 214, 178, 110);
    if (nl < 1) nl = 1;
    blocoC1(TXT_ILHA_HORA, 15, aviso, L->x0, NV_TELA_H - P(44) - lh * (float)nl,
            16.0f, w, 23.0f, 2, 214, 178, 110, a);
  }
}

// O SEGMENTADO Lista/Mes do mockup (.seg): trilho de vidro, o item ATIVO em
// branco cheio com texto escuro. Com o foco no cabecalho, o item FOCADO e o
// branco; o ativo nao focado fica no degrau claro com o texto no acento — o
// estado continua legivel sem anel de foco.
static float segC1(float xDir, float yc, int desenhar) {
  const char *rot[2] = { i18n("Lista"), i18n("Mês") };
  int id[2] = { AG_CAB_LISTA, AG_CAB_MES };
  int telefone = agColunaUnica();
  float corpo = telefone ? agTelefonePx(32) : 21;
  TxtEstilo estilo = telefone ? TXT_G30M : TXT_AJ_SEG;
  float fonte = telefone ? 30 : 20;
  float padX = P(telefone ? agTelefonePx(24) : 16), padY = P(telefone ? agTelefonePx(16) : 6);
  float pad = P(4), gap = P(telefone ? agTelefonePx(8) : 4), w[2], h, total, x;
  int k, ar, ag, ab;
  acentoInt(&ar, &ag, &ab);
  h = hC1(estilo, fonte, corpo, 17) + 2.0f * padY;
  if (telefone && h < P(agTelefonePx(120))) h = P(agTelefonePx(120));
  for (k = 0; k < 2; k++) {
    w[k] = txC1(estilo, fonte, rot[k], 17, 17, 17, -1.0f, 0, corpo, P(300), 1.0f) + 2.0f * padX;
    // Um pixel da fonte evita que o arredondamento da escala corte o rotulo.
    if (telefone) w[k] += escDe(corpo, fonte);
  }
  total = pad * 2.0f + w[0] + gap + w[1];
  if (!desenhar) return total;
  { GfxRect tr = { xDir - total, yc - h * 0.5f - pad, total, h + pad * 2.0f };
    if (ajustes_vidro()) gfx_vidro_folha(tr, 0.5f, 1.0f);
    else gfx_cor(tr, 0.5f, .141f, .149f, .173f, 1.0f);
    x = tr.x + pad; }
  for (k = 0; k < 2; k++) {
    int ativo = (id[k] == AG_CAB_MES) == (vistaMes != 0);
    int foc = focoCabecalho == id[k];
    int branco = focoCabecalho ? foc : ativo;
    GfxRect ir = { x, yc - h * 0.5f, w[k], h };
    if (!ctxAberto) ponteiro_alvo(ir.x, ir.y, ir.w, ir.h, ponteiroCab, NULL, id[k], 0);
    if (branco) gfx_cor(ir, 0.5f, 1, 1, 1, 1.0f);
    else if (ativo) gfx_cor(ir, 0.5f, 1, 1, 1, 0.12f);
    if (branco)
      txC1(estilo, fonte, rot[k], 17, 17, 17, x + padX,
           telefone ? ir.y + (ir.h - hC1(estilo, fonte, corpo, 17)) * .5f : ir.y + padY, corpo, telefone ? w[k] - padX * 2 : P(300), 1.0f);
    else if (ativo)
      txC1(estilo, fonte, rot[k], ar, ag, ab, x + padX,
           telefone ? ir.y + (ir.h - hC1(estilo, fonte, corpo, ar)) * .5f : ir.y + padY, corpo, telefone ? w[k] - padX * 2 : P(300), 1.0f);
    else
      txC1(telefone ? TXT_G30M : TXT_AJ_SUB, fonte, rot[k], AG_INK2, x + padX,
           telefone ? ir.y + (ir.h - hC1(estilo, fonte, corpo, 179)) * .5f : ir.y + padY, corpo, telefone ? w[k] - padX * 2 : P(300), 1.0f);
    x += w[k] + gap;
  }
  return total;
}

// A ILHA DA DIREITA: o material das ilhas (salvospainel.c, painelFlutuante):
// sombra curta, miolo de vidro (gfx_vidro_folha) ou solido e a luz larga e
// fraca no canto de cima. Sem aro.
static void ilhaC1(GfxRect p) {
  const int vid = ajustes_vidro();
  float raio = P(36) / p.h;
  gfx_sombra_sob((GfxRect){ p.x - 18.0f, p.y - 8.0f, p.w + 36.0f, p.h + 40.0f }, 1.0f, 0, 0.5f,
                 0, 0, 0, .38f, p, raio * p.h, vid ? 0.0f : .98f);
  if (vid) gfx_vidro_folha(p, raio, 1.0f);
  else gfx_cor(p, raio, .071f, .075f, .086f, .98f);
  if (!vid) gfx_luz_canto(p, raio, p.w * .25f, -p.h * .25f, p.w * .9f, 1, 1, 1, .04f);
}

// O cabecalho da ilha: a contagem a esquerda e o seletor a direita.
static void seletorAgendaTelefone(float x, float xDir, float y);
static void cabecalhoIlha(const AgC1 *L) {
  char sub[200];
  int i, n = agenda_n(), comData = 0;
  float yc = L->pnY + P(22) + P(22);
  float segW = 0;
  if (!agColunaUnica()) segW = segC1(L->pnX + L->pnW - P(22), yc, 1);
  for (i = 0; i < n; i++) if (temData(agenda_lista(i))) comData++;
  if (n == 0)
    snprintf(sub, sizeof sub, "%s", i18n("Salve uma série ou comece a assistir para ela aparecer aqui"));
  else if (comData == 1)
    snprintf(sub, sizeof sub, i18n("%d série com data confirmada · %d acompanhadas"), comData, n);
  else
    snprintf(sub, sizeof sub, i18n("%d séries com data confirmada · %d acompanhadas"), comData, n);
  if (agColunaUnica()) {
    blocoC1(TXT_G28R, 28, sub, L->pnX + P(22), L->pnY + P(agTelefonePx(24)),
            agTelefonePx(28), L->pnW - P(44), agTelefonePx(40), 2, AG_INK2, 1);
    seletorAgendaTelefone(L->pnX + P(22), L->pnX + L->pnW - P(22), L->pnY + P(agTelefonePx(120)));
    return;
  }
  txC1(TXT_AJ_ESTADO, 18, sub, AG_INK2, L->pnX + P(22),
       yc - hC1(TXT_AJ_ESTADO, 18, 20.0f, 179) * 0.5f, 20.0f,
       L->pnW - P(44) - segW - P(20), 1.0f);
}

// O FIO DO TEMPO: 3 px a 18 do inicio da lista, no acento no topo e
// esvanecendo para o neutro (branco a 12%) — o degrade do mockup em faixas.
// Segue o DOCUMENTO: o acento e o comeco da agenda (hoje), nao o topo da ilha.
static void fioC1(const AgC1 *L, float y0, float y1) {
  float ar, ag, ab, x = L->lsX + P(18) - P(1.5f), passo = P(8), y, gr;
  ajustes_acento(&ar, &ag, &ab);
  gr = (y1 - y0) * 0.4f;
  if (gr > P(420)) gr = P(420);
  if (gr < 1.0f) gr = 1.0f;
  for (y = y0; y < y1; y += passo) {
    float h = y + passo > y1 ? y1 - y : passo;
    float t = (y - y0) / gr;
    if (y + h < L->lsY || y > L->lsY + L->lsH) continue;
    if (t > 1.0f) t = 1.0f;
    gfx_cor((GfxRect){ x, y, P(3), h }, 0.0f,
            ar + (1.0f - ar) * t, ag + (1.0f - ag) * t, ab + (1.0f - ab) * t,
            1.0f - 0.88f * t);
  }
}

static void botaoAgenda(GfxRect r, const char *rotulo, int ativo, int foco,
                        int acento) {
  float ar, ag, ab;
  TxtLinha t;
  int c = ajustes_vidro() ? 230 : 220;
  ajustes_acento(&ar, &ag, &ab);
  if (ajustes_vidro()) {
    gfx_vidro_painel(r, 0.5f, ativo ? 0.58f : 0.36f, 1.0f);
    if (ativo) gfx_cor(r, 0.5f, ar, ag, ab, 0.17f);
    if (foco) gfx_vidro_foco(r, 0.5f, 1.0f, 1.0f);
  } else {
    gfx_cor(r, 0.5f, ativo ? ar : 0.09f, ativo ? ag : 0.095f,
            ativo ? ab : 0.11f, ativo ? 0.24f : 0.92f);
    if (foco) gfx_anel(r, 0.5f, 2.0f, ar, ag, ab, 0.92f);
  }
  if (acento || (ativo && !foco))
    t = txt_linha(TXT_HERO_SEC, rotulo,
                  (int)(ar * 255.0f + 0.5f), (int)(ag * 255.0f + 0.5f),
                  (int)(ab * 255.0f + 0.5f), 255);
  else
    t = txt_linha(TXT_HERO_SEC, rotulo, c, c, c, 255);
  if (agColunaUnica()) {
    int cr = acento || (ativo && !foco) ? (int)(ar * 255.0f + .5f) : c;
    int cg = acento || (ativo && !foco) ? (int)(ag * 255.0f + .5f) : c;
    int cb = acento || (ativo && !foco) ? (int)(ab * 255.0f + .5f) : c;
    float corpo = agTelefonePx(32);
    float w = txC1(TXT_G30M, 30, rotulo, cr, cg, cb, -1, 0, corpo, r.w - P(24), 1);
    txC1(TXT_G30M, 30, rotulo, cr, cg, cb, r.x + (r.w - w) * .5f,
         r.y + (r.h - hC1(TXT_G30M, 30, corpo, cr)) * .5f, corpo, r.w - P(24), 1);
    return;
  }
  txt_desenhar_alpha(t, r.x + (r.w - t.w) * 0.5f,
                     r.y + (r.h - t.h) * 0.5f, 1.0f);
}

static void seletorAgendaTelefone(float x, float xDir, float y) {
  float gap = P(agTelefonePx(12)), h = P(agTelefonePx(112));
  float w = fminf(P(agTelefonePx(180)), (xDir - x - gap) * .5f);
  GfxRect lista = {xDir - w * 2 - gap, y, w, h};
  GfxRect mes = {xDir - w, y, w, h};
  if (!ctxAberto) {
    ponteiro_alvo(lista.x, lista.y, lista.w, lista.h, ponteiroCab, NULL, AG_CAB_LISTA, 0);
    ponteiro_alvo(mes.x, mes.y, mes.w, mes.h, ponteiroCab, NULL, AG_CAB_MES, 0);
  }
  botaoAgenda(lista, i18n("Lista"), !vistaMes, focoCabecalho == AG_CAB_LISTA,
              !vistaMes && focoCabecalho != AG_CAB_LISTA);
  botaoAgenda(mes, i18n("Mês"), vistaMes, focoCabecalho == AG_CAB_MES,
              vistaMes && focoCabecalho != AG_CAB_MES);
}

static void desenhaBarraCalendario(float x, float xDir) {
  if (agColunaUnica()) {
    float h = P(agTelefonePx(112)), gap = P(agTelefonePx(12)), y;
    seletorAgendaTelefone(x, xDir, P(agTelefonePx(192)));
    if (vistaMes) {
      char rot[96], cru[96];
      float seta = P(agTelefonePx(112));
      y = P(agTelefonePx(320));
      GfxRect ant = {x, y, seta, h}, prox = {xDir - seta, y, seta, h};
      GfxRect centro = {x + seta + gap, y, xDir - x - 2 * (seta + gap), h};
      snprintf(cru, sizeof cru, "%s %d", i18n(agenda_mes_nome(calMes)), calAno);
      maiusc(rot, sizeof rot, cru);
      if (!ctxAberto) {
        ponteiro_alvo(ant.x, ant.y, ant.w, ant.h, ponteiroCab, NULL, AG_CAB_ANTERIOR, 0);
        ponteiro_alvo(centro.x, centro.y, centro.w, centro.h, ponteiroCab, NULL, AG_CAB_HOJE, 0);
        ponteiro_alvo(prox.x, prox.y, prox.w, prox.h, ponteiroCab, NULL, AG_CAB_PROXIMO, 0);
      }
      botaoAgenda(ant, "‹", focoCabecalho == AG_CAB_ANTERIOR, focoCabecalho == AG_CAB_ANTERIOR, 0);
      botaoAgenda(centro, rot, 1, focoCabecalho == AG_CAB_HOJE, 0);
      botaoAgenda(prox, "›", focoCabecalho == AG_CAB_PROXIMO, focoCabecalho == AG_CAB_PROXIMO, 0);
    }
    return;
  }
  const float u = agColunaUnica() ? P(1) : 1.0f;
  const float y = (AG_LISTA_Y - 46.0f) * u, h = 42.0f * u;
  int focandoMes = focoCabecalho == AG_CAB_HOJE;
  if (vistaMes) {
    char mes[96], mesBruto[96];
    GfxRect ant = { x, y, 46.0f * u, h };
    GfxRect centro = { x + 54.0f * u, y, 238.0f * u, h };
    GfxRect prox = { x + 300.0f * u, y, 46.0f * u, h };
    snprintf(mesBruto, sizeof mesBruto, "%s %d", i18n(agenda_mes_nome(calMes)), calAno);
    maiusc(mes, sizeof mes, mesBruto);
    if (!ctxAberto) {
      ponteiro_alvo(ant.x, ant.y, ant.w, ant.h, ponteiroCab, NULL, AG_CAB_ANTERIOR, 0);
      ponteiro_alvo(centro.x, centro.y, centro.w, centro.h, ponteiroCab, NULL, AG_CAB_HOJE, 0);
      ponteiro_alvo(prox.x, prox.y, prox.w, prox.h, ponteiroCab, NULL, AG_CAB_PROXIMO, 0);
    }
    botaoAgenda(ant, "‹", focoCabecalho == AG_CAB_ANTERIOR, focoCabecalho == AG_CAB_ANTERIOR, 0);
    botaoAgenda(centro, mes, 1, focandoMes, 0);
    botaoAgenda(prox, "›", focoCabecalho == AG_CAB_PROXIMO, focoCabecalho == AG_CAB_PROXIMO, 0);
  }
  { float w = 94.0f * u, gap = 8.0f * u;
    GfxRect lista = { xDir - w * 2.0f - gap, y, w, h };
    GfxRect mes = { xDir - w, y, w, h };
    if (!ctxAberto) {
      ponteiro_alvo(lista.x, lista.y, lista.w, lista.h, ponteiroCab, NULL, AG_CAB_LISTA, 0);
      ponteiro_alvo(mes.x, mes.y, mes.w, mes.h, ponteiroCab, NULL, AG_CAB_MES, 0);
    }
    botaoAgenda(lista, i18n("Lista"), !vistaMes, focoCabecalho == AG_CAB_LISTA,
                !vistaMes && focoCabecalho != AG_CAB_LISTA);
    botaoAgenda(mes, i18n("Mês"), vistaMes, focoCabecalho == AG_CAB_MES,
                vistaMes && focoCabecalho != AG_CAB_MES);
  }
}

static void desenhaDiaCalendario(GfxRect r, int dia, int mesmoMes,
                                 int hoje, int eventos, int selecionado) {
  float ar, ag, ab;
  int cor = mesmoMes ? 232 : 116;
  char num[8], qtd[16];
  TxtLinha t;
  ajustes_acento(&ar, &ag, &ab);
  if (ajustes_vidro()) {
    gfx_cor(r, 0.14f, 1, 1, 1, selecionado ? 0.12f : 0.035f);
    if (selecionado) gfx_vidro_foco(r, 0.14f, 1.0f, 1.0f);
  } else {
    gfx_cor(r, 0.14f, selecionado ? ar : 0.13f,
            selecionado ? ag : 0.14f, selecionado ? ab : 0.16f,
            selecionado ? 0.32f : 0.92f);
    if (selecionado) gfx_anel(r, 0.14f, 2.0f, ar, ag, ab, 0.9f);
  }
  snprintf(num, sizeof num, "%d", dia);
  if (agColunaUnica()) {
    float corpo = agTelefonePx(36);
    float nw = txC1(TXT_G30B, 30, num, cor, cor, cor, -1, 0, corpo, r.w - P(16), 1);
    txC1(TXT_G30B, 30, num,
         hoje ? (int)(ar * 255) : cor, hoje ? (int)(ag * 255) : cor,
         hoje ? (int)(ab * 255) : cor, r.x + (r.w - nw) * .5f, r.y + P(agTelefonePx(18)),
         corpo, r.w - P(16), 1);
    if (hoje) gfx_cor((GfxRect){r.x + r.w * .5f - P(4), r.y + r.h - P(agTelefonePx(22)), P(8), P(8)}, .5f, ar, ag, ab, 1);
    if (eventos > 0) {
      int vis = eventos > 3 ? 3 : eventos;
      for (int i = 0; i < vis; i++)
        gfx_cor((GfxRect){r.x + P(14 + i * 14), r.y + r.h - P(agTelefonePx(12)), P(8), P(8)}, .5f, ar, ag, ab, .9f);
      if (eventos > 3) {
        snprintf(qtd, sizeof qtd, "+%d", eventos - 3);
        float w = txC1(TXT_G20M, 20, qtd, 190, 190, 193, -1, 0, agTelefonePx(20), r.w - P(58), 1);
        txC1(TXT_G20M, 20, qtd, 190, 190, 193, r.x + r.w - w - P(8),
             r.y + r.h - P(agTelefonePx(32)), agTelefonePx(20), r.w - P(58), 1);
      }
    }
    return;
  }
  t = txt_linha(TXT_HERO_SEC, num,
                hoje ? (int)(ar * 255.0f) : cor,
                hoje ? (int)(ag * 255.0f) : cor,
                hoje ? (int)(ab * 255.0f) : cor, 255);
  txt_desenhar_alpha(t, r.x + 14.0f + (hoje ? 12.0f : 0.0f), r.y + 10.0f, 1.0f);
  if (hoje)
    gfx_cor((GfxRect){ r.x + 14.0f, r.y + 20.0f, 7.0f, 7.0f }, 0.5f, ar, ag, ab, 1.0f);
  if (eventos > 0) {
    int i, vis = eventos > 3 ? 3 : eventos;
    for (i = 0; i < vis; i++)
      gfx_cor((GfxRect){ r.x + 14.0f + i * 11.0f, r.y + r.h - 14.0f,
                         5.0f, 5.0f }, 0.5f, ar, ag, ab, 0.9f);
    if (eventos > 3) {
      snprintf(qtd, sizeof qtd, "+%d", eventos - 3);
      t = txt_linha(TXT_MINI, qtd, 190, 190, 193, 255);
      txt_desenhar_alpha(t, r.x + r.w - t.w - 10.0f, r.y + r.h - t.h - 7.0f, 1.0f);
    }
  }
}

static void desenhaEventoCalendario(GfxRect r, const AgItem *it, int foco) {
  char ep[220];
  TxtLinha t, subt;
  GfxRect cartaz;
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(r, 0.16f, 1, 1, 1, foco ? 0.095f : 0.035f);
  if (foco) gfx_vidro_foco(r, 0.16f, 1.0f, 1.0f);
  const float u = agColunaUnica() ? P(1) : 1.0f;
  cartaz = (GfxRect){ r.x + 9.0f * u, r.y + 7.0f * u, 38.0f * u, r.h - 14.0f * u };
  if (it->poster[0] && !agColunaUnica()) {
    GLuint tex = tex_obter_larg(it->poster, 42);
    if (tex) {
      gfx_tex_aspect_atual = cartaz.w / cartaz.h;
      gfx_rect(cartaz, tex, GFX_CARD, 0, 0, 0, 12.0f / cartaz.h, 0, 0, 0, 1.0f);
      gfx_tex_aspect_atual = 0.0f;
    }
  }
  if (agColunaUnica()) {
    cartaz = (GfxRect){r.x + P(agTelefonePx(14)), r.y + P(agTelefonePx(14)),
                       P(agTelefonePx(76)), r.h - P(agTelefonePx(28))};
    if (it->poster[0]) {
      GLuint tex = tex_obter_larg(it->poster, cartaz.w);
      if (tex) {
        gfx_tex_aspect_atual = cartaz.w / cartaz.h;
        gfx_rect(cartaz, tex, GFX_CARD, 0, 0, 0, P(12) / cartaz.h, 0, 0, 0, 1);
        gfx_tex_aspect_atual = 0;
      }
    }
    txC1(TXT_TITULO3, 48, it->titulo[0] ? it->titulo : i18n("Série"),
         foco ? 250 : 224, foco ? 250 : 224, foco ? 250 : 224,
         r.x + P(agTelefonePx(112)), r.y + P(agTelefonePx(14)),
         agTelefonePx(40), r.w - P(agTelefonePx(132)), 1);
    linhaEpisodio(it, ep, sizeof ep);
    if (!ep[0]) snprintf(ep, sizeof ep, "%s", i18n("Próximo episódio"));
    txC1(TXT_G28R, 28, ep, (int)(ar * 220), (int)(ag * 220), (int)(ab * 220),
         r.x + P(agTelefonePx(112)), r.y + P(agTelefonePx(78)), agTelefonePx(32),
         r.w - P(agTelefonePx(132)), 1);
    return;
  }
  t = txt_linha_corta(TXT_HERO_SEC, it->titulo[0] ? it->titulo : i18n("Série"),
                      foco ? 250 : 224, foco ? 250 : 224, foco ? 250 : 224, 255,
                      r.w - 68.0f);
  txt_desenhar_alpha(t, r.x + 58.0f, r.y + 9.0f, 1.0f);
  linhaEpisodio(it, ep, sizeof ep);
  if (!ep[0]) snprintf(ep, sizeof ep, "%s", i18n("Próximo episódio"));
  subt = txt_linha_corta(TXT_CAPTION2, ep, (int)(ar * 220), (int)(ag * 220),
                         (int)(ab * 220), 255, r.w - 68.0f);
  txt_desenhar_alpha(subt, r.x + 58.0f, r.y + 12.0f + t.h, 1.0f);
}

typedef struct {
  float x, semanaY, gradeY, gradeW, celW, celH, espacX, espacY;
  GfxRect painel;
} AgMes;

static AgMes agMesMedir(void) {
  AgMes M;
  const float x = agX(), xDir = agFim();
  const float painelW = 366.0f, vao = 22.0f;
  const float semanaY = AG_LISTA_Y + 4.0f;
  const float gradeY = semanaY + 34.0f;
  const float base = NV_TELA_H - NV_MARGEM_Y - 8.0f;
  float disponivel = xDir - x;
  float gradeW = disponivel - painelW - vao;
  float espacX = 8.0f, espacY = 8.0f;
  float celW = (gradeW - espacX * 6.0f) / 7.0f;
  float celH = (base - gradeY - espacY * 5.0f) / 6.0f;
  float painelX = x + gradeW + vao, painelH = base - semanaY;
  if (gradeW < 450.0f) { gradeW = disponivel * 0.68f; celW = (gradeW - espacX * 6.0f) / 7.0f; }
  if (celH < 44.0f) celH = 44.0f;
  M = (AgMes){x, semanaY, gradeY, gradeW, celW, celH, espacX, espacY,
              {painelX, semanaY, painelW, painelH}};
  if (agColunaUnica()) {
    M.semanaY = P(agTelefonePx(456)); M.gradeY = M.semanaY + P(agTelefonePx(46));
    M.gradeW = disponivel; M.espacX = M.espacY = P(8);
    M.celW = (M.gradeW - M.espacX * 6) / 7; M.celH = P(agTelefonePx(128));
    float y = M.gradeY + M.celH * 6 + M.espacY * 5 + P(24);
    int qtd = eventosDoDia(NULL, 0);
    float docH = P(agTelefonePx(144)) + fmaxf(P(agTelefonePx(156)), qtd * P(agTelefonePx(156))) + P(20);
    M.painel = (GfxRect){x, y, disponivel, docH};
  }
  return M;
}

static GfxRect agMesEventos(const AgMes *M) {
  if (agColunaUnica()) {
    float topo = P(agTelefonePx(144));
    return (GfxRect){M->painel.x, M->painel.y + topo, M->painel.w, M->painel.h - topo - P(20)};
  }
  float u = agColunaUnica() ? P(1) : 1.0f;
  return (GfxRect){M->painel.x, M->painel.y + 104 * u, M->painel.w, M->painel.h - 114 * u};
}

static void desenhaCalendarioMensal(void) {
  AgMes M = agMesMedir();
#ifdef NV_TOUCH_UI
  GfxRect corpo = {M.x, M.semanaY, M.gradeW, NV_TELA_H - P(44) - M.semanaY};
  if (agColunaUnica()) {
    float max = M.painel.y + M.painel.h - corpo.y - corpo.h;
    if (!toquerol_livre(&toqueCalendario)) {
      if (!calPainel) {
        float topoDia = M.gradeY + (calCelula / 7) * (M.celH + M.espacY);
        if (topoDia - toqueCalOffset < corpo.y) toqueCalOffset = topoDia - corpo.y;
        if (topoDia + M.celH - toqueCalOffset > corpo.y + corpo.h)
          toqueCalOffset = topoDia + M.celH - corpo.y - corpo.h;
      } else {
        float topoEp = agMesEventos(&M).y + calEvento * P(agTelefonePx(156));
        if (topoEp - toqueCalOffset < corpo.y) toqueCalOffset = topoEp - corpo.y;
        if (topoEp + P(agTelefonePx(142)) - toqueCalOffset > corpo.y + corpo.h)
          toqueCalOffset = topoEp + P(agTelefonePx(142)) - corpo.y - corpo.h;
      }
    }
    if (toqueCalOffset > max) toqueCalOffset = max;
    if (toqueCalOffset < 0) toqueCalOffset = 0;
    toquerol_vincular(&toqueCalendario, corpo, gfx_escala(), 0, max, 1, &toqueCalOffset);
    ponteiro_rolagem(toqueAgendaRolar);
    M.semanaY -= toqueCalOffset; M.gradeY -= toqueCalOffset; M.painel.y -= toqueCalOffset;
    gfx_recorte(corpo.x, corpo.y, corpo.w, corpo.h);
  }
#endif
  const float x = M.x, semanaY = M.semanaY, gradeY = M.gradeY;
  const float celW = M.celW, celH = M.celH, espacX = M.espacX, espacY = M.espacY;
  const float u = agColunaUnica() ? P(1) : 1.0f;
  char datas[42][12], selecionada[12], rot[112], tmp[96];
  int cont[42] = { 0 }, total[AG_MAX], nTotal, i, c, linha;
  static const int DIAS[] = { 0,1,2,3,4,5,6 };
  float ar, ag, ab;
  GfxRect painel = M.painel;
  const char *h = agenda_hoje();
  ajustes_acento(&ar, &ag, &ab);
  dataSelecionada(selecionada, sizeof selecionada);
  for (c = 0; c < 42; c++) {
    char primeiro[12];
    int semana, dia, ano = calAno, mes = calMes;
    dataIso(calAno, calMes, 1, primeiro, sizeof primeiro);
    semana = agenda_semana(primeiro);
    if (semana < 0) semana = 0;
    dia = c - semana + 1;
    if (dia < 1) {
      if (--mes < 1) { mes = 12; --ano; }
      dia += diasNoMes(ano, mes);
    } else if (dia > diasNoMes(ano, mes)) {
      dia -= diasNoMes(ano, mes);
      if (++mes > 12) { mes = 1; ++ano; }
    }
    dataIso(ano, mes, dia, datas[c], sizeof datas[c]);
  }
  for (i = 0; i < agenda_n(); i++) {
    const AgItem *it = agenda_lista(i);
    if (!temData(it)) continue;
    for (c = 0; c < 42; c++)
      if (!strcmp(it->dataProx, datas[c])) { ++cont[c]; break; }
  }

  // O mes e navegavel por setas no topo; as colunas seguem o calendario local
  // (domingo a sabado), e as datas adjacentes ficam visiveis como contexto.
  for (c = 0; c < 7; c++) {
    char sem[24];
    maiusc(sem, sizeof sem, i18n(agenda_semana_nome(DIAS[c])));
    if (agColunaUnica())
      txC1(TXT_G28B, 28, sem, 135, 138, 146, x + c * (celW + espacX) + P(8),
           semanaY, agTelefonePx(28), celW - P(16), 1);
    else kicker(sem, 135, 138, 146, x + c * (celW + espacX) + 12.0f, semanaY, 1.0f);
  }
  for (c = 0; c < 42; c++) {
    int linha = c / 7, coluna = c % 7;
    int dia = agenda_dia(datas[c]);
    int mesmoMes = agenda_mes(datas[c]) == calMes && agenda_ano(datas[c]) == calAno;
    int hoje = !strcmp(datas[c], h);
    GfxRect cel = { x + coluna * (celW + espacX),
                    gradeY + linha * (celH + espacY), celW, celH };
    // So os dias DO MES: um dia vizinho trocaria o mes debaixo do cursor.
    if (mesmoMes && !ctxAberto) {
#ifdef NV_TOUCH_UI
      if (agColunaUnica()) ponteiro_alvo_faixa(cel.x, cel.y, cel.w, cel.h, corpo.y, corpo.y + corpo.h, ponteiroDia, NULL, c, 0);
      else
#endif
        ponteiro_alvo(cel.x, cel.y, cel.w, cel.h, ponteiroDia, NULL, c, 0);
    }
    desenhaDiaCalendario(cel, dia, mesmoMes, hoje, cont[c], c == calCelula && !calPainel);
  }

  // A coluna de detalhe transforma os pontos do calendario em algo acionavel:
  // entrar nela e escolher a serie abre o mesmo painel de acoes da timeline.
  gfx_rect((GfxRect){ painel.x - 9.0f, painel.y - 7.0f, painel.w + 18.0f,
                      painel.h + 24.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
           0, 0, 0, 0.42f);
  if (ajustes_vidro()) gfx_vidro_folha(painel, 28.0f / painel.h, 1.0f);
  else gfx_cor(painel, 28.0f / painel.h, .065f, .07f, .082f, .96f);
  snprintf(rot, sizeof rot, "%d %s %d", calDia,
           idioma_mes_data(calMes, agenda_mes_nome(calMes)), calAno);
  if (agColunaUnica())
    txC1(TXT_TITULO3, 48, rot, 246, 247, 250, painel.x + P(22), painel.y + P(agTelefonePx(18)),
         agTelefonePx(40), painel.w - P(44), 1);
  else { TxtLinha titulo = txt_linha_corta(TXT_HERO_SEC, rot, 246, 247, 250, 255,
                                       painel.w - 44.0f);
    txt_desenhar_alpha(titulo, painel.x + 22.0f, painel.y + 18.0f, 1.0f); }
  nTotal = eventosDoDia(total, AG_MAX);
  snprintf(tmp, sizeof tmp, i18n(nTotal == 1 ? "%d episódio" : "%d episódios"), nTotal);
  if (agColunaUnica())
    txC1(TXT_G28R, 28, tmp, 150, 153, 162, painel.x + P(22), painel.y + P(agTelefonePx(84)),
         agTelefonePx(28), painel.w - P(44), 1);
  else { TxtLinha sub = txt_linha_corta(TXT_CAPTION2, tmp, 150, 153, 162, 255,
                                    painel.w - 44.0f);
    txt_desenhar_alpha(sub, painel.x + 22.0f, painel.y + 66.0f, 1.0f); }
  if (nTotal == 0) {
#ifdef NV_TOUCH_UI
    if (agColunaUnica()) gfx_sem_recorte();
#endif
    return;
  }
  { GfxRect eventos = agMesEventos(&M);
    float y = eventos.y;
    float passo = 78.0f * u;
    int maxLinhas = (int)(eventos.h / passo);
    int inicio = calEvento - maxLinhas / 2;
    if (maxLinhas < 1) maxLinhas = 1;
    if (calIniFixo >= 0 && calPainel && calEvento >= calIniFixo && calEvento < calIniFixo + maxLinhas)
      inicio = calIniFixo;
    else calIniFixo = -1;
    if (inicio < 0) inicio = 0;
    if (inicio > nTotal - maxLinhas) inicio = nTotal - maxLinhas;
    if (inicio < 0) inicio = 0;
#ifdef NV_TOUCH_UI
    if (agColunaUnica()) {
      inicio = 0; maxLinhas = nTotal; passo = P(agTelefonePx(156));
    }
#endif
    for (linha = inicio; linha < nTotal && linha < inicio + maxLinhas; linha++, y += passo) {
      GfxRect r = { painel.x + 12.0f * u, y, painel.w - 24.0f * u, 70.0f * u };
      if (agColunaUnica()) r.h = P(agTelefonePx(142));
      int emFoco = calPainel && linha == calEvento;
#ifdef NV_TOUCH_UI
      if (agColunaUnica()) {
        if (r.y + r.h <= corpo.y || r.y >= corpo.y + corpo.h) continue;
        if (!ctxAberto) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, corpo.y, corpo.y + corpo.h,
                                          ponteiroEvento, NULL, linha, inicio);
      } else
#endif
      {
        if (r.y + r.h > painel.y + painel.h - 4.0f) break;
        if (!ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEvento, NULL, linha, inicio);
      }
      desenhaEventoCalendario(r, agenda_lista(total[linha]), emFoco);
    }
#ifdef NV_TOUCH_UI
    if (agColunaUnica()) gfx_sem_recorte();
#endif
  }
}

static void desenharNaEscala(Uint32 agora) {
  AgC1 L = c1();
  int n = agenda_n();
  relogio = agora;

  // O TITULO pequeno no canto (C1, como nos Ajustes A3): 40/700. Na Dinamica
  // ele mora na pilula da barra.
  if (!menu_pilula_titulo())
    txC1(agColunaUnica() ? TXT_TITULO2 : TXT_ILHA_TITULO,
         agColunaUnica() ? 57 : 40, i18n("Agenda"), AG_INK, L.x0, P(agColunaUnica() ? 44 : 56),
         agColunaUnica() ? agTelefonePx(52) : 40.0f,
         agColunaUnica() ? L.pnW : L.artW, 1.0f);

  // MES: a grade de sempre (o mesmo layout e a mesma navegacao de antes), com
  // a contagem e o aviso de fonte sob o titulo. Ver o relatorio da C1: a grade
  // nao coube dentro da ilha sem refazer a navegacao do mes.
  if (vistaMes) {
    float x = agX(), xDir = agFim(), yc = P(agColunaUnica() ? agTelefonePx(124) : 110);
    char sub[200];
    const char *aviso = avisoFonte();
    int i, comData = 0;
    for (i = 0; i < n; i++) if (temData(agenda_lista(i))) comData++;
    if (n == 0)
      snprintf(sub, sizeof sub, "%s", i18n("Salve uma série ou comece a assistir para ela aparecer aqui"));
    else
      snprintf(sub, sizeof sub, i18n(comData == 1 ? "%d série com data confirmada · %d acompanhadas"
                                                  : "%d séries com data confirmada · %d acompanhadas"),
               comData, n);
    txC1(agColunaUnica() ? TXT_G28R : TXT_AJ_ESTADO, agColunaUnica() ? 28 : 18,
         sub, AG_INK2, x, yc, agColunaUnica() ? agTelefonePx(28) : 20.0f, xDir - x, 1.0f);
    if (aviso)
      txC1(TXT_ILHA_HORA, 15, aviso, 214, 178, 110, x,
           yc + P(agColunaUnica() ? agTelefonePx(40) : 30),
           agColunaUnica() ? agTelefonePx(20) : 16.0f, xDir - x, 1.0f);
    desenhaBarraCalendario(x, xDir);
    if (n > 0) desenhaCalendarioMensal();
    if (ctxA > 0.01f) desenhaContexto(ctxA);
    return;
  }

  ilhaC1((GfxRect){ L.pnX, L.pnY, L.pnW, L.pnH });
  cabecalhoIlha(&L);

  // ESTADO VAZIO: o sino grande e apagado no lugar da arte, e a frase de
  // sempre (no cabecalho da ilha). A tela diz do que trata antes de ler.
  if (n == 0) {
    if (agColunaUnica()) return;
    GfxRect art = { L.x0, L.artY, L.artW, L.artH };
    float lado = L.artH * 0.42f;
    gfx_cor(art, P(24) / art.h, 1, 1, 1, ajustes_vidro() ? 0.05f : 0.04f);
    agendaui_despertador((GfxRect){ art.x + (art.w - lado) * 0.5f, art.y + (art.h - lado) * 0.5f,
                                    lado, lado }, 0, 0.30f, 0.30f, 0.30f, 0.55f, agora, 0);
    blocoC1(TXT_AJ_ESTADO, 18,
            i18n("Salve uma série ou comece a assistir para ela aparecer aqui"),
            L.x0, L.infoY, 21.0f, L.artW, 30.0f, 3, AG_INK2, 1.0f);
    return;
  }

  if (!agColunaUnica()) desenhaEsquerda(&L, 1.0f);
  desenhaLista(&L);
  if (ctxA > 0.01f) desenhaContexto(ctxA);
}
