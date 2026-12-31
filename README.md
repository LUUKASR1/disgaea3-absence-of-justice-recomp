<p align="center"><img alt="Disgaea 3: Absence of Justice — PC port" src="docs/images/banner.jpg" width="880"></p>

<h1 align="center">Disgaea 3: Absence of Justice — PC port</h1>
<p align="center"><b>Windows x64 · DirectX 12</b> · the PS3 disc, recompiled to run natively.<br>
<a href="#-english">English</a> · <a href="#-português">Português</a></p>

<p align="center">
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest"><img alt="Version" src="docs/images/badges/version.svg"></a>
<img alt="Windows" src="docs/images/badges/windows.svg">
<br>
<img alt="Europe" src="docs/images/badges/europe.svg">
<img alt="US" src="docs/images/badges/us.svg">
<img alt="Launcher" src="docs/images/badges/launcher-langs.svg">
<img alt="Game" src="docs/images/badges/game-lang.svg">
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues"><img alt="Issues" src="docs/images/badges/help.svg"></a>
</p>

<p align="center">
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest"><b>⬇️ Download</b></a> ·
<a href="https://luukasr1.github.io/disgaea3-absence-of-justice-recomp/compare.html"><b>🔁 Before / After Slider</b></a> ·
<a href="#%EF%B8%8F-gallery--before--after">🖼️ Gallery</a> ·
<a href="docs/COMPILAR.md">🛠️ Build</a> ·
<a href="LEIA-ME.md">📖 Manual</a> ·
<a href="https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues">🐞 Report issue</a>
</p>

<p align="center">
<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
<br>
<a href="https://buymeacoffee.com/LUUKASR"><img alt="Buy Me a Coffee" src="docs/images/badges/bmc.svg"></a>
</p>

---

## 🇺🇸 English

> **Nothing from the game is included:** no disc files, firmware, keys, saves, or compiled game code. The launcher's Home picture is official promotional art, © Nippon Ichi Software. The launcher builds the game on your PC from your own copy. Independent project, not affiliated with the rights holders.

### 🆕 New in 1.9.0

- ⚙️ **In-game options in every version:** the port's pages inside the game's own Settings screen (L1 / R1), now also on European 1.00 and American 1.00 and 2.30.
- 🔐 **Encrypted ISOs:** pick your disc's encrypted `.iso` and its key (`.dkey` / `.key`). No need to decrypt it first.
- 🧰 **No more `EBOOT.elf` by hand:** the launcher makes `EBOOT.elf` and `NisGraphics.spu.elf` from your disc, using the official RPCS3 (downloaded, then deleted).
- 🚀 **[RecompLauncher](https://recomplauncher.com) support:** Easy Setup, straight to the game, 27 game settings, save backups and cloud saves (trophies too).
- 🏆 **Trophy list on 1.00:** all 51 with a picture. The 1.00 discs have no trophies, so the port itself recognizes 4 of them (damage and play time); the rest need your own 2.30 / 3.00 update.
- 🧩 **Vita pack fix:** a bug that could make characters vanish or show strange colours.
- ⚡ **Characters and performance:** room for 512 textures per frame (it was 96, and the rest came out without texture), pack pictures ready before they are needed, and a more precise clock for a steady 60.
- ⚡ **Lighter:** less processor use, smaller hitches when maps load, and the base no longer flickers.
- 🖥️ **G-Sync / FreeSync:** new V-Sync option for screens that follow the game.
- 🎮 **Buttons that match your controller:** PlayStation or Xbox, chosen by what is connected.
- 💾 **Safer saves:** clearer overwrite window, ZIP import with the right names and a list of what was left out, and a warning when a backup fails.
- 🧯 **Crash report:** if the game crashes, a message appears and the reason is kept in `dados\logs`.
- 📁 **Any folder:** the game opens from paths with `;`, accents or letters of other languages.
- 🖼️ **Your opening picture:** put it at `dados\loading.jpg`. Plus a new icon and trophies in the game's own colors.

### 🆕 New in 1.8.0

- 🎨 **Disgaea D2 gothic theme:** redesigned Windows launcher (obsidian, silver, gold and crimson) with `ICON0.PNG`, edition badge (`EU • v3.00`), Home trophy strip, and a full **Trophies tab** (0/51, P/G/S/B breakdown, filters, 2-column grid).
- 💬 **Matching in-game Save / Load dialogs:** confirmations, progress bars, toast notifications, and the FPS badge share the exact same obsidian/gold/crimson theme (legacy pink/purple removed).
- 🎥 **Battle camera:** choose `Game default`, `Keep zoom`, or `Zoom and angle` under **Settings > Controls > Battle camera** (persists across launches).
- 💾 **Import / Export Saves (`.zip`):** nested subfolders, `__MACOSX/` filtering, automatic backup, **Merge / Replace** prompt, and drag-and-drop.
- ⚙️ **Unified native options:** legacy F1 overlay removed on European 3.00, plus a D2-styled trophy preview card.
- 🧩 **Vita3K HD Pack (`pack_vita.py` + `vita3k.tab`):** included in the package so you can point **Extras > Vita HD pack (Vita3K)** at your `.zip`/`.rar` pack.

### 🖼️ Gallery &amp; Before / After

**1. Windows Launcher — Old vs 1.8.0**

<p align="center"><img alt="Launcher Before vs After" src="docs/images/1.8.0/compare-launcher.gif" width="760"><br><sub>Auto-playing wipe comparison · <a href="https://luukasr1.github.io/disgaea3-absence-of-justice-recomp/compare.html">Open interactive draggable slider (mouse &amp; touch) →</a></sub></p>

| Before (Old) | After (1.8.0) |
|:---:|:---:|
| <img src="docs/images/1.8.0/launcher-before.jpg" width="420"><br><sub>Legacy pink/purple glass sidebar</sub> | <img src="docs/images/1.8.0/launcher-after.jpg" width="420"><br><sub>D2 gothic theme + trophy strip + `ICON0.PNG`</sub> |

**2. In-Game Save / Load Dialog — Old vs 1.8.0**

<p align="center"><img alt="Load Dialog Before vs After" src="docs/images/1.8.0/compare-load.gif" width="760"></p>

| Before (Pink) | After (1.8.0) |
|:---:|:---:|
| <img src="docs/images/1.8.0/load-before.jpg" width="420"> | <img src="docs/images/1.8.0/load-after.jpg" width="420"> |

**3. Title Screen Logo — Before vs Fixed**

<p align="center"><img alt="Title Screen Logo Before vs After" src="docs/images/1.8.0/compare-title.gif" width="760"></p>

**More 1.8.0 Screenshots**

<table>
<tr><td align="center"><img src="docs/images/1.8.0/launcher-trophies.jpg" width="300"><br><sub>Trophies tab (0/51 &amp; filters)</sub></td><td align="center"><img src="docs/images/1.8.0/launcher-saves.jpg" width="300"><br><sub>Saves · Import/Export (.zip)</sub></td><td align="center"><img src="docs/images/1.8.0/launcher-video.jpg" width="300"><br><sub>Video settings</sub></td></tr>
<tr><td align="center"><img src="docs/images/1.8.0/launcher-controls.jpg" width="300"><br><sub>Controls &amp; key remapping</sub></td><td align="center"><img src="docs/images/1.8.0/launcher-extras.jpg" width="300"><br><sub>Extras &amp; Vita3K pack</sub></td><td align="center"><a href="https://luukasr1.github.io/disgaea3-absence-of-justice-recomp/compare.html"><b>Open interactive slider →</b></a><br><sub>Mouse &amp; touch comparison</sub></td></tr>
</table>

### ⬇️ Install

1. Download the package from [Releases](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest) and extract it.
2. Put your game ISO inside the `PORT` folder (or drag it onto the launcher). If it is encrypted, bring its `.dkey` along the same way. If you already have `PS3_GAME`, keep it next to `PORT`.
3. Open `Disgaea3.exe`, click **PREPARE**, and wait. The launcher extracts the ISO, downloads the compiler, converts your disc code, and builds the executable.
4. Click **PLAY**.

**Requirements:** your own European (`BLES00452 1.00`) or US (`BLUS30181 1.00`) ISO or folder. An encrypted ISO needs the key of your own disc (this project provides no keys). 64-bit Windows, DirectX 12 GPU, ~340 MB download, and 5 GB free (8 GB with ISO).

### ✨ Highlights

- 🎞️ **60 FPS + monitor refresh interpolation:** runs game logic at 60 FPS and generates intermediate frames for 120/144/180 Hz+ displays.
- 🖥️ **Display:** native resolution, 50%–200% internal scale, FSR 1.0, HDR, 21:9/32:9 ultrawide, sharpening, scanlines, and CRT filters.
- 🎨 **Sprites &amp; textures:** pixel perfect, HD portraits/busts/HUD (generated locally via Vulkan), or original PS3 — plus optional **Vita3K HD Pack** (`PCSB00098`).
- 🏆 **Trophies (3.00 EU / 2.30 US):** all 51 trophies with icons, dates, platinum progress, live preview card, and toast notifications.
- 🇧🇷 **PT-BR translation:** story, menus, guides, narration, comics, and chapter titles.
- 🖱️ **Full mouse support &amp; WASD+Space** (`F10` toggles mouse).

### 🎮 Compatibility

| Version | Status |
|---|:---:|
| **Europe** · BLES00452 1.00 | ✅ Working |
| **Europe** · Update 3.00 | ✅ Working (own decrypted files) |
| **US** · BLUS30181 1.00 | ✅ Working |
| **US** · Update 2.30 | ✅ Working (own decrypted files) |
| Other regions | ⚪ Untested |
| DLC | ❌ Not supported yet |

### 🤝 Support &amp; Credits

Open an [issue](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues) with the latest log from `dados\logs` and a screenshot if possible.
🙏 **Thanks &amp; contributions:** huge thanks to everyone reporting bugs, testing, and sharing logs on [GitHub Issues](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues), and special thanks to **`jhonatankiller1987`** (Discord &amp; Reddit) for constantly testing builds and sending logs.
☕ Optional support: [Buy Me a Coffee](https://buymeacoffee.com/LUUKASR).
Sibling of the [Disgaea D2 port](https://github.com/LUUKASR1/disgaea-d2-recomp-windows), based on [Sean13128's project](https://github.com/Sean13128/disgaea-d2-recomp) and [ps3recomp](https://github.com/sp00nznet/ps3recomp). [Notices](THIRD_PARTY_NOTICES.md) · [License](LICENSE)

---

## 🇧🇷 Português

> **Nada do jogo vem aqui:** nenhum arquivo do disco, firmware, chave, save ou código compilado do jogo. A imagem da tela inicial do launcher é arte oficial de divulgação, © Nippon Ichi Software. O launcher monta o jogo no seu PC a partir da sua própria cópia.

### 🆕 Novo na 1.9.0

- ⚙️ **Opções dentro do jogo em todas as versões:** as páginas do port na própria tela de opções do jogo (L1 / R1), agora também na europeia 1.00 e nas americanas 1.00 e 2.30.
- 🔐 **ISO cifrada:** escolha a `.iso` cifrada do seu disco e a chave dela (`.dkey` / `.key`). Não precisa abrir a ISO antes.
- 🧰 **Sem `EBOOT.elf` na mão:** o launcher cria o `EBOOT.elf` e o `NisGraphics.spu.elf` a partir do seu disco, com o RPCS3 oficial (baixado e apagado em seguida).
- 🚀 **Suporte ao [RecompLauncher](https://recomplauncher.com):** Easy Setup, direto para o jogo, 27 opções, backup e nuvem dos saves (e dos troféus).
- 🏆 **Lista de troféus na 1.00:** os 51, com imagem. Os discos 1.00 não têm troféus, então o port reconhece sozinho 4 deles (dano e tempo de jogo); os outros precisam da sua atualização 2.30 / 3.00.
- 🧩 **Pack do Vita corrigido:** um erro que podia fazer personagens sumirem ou saírem com cores estranhas.
- ⚡ **Personagens e desempenho:** lugar para 512 texturas por quadro (eram 96, e o resto saía sem textura), imagens do pack prontas antes de aparecerem e um relógio mais preciso para manter os 60.
- ⚡ **Mais leve:** menos uso do processador, travadinhas menores ao carregar mapas, e a base não pisca mais.
- 🖥️ **G-Sync / FreeSync:** nova opção de V-Sync para monitores que acompanham o jogo.
- 🎮 **Botões do seu controle:** PlayStation ou Xbox, conforme o que estiver ligado.
- 💾 **Saves mais seguros:** janela de sobrescrever mais clara, ZIP importado com o nome certo e a lista do que ficou de fora, e aviso quando um backup falha.
- 🧯 **Registro de quedas:** se o jogo cair, um aviso aparece e o motivo fica em `dados\logs`.
- 📁 **Qualquer pasta:** o jogo abre em caminhos com `;`, acentos ou letras de outros idiomas.
- 🖼️ **Sua imagem de abertura:** ponha em `dados\loading.jpg`. E mais: ícone novo e troféus com as cores do jogo.
- 🇧🇷 **Tradução:** textos que só existem na 3.00 europeia e na 2.30 americana.

### 🆕 Novo na 1.8.0

- 🎨 **Visual gótico estilo Disgaea D2:** launcher redesenhado (obsidiana, prata, ouro e carmesim) com `ICON0.PNG`, selo de edição (`EU • v3.00`), faixa de troféus na Home e **aba Troféus** completa (`0 / 51`, filtros e grade em 2 colunas).
- 💬 **Diálogos in-game no mesmo tema:** **Salvar / Carregar**, confirmações, barras de progresso, avisos (`toast`) e contador de FPS no mesmo visual escuro (sem nenhum tom rosa/roxo restante).
- 🎥 **Câmera na batalha:** escolha `Do jogo`, `Manter zoom` ou `Zoom e giro` em **Opções > Controles > Câmera na batalha**.
- 💾 **Importar / Exportar Saves (`.zip`):** subpastas, filtro `__MACOSX/`, backup automático, **Mesclar / Substituir** e arrastar-e-soltar.
- ⚙️ **Menu nativo unificado:** overlay F1 antigo removido na europeia 3.00 e card de preview de troféus no estilo D2.
- 🧩 **Pack HD do Vita (`pack_vita.py` + `vita3k.tab`):** incluído no pacote; basta apontar seu `.zip`/`.rar` em **Extras**.

### ⬇️ Instalação

1. Baixe em [Releases](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/releases/latest) e extraia.
2. Coloque a ISO da sua cópia em `PORT` (ou arraste para o launcher). Se ela for cifrada, traga a `.dkey` junto. O projeto não fornece chaves. Se já tiver `PS3_GAME`, deixe ao lado de `PORT`.
3. Abra `Disgaea3.exe`, clique em **PREPARAR** e aguarde.
4. Clique em **JOGAR**.

### 🤝 Agradecimentos e Contribuições

Muito obrigado a todos que testam, reportam problemas e enviam logs nas [Issues do GitHub](https://github.com/LUUKASR1/disgaea3-absence-of-justice-recomp/issues), e um agradecimento especial ao **`jhonatankiller1987`** (Discord e Reddit) por estar sempre testando as versões e enviando logs.

Veja a galeria e o comparativo interativo acima ([compare.html](https://luukasr1.github.io/disgaea3-absence-of-justice-recomp/compare.html)) e o manual completo em [LEIA-ME.md](LEIA-ME.md).
