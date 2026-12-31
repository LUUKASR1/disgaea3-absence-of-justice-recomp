# Compilar

[English](#english)

> Para jogar, use o [pacote pronto](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest): o launcher faz estes passos sozinho. Este guia é para quem quer mexer no código.

Você precisa da sua cópia do jogo, europeia (BLES00452 1.00) ou americana (BLUS30181 1.00), com `EBOOT.elf` e `NisGraphics.spu.elf` em `PS3_GAME/USRDIR`. O projeto não fornece chaves; o launcher cria esses dois arquivos com o `--decrypt` do RPCS3 oficial, e você pode fazer o mesmo.

**Ferramentas:** Git, Python 3.10 ou mais novo, CMake 3.20 ou mais novo, Ninja e [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) 20260616 (UCRT, x86_64) no `PATH`. Os comandos abaixo são para um terminal bash, no Linux ou no Git Bash. O executável oficial é compilado no Linux.

## 1. Código e SDK

```bash
git clone https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp port
cd port
git clone https://github.com/sp00nznet/ps3recomp
git -C ps3recomp checkout d81c393ee72db80ef89aa4464b23c466edda44b0
git -C ps3recomp apply --whitespace=nowarn ../d3/sdk-disgaea3.diff
```

## 2. Código do jogo, a partir do seu disco

```bash
python3 d3/tools/gerar_codigo.py "/caminho/para/PS3_GAME/USRDIR"
```

A pasta `gen/` contém código convertido do jogo. Não a publique.

Para a atualização (3.00 na europeia, 2.30 na americana), passe a pasta que tem o `EBOOT.elf` dela e outra saída: `python3 d3/tools/gerar_codigo.py "/caminho/para/a/atualizacao/USRDIR" gen300`. Depois compile com `-DGEN_DIR=$PWD/gen300` e outra pasta de build. Os textos ficam em `ptbr300.d3t`, e as imagens saem de `d3/traducao/ferramentas/imagens300.py`. Na americana, os textos são `ptbrusa.d3t` e `ptbrusa230.d3t`, e as imagens saem de `imagens.py`, passando uma pasta com `ANM.dat` e `BG.dat`.

O que muda entre as versões está em `d3/src/d3_versoes.h` e `d3/tools/corrigir_lift.py`.

## 3. Compilar

```bash
cmake -S d3 -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Windows \
  -DCMAKE_C_COMPILER=x86_64-w64-mingw32-clang -DCMAKE_CXX_COMPILER=x86_64-w64-mingw32-clang++ \
  -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres \
  -DCMAKE_C_FLAGS="-D_WIN32_WINNT=0x0A00 -fms-extensions" -DCMAKE_CXX_FLAGS="-D_WIN32_WINNT=0x0A00 -fms-extensions" \
  -DCMAKE_EXE_LINKER_FLAGS="-static -ldxguid -ld3d12 -ldxgi -ld3dcompiler -luuid -lpthread -lxinput9_1_0"
cmake --build build
```

A primeira compilação demora: são cerca de 40 MB de código gerado. Se faltar memória, use `cmake --build build -j2`.

## 4. Abrir

Crie uma pasta `PORT` ao lado de `PS3_GAME`, copie `Disgaea3.exe` e `Disgaea3Recomp.exe` para ela e abra `Disgaea3.exe`.

**Opcionais, que não acompanham o projeto**
- Tradução PT-BR: `ptbr.d3t` vem no pacote pronto. `ptbr_imagens.d3i` sai de `python3 d3/traducao/ferramentas/imagens.py "/caminho/para/PS3_GAME/USRDIR/Data" ptbr_imagens.d3i` (precisa de numpy, Pillow e OpenCV). Os dois ficam em `PORT/traducao`. Sem eles, o jogo fica em inglês.
- Imagens HD: `python3 d3/tools/hd.py "/caminho/para/PS3_GAME/USRDIR/Data" PORT/texturas /tmp/hd /caminho/para/realesrgan-ncnn-vulkan` cria os três pacotes `.d3p`. Para montar um pacote com imagens suas, use `d3/tools/empacotar_texturas.py`.

Não distribua `Disgaea3Recomp.exe`: ele contém código convertido do jogo.

**Montar o pacote do GitHub** (sem nada do jogo): `python3 d3/tools/montar_lancamento.py Disgaea3.exe <pasta com os quatro .d3t> LEIA-ME.md python-3.13.17-embed-amd64.zip PORT`. As versões e os SHA-256 de tudo o que o launcher baixa estão em [`ferramentas.json`](../d3/tools/ferramentas.json), [`ferramentas_disco.json`](../d3/tools/ferramentas_disco.json) e [`ferramentas_hd.json`](../d3/tools/ferramentas_hd.json).

**RecompLauncher:** o [`recomplauncher.json`](../recomplauncher.json) vai na raiz do pacote. `Disgaea3.exe --prepare` prepara e `Disgaea3.exe --play` joga, sem janela. O que ele diz em `config.new` tem de ser igual a `d3/padroes.h`, e o empacotador confere. A ordem de `saves` não pode mudar.

**Testes da leitura do disco:** `python3 d3/tools/testes_disco.py` (precisa do `pycryptodome`; usa uma ISO inventada).

**Opções nativas em outra versão do jogo:** `python3 d3/tools/achar_opcoes.py relatorio.txt <pastas>` compara o `EBOOT.elf` da europeia 3.00 com os das outras versões e lista os endereços que `d3/src/d3_opcoes_nativas.cpp` usa. Os das quatro versões conhecidas já estão em `d3/src/d3_versoes.h`; se `corrigir_lift.py` não achar uma dessas funções no código gerado, o port compila com o painel do F1. O relatório não leva código do jogo.

---

## English

> To play, use the [ready package](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest): the launcher runs these steps for you. This guide is for working on the code.

You need your own copy of the game, European (BLES00452 1.00) or American (BLUS30181 1.00), with `EBOOT.elf` and `NisGraphics.spu.elf` in `PS3_GAME/USRDIR`. The project does not provide keys; the launcher makes these two files with the `--decrypt` option of the official RPCS3, and you can do the same.

**Tools:** Git, Python 3.10+, CMake 3.20+, Ninja and [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) 20260616 (UCRT, x86_64) on your `PATH`. The commands are for a bash terminal, on Linux or Git Bash. The official executable is built on Linux.

1. **Source and SDK:** run the commands of [step 1](#1-código-e-sdk).
2. **Game code, from your disc:** `python3 d3/tools/gerar_codigo.py "/path/to/PS3_GAME/USRDIR"`. The `gen/` folder contains converted game code. Do not publish it.
3. **Build:** run the commands of [step 3](#3-compilar). The first build is slow, with about 40 MB of generated code. Use `-j2` if you run out of memory.
4. **Run:** create a `PORT` folder next to `PS3_GAME`, copy `Disgaea3.exe` and `Disgaea3Recomp.exe` into it and open `Disgaea3.exe`.

The Portuguese translation files and HD textures are optional and not included. Do not distribute `Disgaea3Recomp.exe`: it contains converted game code.
