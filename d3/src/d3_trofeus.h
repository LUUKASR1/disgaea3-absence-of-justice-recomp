/* Trofeus: a lista, os textos e os icones saem do TROPHY.TRP do proprio jogo (vem com a atualizacao 3.00 / 2.30). Sem ele, a lista e a do port
 * (d3_trofeus_lista.h) e d3_trofeu_icone volta vazio: quem mostra usa o desenho do port. */
#pragma once
#include <cstdint>
#include <string>
#include <vector>
struct D3Trofeu { int id = 0; char grau = 'B'; std::string nome, texto_en, texto_pt; bool tem = false, aqui = true; /* aqui: esta versao do jogo consegue dar */ uint64_t quando = 0; };
/* Le de novo o que ja foi conquistado. */
const std::vector<D3Trofeu>& d3_trofeus();
std::vector<uint8_t> d3_trofeu_icone(int id);          /* PNG */
/* So na 1.00, que nao tem codigo de trofeus: uma vez por quadro, na thread do jogo. */
void d3_trofeus_quadro(bool pronto, bool sem_dano);
bool d3_trofeu_novo(int* id);                          /* conquistados agora, um de cada vez, para o aviso */
