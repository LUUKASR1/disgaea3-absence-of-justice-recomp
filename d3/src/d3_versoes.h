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
/* ENTRADA e TOC do EBOOT.elf; ROOT = bloco do save, FIELD = unidades do mapa; FN_NEED = EXP total para um nivel, FN_LEVEL = sobe de nivel.
 * D3_F_* e D3_OPC_*: a tela de opcoes do jogo, usada por d3_opcoes_nativas.cpp; os D3_OPC negativos sao posicoes a partir do TOC. */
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
#define D3_F_TELA func_000E0D44
#define D3_F_JANELA func_00029E84
#define D3_F_LINHA func_001049FC
#define D3_F_TEXTO func_0002C108
#define D3_F_LARGURA func_00104208
#define D3_F_MAOZINHA func_000296AC
#define D3_F_AJUDA func_000B2720
#define D3_F_BOTAO func_001035A4
#define D3_F_USADO func_00103070
#define D3_F_SOM func_00092E78
#define D3_OPC_LR 0xE2254
#define D3_OPC_COR -0x5DD0
#define D3_OPC_COR_APAGADA -0x5D38
#define D3_OPC_VOLTA -0x5E00
#define D3_OPC_CONFIRMA -0x3C98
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
#define D3_F_TELA func_000F6458
#define D3_F_JANELA func_0002A29C
#define D3_F_LINHA func_00120058
#define D3_F_TEXTO func_0002C5FC
#define D3_F_LARGURA func_0011F864
#define D3_F_MAOZINHA func_00029958
#define D3_F_AJUDA func_000C59B0
#define D3_F_BOTAO func_0011D958
#define D3_F_USADO func_0011D424
#define D3_F_SOM func_000A4818
#define D3_OPC_LR 0xF7DFC
#define D3_OPC_COR -0x5968
#define D3_OPC_COR_APAGADA -0x589C
#define D3_OPC_VOLTA -0x5998
#define D3_OPC_CONFIRMA -0x4B90
#define D3_OPC_ESCOLHENDO -0x58C8
#define D3_OPC_ESTADO2 -0x58B0
#define D3_OPC_ESTADO3 -0x58AC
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
#define D3_F_TELA func_000E2798
#define D3_F_JANELA func_00029D14
#define D3_F_LINHA func_00107CB0
#define D3_F_TEXTO func_0002BF5C
#define D3_F_LARGURA func_001074BC
#define D3_F_MAOZINHA func_0002953C
#define D3_F_AJUDA func_000B31E0
#define D3_F_BOTAO func_00106888
#define D3_F_USADO func_00106354
#define D3_F_SOM func_0009391C
#define D3_OPC_LR 0xE411C
#define D3_OPC_COR -0x5A18
#define D3_OPC_COR_APAGADA -0x584C
#define D3_OPC_VOLTA -0x5A48
#define D3_OPC_CONFIRMA -0x2D94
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
#define D3_F_TELA func_000F886C
#define D3_F_JANELA func_0002A320
#define D3_F_LINHA func_00123AF8
#define D3_F_TEXTO func_0002C644
#define D3_F_LARGURA func_00123304
#define D3_F_MAOZINHA func_000299DC
#define D3_F_AJUDA func_000C67CC
#define D3_F_BOTAO func_00121428
#define D3_F_USADO func_00120EF4
#define D3_F_SOM func_000A5370
#define D3_OPC_LR 0xFA69C
#define D3_OPC_COR -0x5580
#define D3_OPC_COR_APAGADA -0x537C
#define D3_OPC_VOLTA -0x55B0
#define D3_OPC_CONFIRMA -0x559C
#define D3_OPC_ESCOLHENDO -0x542C
#define D3_OPC_ESTADO2 -0x53F0
#define D3_OPC_ESTADO3 -0x53EC
#else
#error "versao do jogo desconhecida"
#endif
