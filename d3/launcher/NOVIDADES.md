# Português
## Novidades da 1.9.0
- **Opções do port dentro do jogo, em todas as versões:** abra "Settings" (Opções) no título ou no menu e troque de página com L1 e R1. Antes, só a europeia 3.00 tinha essas páginas. Agora a europeia 1.00 e as americanas 1.00 e 2.30 também têm, no lugar do painel do F1.
- **ISO cifrada:** o launcher abre a ISO cifrada do seu disco com a chave dela (`.dkey` ou `.key`). Deixe a chave ao lado da ISO, arraste as duas juntas ou escolha quando ele pedir. A chave só é lida: não é copiada nem vai para os registros.
- **Não precisa mais do `EBOOT.elf`:** o launcher cria o `EBOOT.elf` e o `NisGraphics.spu.elf` a partir do seu disco, usando o RPCS3 oficial, que ele baixa e apaga em seguida. Quem já tem os dois arquivos pode continuar usando os seus.
- Também aceita a pasta do jogo já extraída, só com o `EBOOT.BIN`.
- **RecompLauncher:** preparação sem abrir janela, botão Jogar que vai direto para o jogo, 27 opções na página do jogo, e backup e nuvem para saves e troféus.
- Se você já jogava pelo RecompLauncher: os saves agora ficam em `recompdata`. Para trazer os antigos, copie `hdd0`, `hdd0-300` e `gamedata` de `dados` para `recompdata`. Nada é apagado.
- **Tela inicial nova:** com imagem do jogo e as novidades da versão. Clique no quadro para ver todas.
- **Personagens com cores erradas ou pedaços faltando:** corrigido um caso em que a placa de vídeo ficava com a imagem antiga depois de o jogo trocar os desenhos.
- **Pack de texturas do Vita:** corrigido um erro que podia fazer personagens sumirem ou saírem com cores estranhas.
- **Troféus na 1.00:** a lista dos 51 aparece com imagem ao lado e aviso ao ganhar. O disco 1.00 não tem troféus, então ali o port só reconhece 4: os três de dano e o de 10 horas de jogo. Os outros precisam da sua atualização 2.30 ou 3.00.
- **Imagens originais dos troféus:** copie a pasta "TROPDIR" da sua atualização para a pasta "atualizacao". Sem ela, o port usa desenhos próprios.
- **Personagens sem textura ou piscando:** o port só tinha lugar para 96 texturas por quadro, e o que passava disso saía sem textura. Agora são 512. O jogo também podia trocar um desenho enquanto ele ainda estava sendo lido; agora ele espera.
- **Pack do Vita sem troca à vista:** as imagens dos personagens vão para a placa de vídeo antes de aparecerem. O personagem que clareia, escurece ou muda de tom continua com a imagem do pack.
- **Desempenho:** relógio mais preciso para manter os 60 quadros do jogo sem os quadros extras, e menos paradas ao entrar em mapas.
- Mais leve: menos uso do processador e travadinhas menores ao carregar mapas. A base não pisca mais.
- V-Sync ganhou a opção **G-Sync / FreeSync**, para monitores que acompanham o jogo.
- Os botões na tela seguem o controle ligado: PlayStation ou Xbox.
- Tela de abertura: ponha uma imagem sua em `dados\loading.jpg` e ela aparece enquanto o jogo carrega.
- Ícone novo e troféus com as cores do jogo.
- Saves mais seguros: a janela de sobrescrever deixa claro qual botão está escolhido, o ZIP importa com o nome certo e avisa o que ficou de fora, e um backup que falhou não passa mais despercebido.
- Se o jogo cair, um aviso aparece e o motivo fica em `dados\logs`.
- O jogo abre em pastas com `;`, acentos ou letras de outros idiomas.
- Traduzidos os textos que só existem na 2.30 americana.

## Novidades da 1.8.1
- Corrigido: PREPARAR parava com o erro "FSR header drift: ffx_a.h".

## Novidades da 1.8.0
- **Câmera na batalha:** em **Opções > Controles > Câmera na batalha**, escolha **Do jogo**, **Manter zoom** ou **Zoom e giro** para começar cada batalha como você deixou a última. Vale depois de fechar o jogo.
- Importação e exportação de saves em `.zip` direto na aba Saves (ou arrastando o `.zip` para o launcher).
- Aceita saves em subpastas, ignora lixo como `__MACOSX/`, faz backup automático antes de importar e pergunta se você quer **Mesclar** (só os slots do ZIP) ou **Substituir tudo**.

## Novidades da 1.7.0
- As opções do port agora fazem parte do próprio jogo, com as janelas, a letra e a mãozinha dele: abra "Opções" no título ou no menu e troque de página com L1 e R1. São as opções do jogo e mais oito páginas: Jogo, Vídeo, Filtros, Controles, Teclas, Troféus, Cheats e Personagens. Valem no controle, no teclado e no mouse. (Nas versões sem a atualização 3.00 europeia, abre um painel por cima do jogo.)
- Pack de texturas do Vita: agora também cenários, fundos e telas, além de mais personagens. Corrigidas as figuras que apareciam com as cores de outra variante. Quem já tinha o pack precisa adicioná-lo de novo em Extras. O que não existe no jogo do PS3 fica de fora.
- Telas cheias de texto, como as opções e os menus, ficaram muito mais leves.
- Aba Troféus: os 51 troféus, com os ícones do jogo, a data de cada um e quanto falta para a platina. A platina agora sai sozinha, e cada troféu mostra um aviso. Precisa da versão 3.00 (ou 2.30 americana).
- Com o mouse em uso, o dedo parado dos menus some e fica só a mãozinha do ponteiro. No teclado ou no controle ele volta.
- Os botões na tela mostram as teclas do seu teclado, e voltam aos do controle quando você pega nele.
- Contador de FPS novo: simples ou detalhado, com gráfico, no canto que você escolher.
- O vídeo de abertura pode ser ligado em Opções > Jogo.
- Corrigido: tocar em Alt parava o jogo, e o nome dos saves aparecia com símbolos estranhos.

## Novidades da 1.6.0
- Gire a câmera com o mouse: segure o botão direito ou o do meio e arraste para os lados. Para cima ou para baixo muda o zoom. A sensibilidade fica em F1 > Sistema.
- Teclado WASD + Espaço em um clique, em F1 > Teclas ou na página Controles: WASD anda, Espaço confirma, Q e E giram a câmera, C muda o zoom, R abre o menu e X volta. As setas continuam valendo, e acelerar passa para Ctrl.
- A mãozinha do mouse agora aponta para cima e afunda ao clicar, e a seleção dos menus acompanha o mouse mais rápido.

## Novidades da 1.5.1
- O ponteiro do mouse agora é a mãozinha do próprio jogo, do mesmo tamanho em qualquer resolução.
- F10 desliga e liga o mouse a qualquer momento. Continua também em F1 > Sistema e na página Vídeo.

## Novidades da 1.5.0
- Mouse de verdade, em todo o jogo: aponte e clique nos menus, clique na casa ou no personagem no mapa, ande e converse na base. Botão direito volta (na base, abre o menu), botão do meio é o triângulo e a roda rola as listas ou gira o mapa. Desligue em F1 > Sistema ou na página Vídeo.
- Pack de sprites do Vita3K: em Extras, escolha o .zip ou .rar do pack de texturas de Disgaea 3: Absence of Detention (PCSB00098) que você baixou. Personagens, monstros e armas passam a usar os desenhos dele. Liga e desliga em F1 > Vídeo, na hora.
## Novidades da 1.4.0
- Disco americano (BLUS30181): o launcher prepara a versão 1.00 a partir da sua ISO ou pasta, com cheats, editor de personagens e imagens HD.
- Atualização americana 2.30, opcional, do mesmo jeito que a 3.00 europeia: ponha a sua, com os arquivos já abertos, na pasta "atualizacao".
- Tradução para português também na americana. A fonte dela não tem acentos, então o port desenha as letras que faltam.
## Novidades da 1.3.0
- Atualização europeia 3.00, opcional: ponha a sua, com os arquivos já abertos, na pasta "atualizacao" e clique em "Instalar a sua atualização 3.00". Traz troféus, correções e mapas novos. Dá para voltar para a 1.00 quando quiser.
- Cada versão tem os próprios saves. Na primeira vez, a 3.00 começa com uma cópia dos seus.
- Launcher: o cartão do save mostrava letras estranhas em saves feitos em português. Corrigido.
## Novidades da 1.2.0
- Retratos, bustos e interface em HD, para quem quiser: marque a opção antes de PREPARAR ou use Extras > Retratos e interface em HD. São criados no seu PC, a partir do seu disco. Baixa 45 MB e precisa de placa com Vulkan.
- Corrigido: atualizar o jogo depois de mudar a pasta PORT de lugar dava erro.
## Novidades da 1.1.0
- O launcher prepara o jogo sozinho: baixa o compilador, converte o código do seu disco e compila neste PC. Pode ser interrompido e continua de onde parou.
- Aceita a ISO do seu disco: ponha ao lado do launcher, escolha ou arraste para a janela. Ele extrai o jogo sozinho.
- Quando sair uma versão nova, ele atualiza o jogo do mesmo jeito, só com o que mudou.
## Novidades da 1.0.0
- Primeira versão estável.
- Sem V-Sync em monitores de 120 Hz ou mais, o jogo podia cair para cerca de 42 fps e ficar lento. Corrigido.
- Instalação nova já vem configurada: tela cheia em 1080p, Pixel perfeito, nitidez e scanlines leves, contador de FPS e jogo em inglês. Quem já tem o port mantém as próprias opções.
## Novidades da 0.13
- Português: a narração entre os capítulos, os quadrinhos da abertura, os títulos dos capítulos e os votos da Assembleia, que eram imagens em inglês.
## Novidades da 0.12
- Interface em HD: molduras, letras, números e ícones redesenhados por IA.
- 83 bustos grandes dos personagens, os dos diálogos, também em HD.
- As imagens em HD agora aparecem também em "Pixel perfeito". Antes, só na opção HD.
- Mapas pesados mais leves para o processador.
## Novidades da 0.11
- Corrigido: salvar por cima de um save podia falhar, e o jogo não abria mais depois. O save novo é recuperado sozinho.
## Novidades da 0.10
- Mapas 3D mais leves para o processador: a base cai menos de 60 fps.
## Novidades da 0.9
- F1 > Vídeo: resolução, resolução interna, upscaler, formato da tela, HDR e V-Sync mudam ao fechar o menu. Não é mais preciso sair do jogo.
- V-Sync desligado agora funciona. Antes a opção não tinha efeito.
- Reiniciar pelo menu (ao trocar o idioma) não deixa mais duas cópias do jogo abertas.
- Quadros extras: as caixas de texto não piscam mais quando mudam de tamanho.
- Launcher: página Novidades e aviso de versão nova. Abre em inglês até você escolher o idioma.
## Novidades da 0.8
- Quadros extras (fluidez) para monitores de 120, 144, 180 e 240 Hz. O jogo continua a 60.
## Novidades da 0.7
- Launcher e menu F1 em vidro, cheats, 367 retratos em HD, ultrawide e velocidade do jogo.
- Corrigida a tela preta que podia aparecer depois de pular uma cena.
# English
## New in 1.9.0
- **The port's options inside the game, in every version:** open "Settings" in the title or the menu and change page with L1 and R1. Only European 3.00 had these pages; now European 1.00 and American 1.00 and 2.30 have them too, in place of the F1 panel.
- **Encrypted ISO:** the launcher opens your disc's encrypted ISO with its key (`.dkey` or `.key`). Keep the key next to the ISO, drag both together, or choose it when asked. The key is only read: it is not copied and never goes into the logs.
- **`EBOOT.elf` is no longer needed:** the launcher makes `EBOOT.elf` and `NisGraphics.spu.elf` from your disc with the official RPCS3, which it downloads and then deletes. If you already have both files, yours still work.
- An already extracted game folder with only `EBOOT.BIN` works too.
- **RecompLauncher:** setup without opening a window, a Play button that goes straight to the game, 27 settings on the game's page, and backup and cloud for saves and trophies.
- If you already played through RecompLauncher: saves are now kept in `recompdata`. To bring the old ones, copy `hdd0`, `hdd0-300` and `gamedata` from `dados` to `recompdata`. Nothing is deleted.
- **New Home screen:** with a picture of the game and what's new in this version. Click the panel to see everything.
- **Characters with wrong colours or missing pieces:** fixed a case where the video card kept the old image after the game changed the drawings.
- **Vita texture pack:** fixed a bug that could make characters vanish or show strange colours.
- **Trophies on 1.00:** all 51 are listed with a picture, and a notice shows when you earn one. The 1.00 disc has no trophies, so there the port only recognizes 4: the three damage ones and the 10 hours of play. The others need your 2.30 or 3.00 update.
- **Original trophy pictures:** copy the "TROPDIR" folder of your update into the "atualizacao" folder. Without it, the port uses its own drawings.
- **Characters without texture or flickering:** the port only had room for 96 textures per frame, and anything past that was drawn without one. There is now room for 512. The game could also change a picture while it was still being read; now it waits.
- **Vita pack without visible swaps:** character pictures go to the video card before they are needed. A character that brightens, darkens or is tinted keeps the pack picture.
- **Performance:** a more precise clock to hold the game's 60 frames when extra frames are off, and fewer stops when entering maps.
- Lighter: less processor use and smaller hitches when maps load. The base no longer flickers.
- V-Sync has a new **G-Sync / FreeSync** option, for screens that follow the game.
- On-screen buttons match the connected controller: PlayStation or Xbox.
- Opening screen: put a picture of yours at `dados\loading.jpg` and it shows while the game loads.
- New icon, and trophies in the game's own colors.
- Safer saves: the overwrite window makes the chosen button clear, ZIP import uses the right names and tells you what was left out, and a failed backup no longer goes unnoticed.
- If the game crashes, a message appears and the reason is kept in `dados\logs`.
- The game opens from folders with `;`, accents or letters of other languages.
- Brazilian Portuguese: translated the texts that only exist in the American 2.30.

## New in 1.8.1
- Fixed: PREPARE stopped with the error "FSR header drift: ffx_a.h".

## New in 1.8.0
- **Battle camera:** in **Settings > Controls > Battle camera**, choose **Game default**, **Keep zoom** or **Zoom and angle** so each battle starts the way you left the last one. Kept after closing the game.
- Save import and export as `.zip` right from the Saves tab (or by dragging the `.zip` onto the launcher).
- Accepts saves inside subfolders, skips `__MACOSX/` junk, backs up current saves automatically before importing, and asks whether to **Merge** (only slots from the ZIP) or **Replace all**.

## New in 1.7.0
- The port's options are now part of the game itself, with its windows, font and hand: open "Settings" in the title or the menu and change page with L1 and R1. The game's own settings come first, then eight pages: Game, Video, Filters, Controls, Keys, Trophies, Cheats and Characters. They work with the controller, the keyboard and the mouse. (Versions other than the European 3.00 open a panel over the game.)
- Vita texture pack: scenery, backgrounds and screens too, and more characters. Figures that showed up in the colours of another variant are fixed. If you already had the pack, add it again in Extras. What the PS3 game does not have stays out.
- Screens full of text, such as the settings and the menus, are much lighter.
- Trophies tab: all 51 trophies with the game's own icons, the date of each one and how far the platinum is. The platinum now unlocks by itself, and every trophy shows a notice. Needs version 3.00 (or the American 2.30).
- With the mouse in use, the resting hand of the menus goes away and only the pointer stays. It comes back with the keyboard or the controller.
- The buttons on the screen show your keyboard's keys, and go back to the controller's when you pick it up.
- New FPS counter: simple or detailed, with a graph, in the corner you choose.
- The opening movie can be turned on in Settings > Game.
- Fixed: tapping Alt stopped the game, and save names showed strange symbols.

## What's new in 1.6.0
- Turn the camera with the mouse: hold the right or middle button and drag sideways. Up or down changes the zoom. The sensitivity is in F1 > System.
- WASD + Space keyboard in one click, in F1 > Keys or on the Controls page: WASD walks, Space confirms, Q and E turn the camera, C changes the zoom, R opens the menu and X goes back. The arrows still work, and speeding up moves to Ctrl.
- The hand of the mouse now points up and goes down when you click, and the menu selection follows the mouse faster.

## What's new in 1.5.1
- The mouse pointer is now the game's own little hand, in the same size at any resolution.
- F10 turns the mouse off and on at any time. It is still in F1 > System and on the Video page too.

## What's new in 1.5.0
- A real mouse, in the whole game: point and click in the menus, click a tile or a character on the map, walk and talk in the base. Right button goes back (in the base, it opens the menu), middle button is Triangle, and the wheel scrolls lists or turns the map. Turn it off in F1 > System or on the Video page.
- Vita3K sprite pack: in Extras, choose the .zip or .rar of the Disgaea 3: Absence of Detention (PCSB00098) texture pack you downloaded. Characters, monsters and weapons then use its drawings. It switches on and off in F1 > Video, at once.
## What's new in 1.4.0
- American disc (BLUS30181): the launcher prepares version 1.00 from your ISO or folder, with cheats, the character editor and HD pictures.
- Optional American 2.30 update, just like the European 3.00: put yours, with the files already opened, in the "atualizacao" folder.
- The Brazilian Portuguese translation works on the American version too.
## What's new in 1.3.0
- European 3.00 update, optional: put yours, with the files already opened, in the "atualizacao" folder and click "Install your 3.00 update". It brings trophies, fixes and new maps. You can go back to 1.00 at any time.
- Each version has its own saves. The first time, 3.00 starts with a copy of yours.
- Launcher: the save card showed odd letters for saves made in Portuguese. Fixed.
## What's new in 1.2.0
- HD portraits, busts and interface, if you want them: tick the option before PREPARE or use Extras > HD portraits and interface. They are made on your PC, from your disc. It downloads 45 MB and needs a Vulkan graphics card.
- Fixed: updating the game after moving the PORT folder failed.
## What's new in 1.1.0
- The launcher prepares the game by itself: it downloads the compiler, converts the code from your disc and compiles it on this PC. You can stop it and it resumes where it left off.
- It accepts your disc's ISO: put it next to the launcher, choose it or drag it onto the window. The game is extracted for you.
- When a new version comes out, it updates the game the same way, only with what changed.
## What's new in 1.0.0
- First stable version.
- Without V-Sync on monitors of 120 Hz or more, the game could drop to about 42 fps and run slow. Fixed.
- A new installation comes ready: 1080p full screen, Pixel perfect, light sharpening and scanlines, FPS counter and the game in English. Existing installations keep their own options.
## What's new in 0.13
- Portuguese only: chapter narration, the opening comic, chapter titles and Assembly votes, which were English pictures, are now translated.
## What's new in 0.12
- HD interface: frames, lettering, numbers and icons redrawn by AI.
- 83 large character portraits, the ones in dialogues, are now HD too.
- HD images now also show in "Pixel perfect". Before, only in the HD option.
- Heavy maps are lighter on the processor.
## What's new in 0.11
- Fixed: saving over an existing save could fail, and the game would not open afterwards. The new save is recovered by itself.
## What's new in 0.10
- 3D maps take less processor time: the base drops below 60 fps less often.
## What's new in 0.9
- F1 > Video: resolution, internal resolution, upscaler, screen shape, HDR and V-Sync change when the menu closes. No need to leave the game.
- Turning V-Sync off now works. The option had no effect before.
- Restarting from the menu (after changing the language) no longer leaves two copies of the game open.
- Extra frames: text boxes no longer blink when they change size.
- Launcher: What's new page and a notice when a new version is out. It opens in English until you pick a language.
## What's new in 0.8
- Extra frames (smooth) for 120, 144, 180 and 240 Hz monitors. The game itself still runs at 60.
## What's new in 0.7
- Glass launcher and F1 menu, cheats, 367 HD portraits, ultrawide and game speed.
- Fixed the black screen that could follow a skipped scene.
# 日本語
## 1.9.0の新機能
- **すべてのバージョンで、移植版の設定がゲーム内のメニューに：** タイトルかメニューの「Settings」を開き、L1とR1でページを切り替えます。これまでは欧州版3.00だけでしたが、欧州版1.00と北米版1.00・2.30でも使えます（F1パネルの代わりです）。
- **暗号化されたISO：** ディスクのキー（`.dkey`または`.key`）があれば、暗号化されたISOを開けます。キーをISOの隣に置くか、一緒にドラッグするか、求められたときに選択してください。キーは読み取るだけで、コピーもログへの記録もしません。
- **`EBOOT.elf`は不要になりました：** 公式のRPCS3をダウンロードして、ディスクから`EBOOT.elf`と`NisGraphics.spu.elf`を作成します。使用後は削除されます。すでにお持ちのファイルもそのまま使えます。
- `EBOOT.BIN`だけの展開済みゲームフォルダーにも対応しました。
- **RecompLauncher：** ウィンドウを開かない準備、ゲームを直接起動するプレイボタン、ゲームページの27項目の設定、セーブとトロフィーのバックアップとクラウドに対応しました。
- RecompLauncherですでに遊んでいた方へ：セーブの場所は`recompdata`になりました。以前のセーブを使うには、`dados`の`hdd0`、`hdd0-300`、`gamedata`を`recompdata`にコピーしてください。何も削除されません。
- **新しいホーム画面：** ゲームの画像と、このバージョンの新機能を表示します。パネルをクリックするとすべて見られます。
- **キャラクターの色がおかしい、一部が欠ける問題：** ゲームが絵を切り替えた後も、古い画像がビデオカードに残る場合がある問題を修正しました。
- **Vitaテクスチャパック：** キャラクターが消えたり、色がおかしくなることがある不具合を修正しました。
- **1.00のトロフィー：** 全51個を画像付きで表示し、獲得時に通知します。1.00のディスクにはトロフィー機能がないため、判定できるのはダメージ3種と10時間プレイの4個だけです。残りは更新版2.30または3.00が必要です。
- **元のトロフィー画像：** お持ちの更新版の「TROPDIR」フォルダーを「atualizacao」フォルダーにコピーしてください。ない場合は、この移植版の絵を使います。
- **キャラクターのテクスチャ欠けやちらつき:** 1フレームに使えるテクスチャは96枚までで、それを超えた分はテクスチャなしで描かれていました。512枚に増やしました。読み込み中の画像をゲームが書き換えることもありましたが、読み終わるまで待つようにしました。
- **Vitaパックの切り替わりが見えないように:** キャラクターの画像を、表示する前にビデオカードへ送ります。明るさや色合いが変わったキャラクターも、パックの画像のままです。
- **動作:** フレーム補間がオフのときも60フレームを保てるよう、時計をより正確にしました。マップに入るときの引っかかりも減らしました。
- 動作を軽量化：CPU使用率を下げ、マップ読込時の引っかかりを減らしました。拠点のちらつきも修正しました。
- 垂直同期に **G-Sync / FreeSync** を追加しました。
- 画面のボタン表示が、接続中のコントローラー（PlayStation / Xbox）に合わせて変わります。
- 起動画面：`dados\loading.jpg` に好きな画像を置くと、読込中に表示されます。
- 新しいアイコン。トロフィーはゲーム本来の色で表示されます。
- セーブの安全性を向上：上書き確認で選択中のボタンが分かりやすくなり、ZIP読込は正しい名前で取り込み、除外したものを知らせます。バックアップの失敗も通知します。
- ゲームが異常終了した場合、メッセージを表示し、原因を `dados\logs` に残します。
- `;` や各国の文字を含むフォルダーからも起動できます。
- ブラジルポルトガル語：米国版2.30にしかない文章を翻訳しました。

## 1.8.1の新機能
- 「準備する」が「FSR header drift: ffx_a.h」エラーで止まる問題を修正しました。

## 1.8.0の新機能
- **戦闘カメラ:** **設定 > 操作 > 戦闘カメラ** で **ゲーム標準**・**ズームを維持**・**ズームと角度** を選択可能。前回の戦闘終了時の状態を次の戦闘へ引き継ぎます。
- セーブタブ（またはランチャーへのドラッグ＆ドロップ）から、セーブデータの `.zip` 読込・書出に対応。
- サブフォルダー内のセーブに対応し、`__MACOSX/` を除外。読込前に自動バックアップを取り、**統合**（ZIP内のスロットのみ）か**すべて置換**かを選択できます。

## 1.7.0の新機能
- 移植版の設定がゲーム内のメニューになりました。タイトルかメニューの「Options」を開き、L1とR1でページを切り替えます。ゲーム、映像、フィルター、操作、キー、トロフィー、チート、キャラクター。コントローラー、キーボード、マウスに対応。（欧州版3.00以外ではゲームの上にパネルが開きます。）
- トロフィーページ：51個のトロフィーをアイコン付きで表示し、獲得日とプラチナまでの進み具合がわかります。3.00（米国版は2.30）のアップデートが必要です。
- VitaのHDパック：背景、マップ、画面にも対応し、キャラクターも増えました。別の色違いの絵が表示される問題も修正しました。導入済みの方は「その他」からもう一度追加してください。
- マウスの使用中はメニューの指カーソルが消えます。
- FPS表示を一新し、文字の多い画面も軽くなりました。

## 1.6.0の新機能
- マウスでカメラを回せます。右ボタンか中ボタンを押したまま左右にドラッグ、上下でズームが変わります。感度はF1 > システムで変更できます。
- WASD＋スペースの配置をワンクリックで設定できます（F1 > キー、または操作ページ）。WASDで移動、スペースで決定、QとEでカメラ、Cでズーム、Rでメニュー、Xで戻る。矢印キーも使え、早送りはCtrlになります。
- マウスの手のカーソルが上を指すようになり、クリックで沈みます。メニューの選択もより速くマウスに追従します。

## 1.5.1の新機能
- マウスポインターがゲーム本来の手のカーソルになりました。どの解像度でも同じ大きさです。
- F10でいつでもマウスのオン・オフを切り替えられます。F1 > システムとビデオのページでも変更できます。

## 1.5.0の新機能
- 本格的なマウス操作：メニューは指してクリック、マップではマスやキャラをクリック、拠点では移動と会話もできます。右ボタンは戻る（拠点ではメニュー）、中ボタンは△、ホイールはリストのスクロールまたはマップの回転です。F1 > システム、またはビデオページでオフにできます。
- Vita3Kのスプライトパック：「その他」で、ダウンロード済みのディスガイア3 Return（PCSB00098）用テクスチャパックの.zipか.rarを選ぶと、キャラ・モンスター・武器がその絵になります。F1 > ビデオですぐに切り替えられます。
## 1.4.0の新機能
- 北米版ディスク（BLUS30181）に対応：お手持ちのISOまたはフォルダーから1.00を準備します。チート、キャラクター編集、HD画像も使えます。
- 北米版の更新2.30にも対応（任意）：欧州版の3.00と同じく、開いた状態のファイルを「atualizacao」フォルダーに置いてください。
- ポルトガル語（ブラジル）翻訳が北米版でも使えます。
## 1.3.0の新機能
- 欧州版の更新3.00に対応（任意）：開いた状態のファイルを「atualizacao」フォルダーに置き、「お持ちの更新3.00を適用」を押してください。トロフィー、修正、新しいマップが追加されます。いつでも1.00に戻せます。
- セーブデータはバージョンごとに別々です。3.00の初回起動時に、今のセーブをコピーします。
- ポルトガル語で作成したセーブの表示が文字化けする問題を修正しました。
## 1.2.0の新機能
- 顔グラフィック、立ち絵、UIのHD化（任意）：「準備する」の前にオプションを選ぶか、「その他」から作成できます。お手持ちのディスクからこのPC上で作成します。45MBのダウンロードとVulkan対応GPUが必要です。
- PORTフォルダーを移動した後にゲームを更新すると失敗する問題を修正しました。
## 1.1.0の新機能
- ランチャーがゲームを自動で準備します：コンパイラをダウンロードし、ディスクのコードを変換して、このPC上でコンパイルします。中断しても続きから再開します。
- ディスクのISOに対応：ランチャーの隣に置く、選択する、またはウィンドウにドラッグすると、自動で展開します。
- 新しいバージョンが出たときも、変更分だけを同じ方法で更新します。
## 1.0.0の新機能
- 最初の安定版です。
- 120Hz以上のモニターで垂直同期を切ると、約42fpsまで落ちてゲームが遅くなることがある問題を修正しました。
- 新規インストールは設定済みです：1080pフルスクリーン、ドット表示、軽いシャープとスキャンライン、FPS表示、ゲームは英語。すでに使っている場合、設定はそのままです。
## 0.13の新機能
- ポルトガル語のみ：章のナレーション、冒頭の漫画、章タイトル、議会の投票など、英語の画像だった文字を翻訳しました。
## 0.12の新機能
- インターフェースのHD化：枠、文字、数字、アイコンをAIで描き直しました。
- 会話で表示される大きな立ち絵83枚もHDになりました。
- HD画像がドット表示のモードでも使われます。以前はHD設定のみでした。
- 重いマップでのCPU負荷を減らしました。
## 0.11の新機能
- 上書きセーブに失敗し、その後ゲームが起動しなくなる問題を修正しました。新しいセーブは自動で復旧します。
## 0.10の新機能
- 3DマップのCPU負荷を軽減。拠点で60 fpsを下回りにくくなりました。
## 0.9の新機能
- F1 > 映像：解像度、内部解像度、アップスケーラー、画面比率、HDR、垂直同期が、メニューを閉じると反映されます。ゲームの終了は不要です。
- 垂直同期のオフが正しく効くようになりました。
- 言語変更後の再起動で、ゲームが二重に起動しなくなりました。
- フレーム補間：テキスト枠の大きさが変わるときのちらつきを修正しました。
- ランチャー：新着情報ページと新バージョンのお知らせを追加しました。
## 0.8の新機能
- 120・144・180・240 Hzモニター向けのフレーム補間。ゲーム自体は60 fpsのままです。
## 0.7の新機能
- ガラス調のランチャーとF1メニュー、チート、HD顔グラフィック367枚、ウルトラワイド、ゲーム速度。
- シーンをスキップした後に画面が真っ暗になる問題を修正しました。
# Español
## Novedades de la 1.9.0
- **Las opciones del port dentro del juego, en todas las versiones:** abre "Settings" en el título o en el menú y cambia de página con L1 y R1. Antes solo las tenía la europea 3.00; ahora también la europea 1.00 y las americanas 1.00 y 2.30, en lugar del panel de F1.
- **ISO cifrada:** el launcher abre la ISO cifrada de tu disco con su clave (`.dkey` o `.key`). Deja la clave junto a la ISO, arrastra las dos a la vez o elígela cuando la pida. La clave solo se lee: no se copia ni aparece en los registros.
- **Ya no hace falta el `EBOOT.elf`:** el launcher crea `EBOOT.elf` y `NisGraphics.spu.elf` a partir de tu disco con el RPCS3 oficial, que descarga y luego borra. Si ya tienes los dos archivos, los tuyos siguen sirviendo.
- También acepta la carpeta del juego ya extraída, solo con el `EBOOT.BIN`.
- **RecompLauncher:** preparación sin abrir ventana, botón Jugar directo al juego, 27 opciones en la página del juego, y copias de seguridad y nube para partidas y trofeos.
- Si ya jugabas con RecompLauncher: las partidas ahora están en `recompdata`. Para traer las antiguas, copia `hdd0`, `hdd0-300` y `gamedata` de `dados` a `recompdata`. No se borra nada.
- **Nueva pantalla de inicio:** con una imagen del juego y las novedades de la versión. Haz clic en el panel para verlas todas.
- **Personajes con colores erróneos o partes que faltan:** corregido un caso en que la tarjeta gráfica conservaba la imagen antigua después de que el juego cambiara los dibujos.
- **Pack de texturas de Vita:** corregido un error que podía hacer desaparecer personajes o mostrarlos con colores extraños.
- **Trofeos en la 1.00:** la lista de los 51 aparece con imagen y un aviso al ganarlos. El disco 1.00 no tiene trofeos, así que ahí el port solo reconoce 4: los tres de daño y el de 10 horas de juego. Los demás necesitan tu actualización 2.30 o 3.00.
- **Imágenes originales de los trofeos:** copia la carpeta "TROPDIR" de tu actualización en la carpeta "atualizacao". Sin ella, el port usa dibujos propios.
- **Personajes sin textura o que parpadean:** el port solo tenía sitio para 96 texturas por fotograma, y lo que pasaba de ahí salía sin textura. Ahora son 512. El juego también podía cambiar un dibujo mientras aún se estaba leyendo; ahora espera.
- **Pack de Vita sin cambios a la vista:** las imágenes de los personajes van a la tarjeta gráfica antes de aparecer. El personaje que se aclara, se oscurece o cambia de tono conserva la imagen del pack.
- **Rendimiento:** un reloj más preciso para mantener los 60 fotogramas del juego sin los fotogramas extra, y menos parones al entrar en los mapas.
- Más ligero: menos uso del procesador y tirones más pequeños al cargar mapas. La base ya no parpadea.
- V-Sync tiene la nueva opción **G-Sync / FreeSync**, para monitores que siguen al juego.
- Los botones en pantalla siguen al mando conectado: PlayStation o Xbox.
- Pantalla de apertura: pon una imagen tuya en `dados\loading.jpg` y aparecerá mientras carga el juego.
- Icono nuevo y trofeos con los colores del juego.
- Partidas más seguras: la ventana de sobrescribir deja claro qué botón está elegido, el ZIP importa con el nombre correcto y avisa de lo que quedó fuera, y una copia de seguridad fallida ya no pasa desapercibida.
- Si el juego se cierra por un error, aparece un aviso y el motivo queda en `dados\logs`.
- El juego abre desde carpetas con `;`, acentos o letras de otros idiomas.
- Portugués de Brasil: traducidos los textos que solo existen en la 2.30 americana.

## Novedades de la 1.8.1
- Corregido: PREPARAR se detenía con el error "FSR header drift: ffx_a.h".

## Novedades de la 1.8.0
- **Cámara en batalla:** en **Ajustes > Controles > Cámara en batalla**, elige **Del juego**, **Mantener zoom** o **Zoom y ángulo** para empezar cada batalla como dejaste la última. Se conserva al cerrar el juego.
- Importación y exportación de partidas en `.zip` desde la pestaña Partidas (o arrastrando el `.zip` al launcher).
- Acepta partidas en subcarpetas, ignora `__MACOSX/`, crea copia automática antes de importar y pregunta si quieres **Combinar** (solo los espacios del ZIP) o **Reemplazar todo**.

## Novedades de la 1.7.0
- Las opciones del port ahora son parte del propio juego: abre "Options" en el título o en el menú y cambia de página con L1 y R1. Juego, Vídeo, Filtros, Controles, Teclas, Trofeos, Trucos y Personajes, con mando, teclado o ratón. (En las versiones distintas de la europea 3.00 se abre un panel sobre el juego.)
- Página de trofeos: los 51, con los iconos del juego, la fecha de cada uno y cuánto falta para el platino. Necesita la actualización 3.00 (o 2.30 americana).
- Pack HD de Vita: ahora también escenarios, fondos y pantallas, y más personajes. Corregidas las figuras que salían con los colores de otra variante. Si ya tenías el pack, añádelo otra vez en Extras.
- Al usar el ratón, el dedo fijo de los menús desaparece.
- Contador de FPS nuevo, y las pantallas con mucho texto van más ligeras.

## Novedades de la 1.6.0
- Gira la cámara con el ratón: mantén el botón derecho o el central y arrastra hacia los lados. Hacia arriba o abajo cambia el zoom. La sensibilidad está en F1 > Sistema.
- Teclado WASD + Espacio con un clic, en F1 > Teclas o en la página Controles: WASD camina, Espacio confirma, Q y E giran la cámara, C cambia el zoom, R abre el menú y X vuelve. Las flechas siguen funcionando, y acelerar pasa a Ctrl.
- La manita del ratón ahora apunta hacia arriba y baja al hacer clic, y la selección de los menús sigue al ratón más rápido.

## Novedades de la 1.5.1
- El puntero del ratón ahora es la manita del propio juego, del mismo tamaño en cualquier resolución.
- F10 apaga y enciende el ratón en cualquier momento. También sigue en F1 > Sistema y en la página Vídeo.

## Novedades de la 1.5.0
- Ratón de verdad en todo el juego: apunta y haz clic en los menús, haz clic en una casilla o un personaje del mapa, camina y habla en la base. El botón derecho vuelve (en la base, abre el menú), el central es Triángulo y la rueda recorre las listas o gira el mapa. Desactívalo en F1 > Sistema o en la página Vídeo.
- Pack de sprites de Vita3K: en Extras, elige el .zip o .rar del pack de texturas de Disgaea 3: Absence of Detention (PCSB00098) que descargaste. Personajes, monstruos y armas pasan a usar sus dibujos. Se activa y desactiva en F1 > Vídeo, al momento.
## Novedades de la 1.4.0
- Disco americano (BLUS30181): el launcher prepara la versión 1.00 a partir de tu ISO o carpeta, con trucos, editor de personajes e imágenes en HD.
- Actualización americana 2.30, opcional, igual que la 3.00 europea: pon la tuya, con los archivos ya abiertos, en la carpeta "atualizacao".
- La traducción al portugués de Brasil también funciona en la americana.
## Novedades de la 1.3.0
- Actualización europea 3.00, opcional: pon la tuya, con los archivos ya abiertos, en la carpeta "atualizacao" y pulsa "Instalar tu actualización 3.00". Trae trofeos, correcciones y mapas nuevos. Puedes volver a la 1.00 cuando quieras.
- Cada versión tiene sus propias partidas. La primera vez, la 3.00 empieza con una copia de las tuyas.
- Launcher: la tarjeta de la partida mostraba letras raras en partidas hechas en portugués. Corregido.
## Novedades de la 1.2.0
- Retratos, bustos e interfaz en HD, si los quieres: marca la opción antes de PREPARAR o usa Extras > Retratos e interfaz en HD. Se crean en tu PC, desde tu disco. Descarga 45 MB y requiere una tarjeta con Vulkan.
- Corregido: actualizar el juego después de mover la carpeta PORT fallaba.
## Novedades de la 1.1.0
- El launcher prepara el juego por sí solo: descarga el compilador, convierte el código de tu disco y lo compila en este PC. Puedes detenerlo y continúa donde quedó.
- Acepta la ISO de tu disco: ponla junto al launcher, elígela o arrástrala a la ventana. El juego se extrae solo.
- Cuando salga una versión nueva, actualiza el juego igual, solo con lo que cambió.
## Novedades de la 1.0.0
- Primera versión estable.
- Sin V-Sync en monitores de 120 Hz o más, el juego podía bajar a unos 42 fps e ir lento. Corregido.
- Una instalación nueva ya viene configurada: pantalla completa a 1080p, Píxel perfecto, nitidez y scanlines suaves, contador de FPS y el juego en inglés. Quien ya tiene el port conserva sus opciones.
## Novedades de la 0.13
- Solo en portugués: la narración de los capítulos, el cómic inicial, los títulos y los votos de la Asamblea, que eran imágenes en inglés, ya están traducidos.
## Novedades de la 0.12
- Interfaz en HD: marcos, letras, números e iconos redibujados por IA.
- 83 retratos grandes de los personajes, los de los diálogos, también en HD.
- Las imágenes en HD ahora aparecen también en "Píxel perfecto". Antes, solo en la opción HD.
- Los mapas pesados exigen menos al procesador.
## Novedades de la 0.11
- Corregido: guardar sobre una partida podía fallar y el juego ya no abría. La partida nueva se recupera sola.
## Novedades de la 0.10
- Los mapas 3D exigen menos al procesador: la base baja menos de 60 fps.
## Novedades de la 0.9
- F1 > Vídeo: la resolución, la resolución interna, el escalador, el formato de pantalla, el HDR y el V-Sync cambian al cerrar el menú. Ya no hace falta salir del juego.
- Desactivar el V-Sync ahora funciona. Antes la opción no tenía efecto.
- Reiniciar desde el menú (al cambiar el idioma) ya no deja dos copias del juego abiertas.
- Fotogramas extra: los cuadros de texto ya no parpadean al cambiar de tamaño.
- Launcher: página de novedades y aviso de versión nueva. Se abre en inglés hasta que elijas un idioma.
## Novedades de la 0.8
- Fotogramas extra (fluidez) para monitores de 120, 144, 180 y 240 Hz. El juego sigue a 60.
## Novedades de la 0.7
- Launcher y menú F1 de cristal, trucos, 367 retratos HD, ultrapanorámico y velocidad del juego.
- Corregida la pantalla negra que podía aparecer tras saltar una escena.
