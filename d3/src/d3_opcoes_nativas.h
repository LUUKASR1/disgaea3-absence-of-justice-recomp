/* Entre a thread do jogo (a tela de opcoes, src/d3_opcoes_nativas.cpp) e a da janela, dona das configuracoes (d2_d3d12_options.inc).
 * As paginas vao num sentido e as escolhas no outro; nenhum lado espera pelo outro. Os textos ja vao no codigo de letras do jogo. */
#pragma once
struct D3Linha { char nome[160], valor[128], ajuda[256]; bool ligada, muda, repete; };        /* muda: esquerda e direita trocam o valor; repete: segurando tambem */
enum { D3_LINHAS = 96 };
struct D3Pagina {
    int id, n; bool espera;                                    /* espera: escolhendo uma tecla, a pagina nao le o controle */
    char titulo[96], extra[96], lado[3][128];                  /* extra: o que o quadrado faz aqui; lado: textos do quadro da direita (trofeus) */
    D3Linha linha[D3_LINHAS];
};
struct D3Escolha { int pagina, linha, sentido; };               /* linha -1: o quadrado */
extern "C" {
int  d3_nativas_tem(void);                                     /* esta versao do jogo tem as paginas */
int  d3_nativas_aba(void);                                     /* -1 tela fechada, 0 opcoes do proprio jogo, 1.. paginas do port */
int  d3_nativas_linha(void);                                   /* linha escolhida */
void d3_nativas_publicar(const D3Pagina*);
int  d3_nativas_escolha(D3Escolha*);
void d3_nativas_voltar(void);                                  /* Esc */
unsigned d3_nativas_botao(float x, float y);                   /* botao do controle desenhado ali (titulo), ou 0 */
int  d3_mouse_onde(float* x, float* y);                        /* 1 com o mouse em uso (src/d3_mouse.cpp) */
float d3_mouse_parte(void);                                    /* quanto da largura da janela a imagem de 1280 ocupa */
}
void d3_nativas_guia(const char* anterior, const char* proxima, const char* volta);   /* textos do quadro dos botoes, uma vez */
void d3_letras(const char* utf8, char* para, unsigned cabe, bool acentos);
