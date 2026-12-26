/* Trofeus: a lista, os textos e os icones saem do TROPHY.TRP do proprio jogo (vem com a atualizacao 3.00 / 2.30). */
#pragma once
#include <cstdint>
#include <string>
#include <vector>
struct D3Trofeu { int id = 0; char grau = 'B'; std::string nome, texto_en, texto_pt; bool tem = false; uint64_t quando = 0; };
/* Le de novo o que ja foi conquistado. Lista vazia: esta versao do jogo nao tem trofeus. */
const std::vector<D3Trofeu>& d3_trofeus();
std::vector<uint8_t> d3_trofeu_icone(int id);          /* PNG */
bool d3_trofeu_novo(int* id);                          /* conquistados agora, um de cada vez, para o aviso */
