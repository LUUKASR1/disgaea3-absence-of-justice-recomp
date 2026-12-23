# Disgaea 3: Absence of Justice (PS3, BLES00452) - port nativo para Windows

**Versao estavel: 1.0.0.** Codigo-fonte do port. Repositorio **privado**. Manual, mudancas e estado dos testes: [LEIA-ME.md](LEIA-ME.md).

## O que tem aqui
- `d3/src`, `d3/graphics`, `d3/*.inc`: ligacao com o jogo, cheats, som, traducao, renderizador D3D12 e menu F1.
- `d3/launcher`: launcher (C++/GDI+) e icone.
- `d3/tools`: `corrigir_lift.py` (correcoes do codigo gerado) e `empacotar_texturas.py`.
- `d3/traducao`: textos PT-BR e ferramentas.
- `d3/sdk-disgaea3.diff`: alteracoes no SDK ps3recomp.

## O que NAO esta aqui (e nao deve ir)
Dump, `EBOOT`, firmware, chaves, saves, logs, codigo gerado a partir do jogo, executaveis e retratos ampliados: tudo isso contem ou deriva do jogo.

## Para jogar em outro PC
Copie as pastas `PS3_GAME` e `PORT` do seu PC e abra `PORT\Disgaea3.exe`.

## Para compilar
Base: [port do Disgaea D2](https://github.com/LUUKASR1/disgaea-d2-recomp-windows) 1.0.56 e ps3recomp (MIT) com `sdk-disgaea3.diff`, llvm-mingw e o codigo gerado do seu proprio `EBOOT.elf`.
