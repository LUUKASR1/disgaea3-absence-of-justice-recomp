<p align="center"><img alt="<img width="1920" height="1080" alt="631dc05e-4817-4f5c-8856-0c2f29435cf5" src="https://github.com/user-attachments/assets/40bec763-cfb2-4e01-9a2d-1742135d58b1" />

<h1 align="center">Disgaea 3: Absence of Justice — PC port</h1>
<p align="center"><b>Windows · DirectX 12</b> · the PS3 disc, recompiled to run natively.<br>
<a href="#-português">Português</a> · <a href="#-english">English</a></p>

<p align="center">
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest"><img alt="Versão" src="https://img.shields.io/github/v/release/LUUKASR1/disgaea3-absence-of-justice-recomp?style=for-the-badge&color=e0314f&label=vers%C3%A3o&display_name=tag"></a>
<img alt="Windows" src="https://img.shields.io/badge/Windows-x64%20%C2%B7%20DirectX%2012-0078D4?style=for-the-badge&logo=windows">
<br>
<img alt="Europa" src="https://img.shields.io/badge/Europa-BLES00452%201.00%20%2F%203.00-2554C7?style=flat-square">
<img alt="EUA" src="https://img.shields.io/badge/EUA-BLUS30181%201.00%20%2F%202.30-2554C7?style=flat-square">
<img alt="Launcher" src="https://img.shields.io/badge/launcher-EN%20%C2%B7%20PT%20%C2%B7%20JA%20%C2%B7%20ES-6a3fd6?style=flat-square">
<img alt="Jogo" src="https://img.shields.io/badge/jogo-EN%20%C2%B7%20PT--BR-6a3fd6?style=flat-square">
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues"><img alt="Ajuda bem-vinda" src="https://img.shields.io/badge/ajuda-bem--vinda-ff5e73?style=flat-square"></a>
</p>

<p align="center">
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest"><b>⬇️ Baixar / Download</b></a> ·
<a href="docs/COMPILAR.md">🛠️ Compilar / Build</a> ·
<a href="#%EF%B8%8F-galeria--gallery">🖼️ Galeria</a> ·
<a href="LEIA-ME.md">📖 Manual</a> ·
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues">🐞 Reportar erro</a>
</p>

<p align="center">
<a href="https://buymeacoffee.com/LUUKASR"><img alt="Buy Me a Coffee" src="https://img.shields.io/badge/Buy%20Me%20a%20Coffee-apoiar%20%2F%20support-FFDD00?style=for-the-badge&logo=buymeacoffee&logoColor=black"></a>
</p>

---

## 🇧🇷 Português

> **Nada do jogo vem aqui:** nenhum arquivo do disco, firmware, chave, save ou código compilado do jogo. O launcher monta o jogo no seu PC, a partir da sua própria cópia. Projeto independente, sem vínculo com os detentores dos direitos.

### ⬇️ Instalação

1. Baixe o pacote em [Releases](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest) e extraia.
2. Ponha a ISO da sua cópia dentro da pasta `PORT`, ou arraste para o launcher. Se já tem a pasta `PS3_GAME`, deixe-a ao lado de `PORT`.
3. Abra `Disgaea3.exe`, clique em **PREPARAR** e espere. O launcher extrai a ISO, baixa o compilador, converte o código do seu disco e compila.
4. O botão vira **JOGAR**.

**Você precisa de:** sua cópia europeia (BLES00452 1.00) ou americana (BLUS30181 1.00), em ISO já decifrada ou pasta, mais os arquivos decifrados `EBOOT.elf` e `NisGraphics.spu.elf` ao lado da ISO ou em `PS3_GAME\USRDIR` (eles não existem dentro da ISO; o projeto não decifra nada nem fornece chaves), Windows de 64 bits, placa com DirectX 12, internet para baixar cerca de 300 MB e 5 GB livres (8 GB com a ISO). A preparação acontece uma vez e continua de onde parou se for interrompida. Nas próximas versões, só o que mudou é compilado.

### 🆕 Novo na 1.8.0

🎨 **Visual gótico estilo Disgaea D2.** Launcher redesenhado (obsidiana, prata, ouro e carmesim), com `ICON0.PNG`, selo de edição (`EU • v3.00`), faixa de troféus na Home e **aba Troféus** completa (`0 / 51`, filtros e grade em 2 colunas). Os diálogos in-game de **Salvar / Carregar**, avisos e barras de progresso também herdaram o mesmo tema.

<p align="center"><img alt="Launcher antes e depois" src="docs/images/1.8.0/compare-launcher.gif" width="760"><br><sub>Comparação animada · <a href="https://luukasr1.github.io/disgaea3-absence-of-justice-recomp/compare.html">Abrir slider interativo (mouse e toque) →</a></sub></p>

| Antes | Depois (1.8.0) |
|:---:|:---:|
| <img src="docs/images/1.8.0/launcher-before.jpg" width="420"><br><sub>Visual antigo rosa/roxo</sub> | <img src="docs/images/1.8.0/launcher-after.jpg" width="420"><br><sub>Tema D2 + faixa de troféus + `ICON0.PNG`</sub> |

<p align="center"><img alt="Carregar Jogo antes e depois" src="docs/images/1.8.0/compare-load.gif" width="760"></p>

| Antes (diálogo rosa) | Depois (1.8.0) |
|:---:|:---:|
| <img src="docs/images/1.8.0/load-before.jpg" width="420"> | <img src="docs/images/1.8.0/load-after.jpg" width="420"> |

<p align="center"><img alt="Logo da tela inicial antes e depois" src="docs/images/1.8.0/compare-title.gif" width="760"></p>

- 🎥 **Câmera na batalha:** em **Opções > Controles > Câmera na batalha**, escolha `Do jogo`, `Manter zoom` ou `Zoom e giro`.
- 💾 **Importar / Exportar Saves (`.zip`):** na aba `Saves` (ou arrastando o `.zip`), com subpastas, filtro `__MACOSX/`, backup automático e opção **Mesclar / Substituir**.
- ⚙️ **Menu nativo unificado:** na europeia 3.00 o overlay F1 antigo foi removido e o card de troféus ganhou moldura D2.

### 🆕 Novo na 1.7

⚙️ **Opções dentro do jogo.** As opções do port agora são telas do próprio jogo, com as janelas, a letra e a mãozinha dele. Abra "Opções" no título ou no menu e troque de página com L1 e R1: Jogo, Vídeo, Filtros, Controles, Teclas, Troféus, Cheats e Personagens.

<p align="center"><img src="docs/images/opcoes-nativas.jpg" width="820"><br><sub>Na europeia 3.00. Nas outras versões, as mesmas opções abrem em um painel por cima do jogo.</sub></p>

🏆 **Troféus com progresso até a platina.** Os 51 troféus com os ícones do jogo, a data de cada um e um aviso a cada conquista. Precisa da atualização 3.00 (ou 2.30 americana).

<p align="center"><img src="docs/images/trofeus.jpg" width="820"><br><sub>A página de troféus e o aviso na tela.</sub></p>

🎨 **Pack HD do Vita, agora com cenários.** Além de personagens, monstros e armas, entram cenários, fundos e telas do pack feito para *Absence of Detention* (PCSB00098), e as figuras que saíam com as cores de outra variante foram corrigidas.

<p align="center"><img src="docs/images/pack-cenario.jpg" width="820"><br><sub>O mesmo lugar, sem e com o pack. Troca na hora em Opções > Vídeo.</sub></p>

O pack é de quem o fez e não vem com o port. Baixe o seu e escolha o .zip ou .rar em **Extras** no launcher. Quem já usava o pack precisa adicioná-lo de novo.

- 🖱️ **Câmera no mouse:** segure o botão direito ou o do meio e arraste. Com o mouse em uso, o dedo parado dos menus some.
- ⌨️ **WASD + Espaço** em um clique, em Teclas ou no launcher.
- ⚡ **Telas cheias de texto mais leves** e contador de FPS novo.

<p align="center"><img src="docs/images/mouse.gif" width="720"><br><sub>Escolher a unidade, abrir o menu e mover no mapa, tudo no clique (vídeo acelerado).</sub></p>

### ✨ Destaques

- 🎞️ **60 fps, e a taxa do monitor:** o jogo roda a 60 e o port desenha quadros a mais entre um e outro, para 120, 144, 180 Hz ou mais.
- 🖥️ **Imagem:** resolução nativa, resolução interna de 50% a 200%, FSR 1.0, HDR, ultrawide 21:9 e 32:9, filtros de nitidez, scanlines e CRT. Quase tudo muda sem reiniciar.
- 🎨 **Sprites do seu jeito:** pixel perfeito, HD ou original.
- ✨ **Retratos, bustos e interface em HD, opcionais:** o launcher cria no seu PC, a partir do seu disco. Baixa 45 MB e usa a placa de vídeo (Vulkan).
- 🇧🇷 **Tradução PT-BR:** história, menus, guias, narração, quadrinhos e títulos dos capítulos. Magias, armas, itens, classes e clubes ficam em inglês.
- 🚀 **Launcher em vidro**, claro ou escuro, em quatro idiomas: prepara e atualiza o jogo, com troca de teclas, backup automático dos saves e aviso de versão nova.
- 🏆 **Atualização 3.00 (Europa) ou 2.30 (EUA), opcional:** troféus e mapas novos, com saves separados. O launcher monta a partir da sua atualização.
- ⚙️ **Opções dentro do jogo:** vídeo, filtros, teclas, velocidade do jogo, cheats e editor de personagens.
- 🖱️ **Mouse de verdade:** aponte e clique nos menus e no mapa, ande e converse na base. F10 desliga e liga.
- 🎨 **Pack HD do Vita (Vita3K):** use o seu pack de Absence of Detention (PCSB00098) aqui, escolhendo o .zip ou .rar no launcher.

### 🎮 Compatibilidade

| Versão do jogo | Estado |
|---|:---:|
| **Europa** · BLES00452 1.00 | ✅ Funciona |
| **Europa** · atualização 3.00 | ✅ Funciona, com os seus arquivos já abertos |
| **Estados Unidos** · BLUS30181 1.00 | ✅ Funciona |
| **Estados Unidos** · atualização 2.30 | ✅ Funciona, com os seus arquivos já abertos |
| Outras regiões | ⚪ Não testadas |
| DLC | ❌ Ainda não suportada |

A europeia foi testada no Windows com uma RTX 5070 e monitor de 180 Hz; a americana foi jogada só no ambiente de teste (Wine) e, no Windows, conferida até a tela de título. O que já foi testado e o que ainda falta está no [manual](LEIA-ME.md).

### ⚙️ Configuração inicial

Uma instalação nova abre em inglês, em tela cheia 1920×1080, com V-Sync desligado, quadros extras na taxa do monitor, pixel perfeito, nitidez e scanlines leves e contador de FPS. Tudo muda no launcher ou em **Opções**, dentro do jogo (**F1** ou **Start + Select** também abrem).

---

## 🖼️ Galeria / Gallery

<table>
<tr><td align="center"><img src="docs/images/jogo-dialogo-busto.jpg" width="300"><br><sub>Diálogo / Dialogue</sub></td><td align="center"><img src="docs/images/jogo-batalha-pack.jpg" width="300"><br><sub>Batalha, com o pack / Battle, with the pack</sub></td><td align="center"><img src="docs/images/jogo-escadaria.jpg" width="300"><br><sub>Cena / Scene</sub></td></tr>
<tr><td align="center"><img src="docs/images/jogo-quarto.jpg" width="300"><br><sub>Quarto do Mao / Mao's room</sub></td><td align="center"><img src="docs/images/jogo-batalha-envio.jpg" width="300"><br><sub>Painel Base / Base Panel</sub></td><td align="center"><img src="docs/images/menu-f1-video.jpg" width="300"><br><sub>Menu F1 / F1 menu</sub></td></tr>
</table>

**Tradução PT-BR / Brazilian Portuguese translation**

<table>
<tr><td align="center"><img src="docs/images/ptbr-narracao.jpg" width="300"><br><sub>Narração / Narration</sub></td><td align="center"><img src="docs/images/ptbr-quadrinhos.jpg" width="300"><br><sub>Quadrinhos / Comic</sub></td><td align="center"><img src="docs/images/ptbr-capitulo.jpg" width="300"><br><sub>Capítulos / Chapters</sub></td></tr>
</table>

**Launcher**

<table>
<tr><td align="center"><img src="docs/images/launcher-inicio.jpg" width="300"><br><sub>Início / Home</sub></td><td align="center"><img src="docs/images/launcher-video.jpg" width="300"><br><sub>Vídeo / Video</sub></td><td align="center"><img src="docs/images/launcher-controles.jpg" width="300"><br><sub>Controles / Controls</sub></td></tr>
<tr><td align="center"><img src="docs/images/launcher-saves.jpg" width="300"><br><sub>Saves e backups</sub></td><td align="center"><img src="docs/images/launcher-extras.jpg" width="300"><br><sub>Extras, com o pack / Extras, with the pack</sub></td></tr>
<tr><td align="center"><img src="docs/images/launcher-novidades.jpg" width="300"><br><sub>Novidades / What's new</sub></td><td align="center"><img src="docs/images/launcher-preparar.jpg" width="300"><br><sub>Preparação / Preparing</sub></td></tr>
</table>

**Imagens em HD (opcional) / HD pictures (optional)**

<p align="center"><img src="docs/images/hd-antes-depois.jpg" width="820"><br><sub>PS3 × HD. As imagens ampliadas não vêm no pacote: o launcher cria no seu PC. / The enlarged pictures are not included: the launcher makes them on your PC.</sub></p>

---

### 🗂️ O que tem aqui

| Pasta | Conteúdo |
|---|---|
| [`d3/src`](d3/src), [`d3/main.cpp`](d3/main.cpp) | Ligação com o jogo: arquivos, som, tradução e cheats |
| [`d3/graphics`](d3/graphics) | Renderizador D3D12, quadros extras, filtros e texturas |
| [`d3/launcher`](d3/launcher) | Launcher do Windows |
| [`d3/traducao`](d3/traducao) | Textos PT-BR e ferramentas |
| [`d3/tools`](d3/tools) | Preparação automática, geração do código a partir do seu disco e pacotes de textura |
| [`d3/sdk-disgaea3.diff`](d3/sdk-disgaea3.diff) | Alterações no SDK ps3recomp |

### 🤝 Como ajudar

Abra uma [issue](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues) com o registro mais recente de `dados\logs` e, se possível, uma captura de tela. Testes em outras placas, monitores e partes da história ajudam muito. Pull requests são bem-vindos.

☕ Se quiser apoiar o trabalho, você pode me pagar um café no [Buy Me a Coffee](https://buymeacoffee.com/LUUKASR). É opcional: o projeto é gratuito e o apoio não libera jogo nem recurso extra.

### ℹ️ Sobre

Irmão do [port do Disgaea D2](https://github.com/LUUKASR1/disgaea-d2-recomp-windows), feito com ajuda de IA (direção e testes humanos). Parte do projeto de [Sean13128](https://github.com/Sean13128/disgaea-d2-recomp) e do [ps3recomp](https://github.com/sp00nznet/ps3recomp). [Créditos](THIRD_PARTY_NOTICES.md) · [Licença](LICENSE)

---

## 🇺🇸 English

> **Nothing from the game is included:** no disc files, firmware, keys, saves or compiled game code. The launcher builds the game on your PC from your own copy. Independent project, not affiliated with the rights holders.

**Install**

1. Download the package from [Releases](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest) and extract it.
2. Put the ISO of your copy inside the `PORT` folder, or drag it onto the launcher. If you already have the `PS3_GAME` folder, keep it next to `PORT`.
3. Open `Disgaea3.exe`, click **PREPARE** and wait. The launcher extracts the ISO, downloads the compiler, converts the code from your disc and compiles it.
4. The button becomes **PLAY**.

**You need:** your own European (BLES00452 1.00) or American (BLUS30181 1.00) copy, as an already decrypted ISO or a folder, plus the decrypted files `EBOOT.elf` and `NisGraphics.spu.elf` next to the ISO or in `PS3_GAME\USRDIR` (they do not exist inside the ISO; the project decrypts nothing and does not provide keys), 64-bit Windows, a DirectX 12 graphics card, internet for a download of about 300 MB, and 5 GB of free space (8 GB with the ISO). Preparing happens once and resumes if interrupted. Later versions compile only what changed. You can also [build it by hand](docs/COMPILAR.md#english).

**New in 1.8.0**

🎨 **Disgaea D2 gothic theme.** Redesigned Windows launcher (obsidian, silver, gold and crimson) with `ICON0.PNG`, edition badge, Home trophy strip and a full **Trophies tab** (0/51, filters and 2-column grid). In-game **Save / Load** dialogs, toasts and progress bars now share the exact same theme.

<p align="center"><img alt="Launcher Before vs After" src="docs/images/1.8.0/compare-launcher.gif" width="760"><br><sub>Auto-playing wipe comparison · <a href="https://luukasr1.github.io/disgaea3-absence-of-justice-recomp/compare.html">Open interactive draggable slider →</a></sub></p>

<p align="center"><img alt="Save/Load Dialog Before vs After" src="docs/images/1.8.0/compare-load.gif" width="760"></p>

<p align="center"><img alt="Title Screen Logo Before vs After" src="docs/images/1.8.0/compare-title.gif" width="760"></p>

- 🎥 **Battle camera:** choose `Game default`, `Keep zoom` or `Zoom and angle` in **Settings > Controls > Battle camera**.
- 💾 **Import / Export Saves (`.zip`):** nested subfolders, `__MACOSX/` filter, automatic backup, **Merge / Replace** dialog and drag-and-drop.
- ⚙️ **Unified native options:** legacy F1 overlay removed on European 3.00, plus a D2-styled trophy preview card.

**New in 1.7**

⚙️ **Settings inside the game.** The port's settings are now screens of the game itself, with its windows, font and hand. Open "Settings" in the title or the menu and change page with L1 and R1: Game, Video, Filters, Controls, Keys, Trophies, Cheats and Characters.

<p align="center"><img src="docs/images/opcoes-nativas.jpg" width="820"><br><sub>On the European 3.00. On the other versions the same settings open in a panel over the game.</sub></p>

🏆 **Trophies with progress to platinum.** All 51 trophies with the game's icons, the date of each one and a notice when you earn one. Needs the 3.00 update (or the American 2.30).

<p align="center"><img src="docs/images/trofeus.jpg" width="820"><br><sub>The trophies page and the notice on screen.</sub></p>

🎨 **Vita HD pack, now with scenery.** Besides characters, monsters and weapons, the scenery, backgrounds and screens of the pack made for *Absence of Detention* (PCSB00098) are used, and figures that showed up in the colours of another variant are fixed.

<p align="center"><img src="docs/images/pack-cenario.jpg" width="820"><br><sub>The same place, without and with the pack. It switches at once in Settings > Video.</sub></p>

The pack belongs to its author and does not come with the port. Download yours and choose its .zip or .rar in **Extras** in the launcher. If you already used the pack, add it again.

- 🖱️ **Camera on the mouse:** hold the right or middle button and drag. While the mouse is in use, the still finger of the menus goes away.
- ⌨️ **WASD + Space** in one click, in Keys or in the launcher.
- ⚡ **Lighter text-heavy screens** and a new FPS counter.

<p align="center"><img src="docs/images/mouse.gif" width="720"><br><sub>Picking a unit, opening its menu and moving it on the map, all by clicking (sped up video).</sub></p>

**Highlights**

- 🎞️ **60 fps, and your monitor's rate:** the game runs at 60 and the port draws extra frames in between, for 120, 144, 180 Hz or more.
- 🖥️ **Picture:** native resolution, 50% to 200% internal resolution, FSR 1.0, HDR, 21:9 and 32:9 ultrawide, sharpening, scanlines and CRT filters. Almost everything changes without a restart.
- 🎨 **Sprites your way:** pixel perfect, HD or original.
- ✨ **Optional HD portraits, busts and interface:** the launcher makes them on your PC, from your disc. It downloads 45 MB and uses your graphics card (Vulkan).
- 🇧🇷 **Brazilian Portuguese translation** of the story, menus, guides, narration, comic pages and chapter titles.
- 🚀 **Glass launcher**, light or dark, in four languages: it prepares and updates the game, with key binding, automatic save backups and a new version notice.
- 🏆 **Optional 3.00 (Europe) or 2.30 (US) update:** trophies and new maps, with separate saves. The launcher builds it from your own update.
- ⚙️ **Settings inside the game:** video, filters, keys, game speed, cheats and a character editor.
- 🖱️ **A real mouse:** point and click in menus and on the map, walk and talk in the base. F10 turns it off and on.
- 🎨 **Vita HD pack (Vita3K):** use your Absence of Detention pack (PCSB00098) here, by choosing its .zip or .rar in the launcher.

**Compatibility.** Europe BLES00452 1.00 and US BLUS30181 1.00 work, and so do their updates (3.00 and 2.30) if you provide your own already opened files. Other regions are untested. DLC is not supported yet. The European version was tested on Windows with an RTX 5070 and a 180 Hz monitor; the American one was played only in the test environment (Wine) and, on Windows, checked up to the title screen.

**First run.** A new installation starts in English, full screen at 1920×1080, V-Sync off, extra frames at the monitor's rate, pixel perfect sprites, light sharpening and scanlines, and an FPS counter. Change anything in the launcher or in **Settings**, inside the game (**F1** or **Start + Select** also open it).

**Help.** Open an [issue](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues) with the newest log from `dados\logs` and a screenshot if possible. Pull requests are welcome.

**Support.** ☕ If you want to support the work, you can [buy me a coffee](https://buymeacoffee.com/LUUKASR). It is optional: the project is free, and support does not unlock any game or extra feature.

**Credits.** Sibling of the [Disgaea D2 port](https://github.com/LUUKASR1/disgaea-d2-recomp-windows), made with AI assistance under human direction and testing. Based on [Sean13128's project](https://github.com/Sean13128/disgaea-d2-recomp) and [ps3recomp](https://github.com/sp00nznet/ps3recomp). See [notices](THIRD_PARTY_NOTICES.md) and [license](LICENSE).
