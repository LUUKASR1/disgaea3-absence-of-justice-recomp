# Traducao PT-BR
- `pt/`: textos em portugues, uma linha por fala (`numero:texto`).
- `ferramentas/`: rode dentro da pasta. Precisa de `en/` e `fr/` com as tabelas extraidas do SEU disco (`talk.dat`, `InProgramTxtDB.dat`, `font.ffm`...). Elas nao acompanham o codigo.
- `python3 montar.py` gera `ptbr.d3t`, que contem so a traducao. O jogo monta `dados/traducao/START_pt.dat` a partir do seu disco.
- Nomes de magias, armas, itens, classes e clubes ficam em ingles.
- `python3 imagens.py <pasta Data> ptbr_imagens.d3i` redesenha os textos que sao imagens (`pt/imagens.txt`). Usa o disco ingles e o frances, que vem no mesmo Blu-ray.
- `pt/*_usa.txt`: so o que muda na versao americana: menus que ficam no `EBOOT.elf` (`prog_usa.txt`), versoes curtas dos que o programa copia com tamanho fixo (`curtos_usa.txt`), falas e tabelas. O resto e aproveitado da europeia, pelo texto original.
- `pt/prog_atualizacao.txt`: textos que so existem na europeia 3.00 e na americana 2.30. `ferramentas/atualizacao.py` acrescenta ao `.d3t` de cada uma.
