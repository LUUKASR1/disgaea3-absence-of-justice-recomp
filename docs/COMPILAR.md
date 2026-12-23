# Compilar

[English](#english)

Você precisa da sua cópia do jogo (BLES00452 1.00), com `EBOOT.elf` e `NisGraphics.spu.elf` em `PS3_GAME/USRDIR`. O projeto não decifra arquivos do disco nem fornece chaves.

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
- Tradução PT-BR: gere `ptbr.d3t` e `ptbr_imagens.d3i` com as ferramentas de [`d3/traducao`](../d3/traducao) e coloque em `PORT/traducao`. Sem eles, o jogo fica em inglês.
- Texturas HD: monte um pacote `.d3p` com `d3/tools/empacotar_texturas.py` e coloque em `PORT/texturas`.

Não distribua o executável: ele contém código convertido do jogo.

---

## English

You need your own copy of the game (BLES00452 1.00), with `EBOOT.elf` and `NisGraphics.spu.elf` in `PS3_GAME/USRDIR`. The project does not decrypt disc files and does not provide keys.

**Tools:** Git, Python 3.10+, CMake 3.20+, Ninja and [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) 20260616 (UCRT, x86_64) on your `PATH`. The commands are for a bash terminal, on Linux or Git Bash. The official executable is built on Linux.

1. **Source and SDK:** run the commands of [step 1](#1-código-e-sdk).
2. **Game code, from your disc:** `python3 d3/tools/gerar_codigo.py "/path/to/PS3_GAME/USRDIR"`. The `gen/` folder contains converted game code. Do not publish it.
3. **Build:** run the commands of [step 3](#3-compilar). The first build is slow, with about 40 MB of generated code. Use `-j2` if you run out of memory.
4. **Run:** create a `PORT` folder next to `PS3_GAME`, copy `Disgaea3.exe` and `Disgaea3Recomp.exe` into it and open `Disgaea3.exe`.

The Portuguese translation files and HD textures are optional and not included. Do not distribute the executable: it contains converted game code.
