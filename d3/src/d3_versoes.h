/* O que muda entre as versoes do jogo. d3_versao.h e gerado junto com o codigo do jogo (gerar_codigo.py):
 * europeia BLES00452 1.00 e 3.00 (D3_EUA 0), americana BLUS30181 1.00 e 2.30 (D3_EUA 1). */
#pragma once
#include "d3_versao.h"
#ifndef D3_EUA
#define D3_EUA 0
#endif
#define D3_ATUALIZADO (D3_VERSAO != 100)            /* roda com a pasta da atualizacao e com os arquivos .edat dela */
#if D3_EUA
#define D3_TITULO "BLUS30181"
#define D3_LINGUA ""                                /* START.dat */
#else
#define D3_TITULO "BLES00452"
#define D3_LINGUA "_en"                             /* START_en.dat */
#endif
#if D3_ATUALIZADO
#define D3_EXT ".edat"
#else
#define D3_EXT ".dat"
#endif
/* ENTRADA e TOC do EBOOT.elf; ROOT = bloco do save, FIELD = unidades do mapa; FN_NEED = EXP total para um nivel, FN_LEVEL = sobe de nivel */
#if !D3_EUA && D3_VERSAO == 100
#define D3_ENTRADA 0x250410u
#define D3_TOC 0x25EF68u
#define D3_ROOT 0xDE27B0
#define D3_FIELD 0xC58A38
#define D3_CAM 0xAFCFF0
#define D3_FN_NEED 0x9A214
#define D3_FN_LEVEL 0x796F0
#define D3_PTBR "ptbr"
#define D3_COPIA ""
#elif !D3_EUA && D3_VERSAO == 300
#define D3_ENTRADA 0x2A0528u
#define D3_TOC 0x2B04B8u
#define D3_ROOT 0xEABB28
#define D3_FIELD 0xD21DB0
#define D3_CAM 0xBBA030
#define D3_FN_NEED 0xAC3B0
#define D3_FN_LEVEL 0x86CF4
#define D3_PTBR "ptbr300"
#define D3_COPIA "300"
#elif D3_EUA && D3_VERSAO == 100
#define D3_ENTRADA 0x2603F8u
#define D3_TOC 0x26EEC0u
#define D3_ROOT 0xDF4AA0
#define D3_FIELD 0xC6AD28
#define D3_CAM 0xB0F2E0
#define D3_FN_NEED 0x9AC8C
#define D3_FN_LEVEL 0x7A390
#define D3_PTBR "ptbrusa"
#define D3_COPIA "usa"
#elif D3_EUA && D3_VERSAO == 230
#define D3_ENTRADA 0x2B0510u
#define D3_TOC 0x2C0420u
#define D3_ROOT 0xEBDF38
#define D3_FIELD 0xD341C0
#define D3_CAM 0xBCC430
#define D3_FN_NEED 0xACEDC
#define D3_FN_LEVEL 0x87C00
#define D3_PTBR "ptbrusa230"
#define D3_COPIA "usa230"
#else
#error "versao do jogo desconhecida"
#endif
