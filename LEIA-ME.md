# Disgaea 3 (BLES00452 e BLUS30181) - port nativo para Windows - versao 1.9.0

## Primeira vez (pacote do GitHub)
1. Use a ISO ou a pasta `PS3_GAME` da sua copia do jogo, europeia (BLES00452 1.00) ou americana (BLUS30181 1.00). O launcher reconhece sozinho qual e:
   - ISO: ponha ao lado do launcher, ou escolha/arraste para a janela. Ele extrai o jogo para `PORT\PS3_GAME` (cerca de 3 GB). Depois a ISO nao e mais usada.
   - Pasta: ponha esta pasta `PORT` ao lado de `PS3_GAME`.
   ISO cifrada tambem serve, com a chave do seu disco (`.dkey` ou `.key`): deixe a chave ao lado da ISO, arraste as duas juntas ou escolha quando o launcher pedir. O projeto nao fornece chaves.
   O `EBOOT.elf` e o `NisGraphics.spu.elf` sao criados a partir do seu disco com o RPCS3 oficial, que o launcher baixa (39 MB) e apaga em seguida. Se voce ja tem os dois, deixe em `PS3_GAME\USRDIR` ou ao lado da ISO, e ele nao baixa o RPCS3.
   Se essa etapa falhar, instale o Microsoft Visual C++ 2015-2022 (x64), que o RPCS3 usa, e tente de novo.
2. Abra `Disgaea3.exe` e clique em PREPARAR. Precisa de internet (cerca de 340 MB) e 5 GB livres durante o processo (8 GB com a ISO); no fim ficam cerca de 1 GB na pasta `preparo`.
3. Quando terminar, o botao vira JOGAR.
Pode cancelar ou fechar: na proxima vez continua de onde parou. Se falhar, o motivo esta em `dados\logs\preparo-*.log`.

## Pelo RecompLauncher
O [RecompLauncher](https://recomplauncher.com) prepara e abre o jogo sem mostrar este launcher: escolha a ISO (ou a pasta) e, se ela for cifrada, a chave.
- As opcoes do jogo ficam na pagina dele. Valem na proxima vez que o jogo abrir.
- Saves das duas versoes e trofeus entram no backup e na nuvem do RecompLauncher. As opcoes nao, porque mudam de um PC para outro.
- La, tudo fica em `recompdata` em vez de `dados`. Se voce ja jogava por ele antes da 1.9.0, copie as pastas `hdd0`, `hdd0-300` e `gamedata` de `dados` para `recompdata`.
- Trocar de disco (europeu ou americano) guarda o outro em `PS3_GAME-BLES00452` ou `PS3_GAME-BLUS30181`. Nada e apagado.

## Jogar
Abra `Disgaea3.exe` (launcher) e clique em JOGAR. `Disgaea3Recomp.exe` continua abrindo direto.
Se a pasta mudar de lugar, abra o launcher uma vez: ele corrige os caminhos.

- "Opcoes" (Settings), no titulo ou no menu: o proprio jogo desenha as paginas do port (Jogo, Video, Filtros, Controles, Teclas, Trofeus,
  Cheats e Personagens; L1 e R1 trocam de pagina). Vale nas quatro versoes. F1, Esc ou Start+Select voltam. Onde este texto diz "F1 >", e nessas paginas.
- Mouse: aponta e clica nos menus; no mapa, clique leva o cursor ate a casa ou o personagem e um segundo clique confirma; na base, segure
  para andar, clique num lugar para ir ate la ou num personagem para conversar. Direito = voltar (na base, menu), meio = triangulo,
  laterais = quadrado e R2, roda = rolar listas ou girar o mapa. Os botoes desenhados na tela tambem sao clicaveis. O ponteiro e a maozinha do jogo.
  Camera: segure o direito ou o meio e arraste. Para os lados gira um quarto de volta, para cima ou para baixo muda o zoom. A sensibilidade
  fica em F1 > Sistema. Quanto o mouse pode andar e ainda ser um clique: `camdead` em `dados\settings.ini` (padrao 24).
  F10 desliga e liga o mouse a qualquer momento (tambem em F1 > Sistema e no launcher, pagina Video).
- WASD + Espaco: em F1 > Teclas, "Usar WASD + Espaco" (ou no launcher, pagina Controles). WASD anda, Espaco confirma, X volta, R menu, F quadrado,
  Q e E giram a camera, C zoom, V = R2, Ctrl acelera. As setas continuam valendo.
- Segurar Espaco (Ctrl no esquema WASD): acelera o jogo (x3). A tecla muda em F1 > Teclas ou no launcher.
- Registros de cada partida: `dados\logs`. Saves e opcoes: `dados`.
- Se o jogo cair, um aviso aparece e o motivo fica em `dados\logs`: no fim do registro da partida e em `queda-*.dmp` (os 3 mais novos).
- Video de abertura: vem pulado. Para ligar, troque `env.D3_MOVIE_SKIP=1` por `0` no `Disgaea3.ini`.

## Atualizacao do jogo (opcional)
O jogo roda na versao 1.00 do disco. Se voce tem a atualizacao do seu disco, 3.00 na europeia ou 2.30 na americana, o launcher monta essa versao:
1. Ponha a pasta da sua atualizacao em `PORT\atualizacao`. Precisa ter, ja abertos: `EBOOT.elf`, `PARAM.SFO`, `START_en`, `ANM_en`, `BG_en` e `BU` (na americana, `START`, `ANM`, `BG` e `BU`; comecam com `NISPACK`; se comecarem com `NPD`, ainda estao protegidos), mais `SndPak_3` a `SndPak_10`. O launcher nao abre arquivos protegidos.
2. Clique em "Instalar a sua atualizacao". Compila de novo, entao demora como na primeira vez.
- Saves: os da atualizacao ficam em `dados\hdd0-300` e nao abrem na 1.00. Os da 1.00 continuam em `dados\hdd0`; a atualizacao comeca com uma copia deles.
- Para voltar: tire a pasta de `atualizacao` e clique em "Voltar para a versao 1.00".
- Em portugues, as falas que so existem na atualizacao (cerca de 4.700, a maior parte de conteudo extra) ainda aparecem no idioma original. Na 2.30, alguns menus novos tambem.
- DLC ainda nao e suportada.

## Imagens em HD (opcional)
Retratos, bustos e interface ampliados por IA. Nao vem no pacote, porque derivam da arte do jogo: sao criados no seu PC, a partir do seu disco.
- Marque "Incluir imagens em HD" antes de PREPARAR, ou clique depois em Extras > Retratos e interface em HD.
- Baixa o Real-ESRGAN (45 MB) e usa a placa de video, que precisa ter Vulkan. O tempo depende da placa. Pode cancelar: continua de onde parou.
- O resultado sao tres arquivos em `texturas`. Aparecem em "Pixel perfeito" e "HD" (F1 > Video). Para tirar, escolha "Original" ou apague os arquivos.
- Se ja tem esses arquivos de outra instalacao, copie a pasta `texturas`: o que existe nao e refeito.

## Pack HD do Vita, feito para o Vita3K (opcional)
O launcher aceita o pack de texturas feito para Disgaea 3: Absence of Detention (PCSB00098) no Vita3K. O pack e de quem o fez e nao vem
com o port: baixe o seu e, em Extras > Pack HD do Vita, escolha o .zip ou .rar (ou arraste para a janela). Ele junta cerca de
1.300 imagens de personagens, monstros, armas, cenarios, fundos e telas em texturas/vita.d3p. Liga e desliga em Opcoes > Video. Para tirar de vez, apague esse arquivo.
O que a versao de PS3 nao tem, ou tem com outro recorte ou outra cor, fica de fora.

## Versao americana
- Funciona como a europeia: preparacao, F1, cheats, editor, imagens HD e traducao. Cada regiao tem os proprios saves.
- Em portugues: as letras acentuadas sao desenhadas pelo port, porque a fonte americana nao tem. Os menus ficam dentro do `EBOOT.elf` e sao trocados na memoria; o arquivo nao muda. Alguns foram abreviados para caber.
- O carimbo "Denied" da Assembleia continua em ingles: a versao em portugues usa uma animacao que so existe no disco europeu.
- Com o portugues ligado, as letras dos textos nao entram nas imagens HD.

## Mudancas
1.9.0
- ISO cifrada com a chave do disco, `EBOOT.elf` criado a partir do disco e suporte ao RecompLauncher (preparacao, opcoes, backup e nuvem dos saves).
- As paginas do port na tela de opcoes do jogo valem tambem na europeia 1.00 e nas americanas 1.00 e 2.30, no lugar do painel do F1. A tela foi executada em teste com o codigo dela nas quatro versoes; falta ver no jogo aberto nas tres novas.
- Tela inicial do launcher com imagem e as novidades da versao.
- Texturas: folhas e paletas sao conferidas inteiras, e antes da copia (`d3/graphics/texture_watch.h`). Antes, uma troca podia passar despercebida e o personagem sair com cores erradas ou pedacos faltando. Falta confirmar no jogo.
- Pack do Vita: personagens que podiam sumir ou sair com cores estranhas. Desenhos seguidos dividem as mesmas constantes, e a marca "ja e uma figura pronta" de um valia para os vizinhos que nao tinham figura no pack (`d3/graphics/fast_adapter.inc`). Falta confirmar no jogo.
- Texturas por quadro: de 96 para 512. O que passava do limite era desenhado sem textura, e os descritores das vagas a partir da 32 caiam sobre os dos primeiros desenhos. Conferido em simulacao (140 texturas por quadro: 31% dos desenhos sem textura antes, nenhum agora). Falta confirmar no jogo.
- O jogo so e liberado para o quadro seguinte depois que o renderizador leu as folhas e paletas dele. Antes podia escrever por cima no meio da leitura.
- Pack do Vita: ate 4 nucleos abrem as imagens, e elas vao para a placa antes de serem usadas (placa com 10 GB ou mais: o pack inteiro, ate 4 GB; as outras: um sexto da memoria). Folha conhecida em paleta mais clara, escura ou tingida usa a mesma imagem, recolorida.
- Tempo no Windows (`d3/d3_tempo.inc`, `d3/graphics/adapt_pacing.py`): pausas do jogo e espera do quadro com o temporizador de alta resolucao. Sem quadros extras, os registros mostravam 52 a 56 fps mesmo com 42 desenhos. `D3_TEMPO_ANTIGO=1` volta ao de antes, para comparar. Falta medir no jogo.
- Imagens trocadas so saem da memoria da placa quatro quadros depois do ultimo uso; um contador repetido soltava antes, o que podia derrubar o jogo em placa lenta.
- Pack do Vita: o personagem que so apareceu escurecido, claro ou tingido tambem recebe a imagem. `[pack] sem imagem` no registro diz qual folha e paleta nao tem figura.
- Registro: `[TRAVADA]` diz onde foi o tempo de cada quadro acima de 34 ms; a segunda linha `[FPS]` conta quadros perdidos (`jogo` ou `tela`), texturas por quadro e sprites com e sem imagem do pack.
- Trofeus nos discos 1.00: lista dos 51 com imagem e aviso. O disco nao tem codigo de trofeus; o port reconhece 4 pela memoria (dano acima de 1 milhao, 100 milhoes e 10 bilhoes, e 10 horas de jogo sem fechar). O dano e contado pela vida que o inimigo perde: o que passa da vida que restava nao conta. Os outros 47, e a platina, so com a atualizacao 2.30 / 3.00. Ficam em `gamedata/trophies/D3-DISCO-100.json`, separados dos da atualizacao. Falta confirmar no jogo.
- Imagens e nomes originais dos trofeus na 1.00: copie a pasta `TROPDIR` da sua atualizacao para `atualizacao`. So ela nao muda a versao do jogo.

1.4.0
- Disco americano (BLUS30181 1.00) e atualizacao americana 2.30, com traducao, cheats, editor e imagens HD.
- O que muda entre as quatro versoes fica em `d3/src/d3_versoes.h`.
- Preparacao: o codigo gerado que nao mudou nao e mais compilado de novo.

1.3.0
- Versao 3.00 (atualizacao europeia) pelo launcher, com cheats, editor, traducao e imagens HD. As duas versoes tem saves separados.
- O gerador de codigo reconhece as duas versoes pelo executavel; os arquivos com funcoes gigantes sao escolhidos pelo conteudo.
- Launcher: textos dos saves em Shift-JIS, e personagens contados certo.

1.2.0
- Imagens em HD como opcao, criadas no PC de cada pessoa.
- Corrigido: atualizar o jogo depois de mudar a pasta PORT de lugar falhava ao configurar. Agora recompila do zero sozinho.

1.1.0
- O launcher prepara o jogo: baixa o llvm-mingw, o CMake e o Ninja (versoes fixas, conferidas por SHA-256), aplica as alteracoes no ps3recomp, converte o codigo do seu disco e compila. Nada do jogo e baixado nem enviado.
- Aceita a ISO do disco: acha sozinho, escolhe ou arrasta, e extrai a pasta PS3_GAME.
- Atualizacao: com um pacote novo por cima, aparece "Atualizar o jogo", que compila so o que mudou.
- As imagens da traducao (narracao, quadrinhos e titulos) sao desenhadas no seu PC, a partir do seu disco.

1.0.0
- Corrigido: em monitores acima de 60 Hz, uma engasgada fazia os quadros extras segurarem o proprio jogo. Sem V-Sync ele podia ficar preso em ~42 fps, em camera lenta. O calculo agora usa sempre os 60 do jogo e encurta a espera quando o quadro e pesado.
- Instalacao nova ja vem configurada (`d3/padroes.h`): jogo e launcher em ingles, tela cheia, saida 1920x1080, V-Sync desligado, quadros extras na taxa do monitor, Pixel perfeito, nitidez e scanlines no nivel 1, contador de FPS, icones PlayStation. Quem ja tem `dados\settings.ini` mantem as proprias opcoes.
- "Restaurar" no F1 volta para esses mesmos valores.
- Corrigido: a pagina Novidades do launcher estava parada na 0.9.

0.13
- Traduzidos os textos que eram imagens: narracao entre os capitulos (~200 linhas), quadrinhos da abertura, titulos dos 8 capitulos e votos da Assembleia ("Sim", "Nao", "Aprovado", "Veto!").
- Ficam em `traducao\ptbr_imagens.d3i`, so com as diferencas. Entram na hora da leitura; os arquivos do disco nao mudam. Sem esse arquivo, ou com outro idioma, aparecem em ingles.

0.12
- Interface em HD: 29 folhas (molduras, letras, numeros, icones, status) refeitas por IA, em `texturas\hud.d3p`.
- 83 bustos grandes dos dialogos em HD, em `texturas\bustos.d3p`.
- As imagens HD agora valem tambem em "Pixel perfeito". Antes so apareciam na opcao HD. "Original" continua sem nenhuma troca.
- As imagens HD sao lidas do disco em segundo plano, sem segurar o jogo.
- Leitura dos comandos de desenho ~20% mais rapida (de ~22 para ~17,5 ms na maquina de teste, 2286 desenhos por quadro).
- Ficam como no original: o balao dos dialogos e os bonecos em pixel (usam paleta), e a folha de botoes quando os icones sao de Xbox.

0.11
- Corrigido: salvar por cima de um save existente podia falhar com o launcher aberto, e o jogo nao abria mais. O launcher nao segura mais a miniatura do save.
- Um save que ficou pela metade na troca e instalado sozinho na proxima abertura. Se outro programa estiver usando o arquivo, o jogo abre assim mesmo e tenta de novo depois.

0.10
- Menos trabalho para o processador nos mapas 3D. O codigo do jogo acessa a memoria direto, os blocos do mapa dividem as mesmas constantes, e uma copia inutil da tela a cada quadro saiu.
- O jogo comeca a calcular o proximo quadro enquanto a placa desenha o atual.
- Registro: a linha `[FPS]` mostra onde vai o tempo (`passes`, `comandos`, `espera`).

0.9
- F1 > Video: resolucao de saida, resolucao interna, upscaler, formato da tela, HDR e V-Sync mudam ao fechar o menu, sem sair do jogo.
- Corrigido: "Reiniciar agora" podia deixar duas copias do jogo abertas, uma delas parada, que so fechava manualmente. O botao agora so aparece ao trocar o idioma.
- Corrigido: o jogo podia abrir pausado quando o Windows nao dava o foco a janela.
- Corrigido: V-Sync desligado nao tinha efeito.
- Corrigido: com quadros extras, a borda das caixas de texto piscava quando a caixa mudava de tamanho. A interface agora segue a 60.
- Launcher: pagina Novidades e aviso de versao nova. So consulta o GitHub e abre a pagina no navegador; nao baixa nem executa nada. Da para desligar em "Verificar ao abrir".
- Launcher: abre em ingles ate voce escolher outro idioma.

0.8
- Quadros extras (fluidez), para monitores acima de 60 Hz. O jogo continua a 60, e o port desenha quadros a mais entre um e outro, com a camera, os personagens e os menus no ponto certo do caminho. Nao borra textos nem contornos.
- Vem ligado na taxa do monitor. Para mudar ou desligar: launcher ou F1 > Sistema > "Quadros extras (fluidez)". Custa ate 1 quadro de atraso (16 ms).
- "Mostrar FPS" exibe os dois numeros, por exemplo `60 > 144 FPS`. No registro, a linha `[FPS]` traz `saida=`.
- Animacoes desenhadas quadro a quadro (passos, golpes) e efeitos feitos de varias pecas iguais seguem a 60. Com o jogo acelerado, os quadros extras param.

0.7
- Corrigido: a musica podia parar de repente e a cena seguinte ficava em tela preta para sempre. Era um aviso perdido entre as threads de som.
- Corrigido: textos de menu que passavam da caixa (cerca de 290 encurtados).
- Launcher novo em vidro, claro ou escuro: Inicio com o ultimo save, Video com predefinicoes, Controles com troca de teclas, Saves com backups e Extras.
- Icone novo no jogo e no launcher.
- F1 em vidro, com cheats: HP e SP infinitos, derrotar com 1 golpe, HL, multiplicador de EXP. Por personagem: nivel, mana e atributos.
- Retratos dos personagens refeitos por IA (367), em `texturas\retratos.d3p`. Aparecem com "Personagens e texturas" em HD ou Pixel perfeito. Para voltar aos originais, tire o arquivo da pasta.
- Ultrawide: o mapa ocupa a tela toda; menus, textos e ilustracoes ficam no centro. F1 > Video > "Formato da tela".
- Velocidade do jogo x1, x1.5, x2 e x3 em F1 > Sistema. Botoes Xbox ou PlayStation na tela, automatico pelo controle.

0.6
- Launcher em portugues, ingles, japones e espanhol. Funciona com mouse, teclado e controle Xbox.
- Opcoes: idioma do jogo, tela, resolucao, resolucao interna, ampliacao, personagens, filtro, V-Sync e FPS.
- Backup dos saves: automatico antes de cada partida aberta pelo launcher, quando algo mudou. Ficam os 20 mais novos em `dados\backup`. Da para restaurar pelo launcher.
- Atalho na area de trabalho, pasta dos saves e troca da pasta do jogo.
- F1 > Sistema: saiu o teste de aviso de trofeu, que era do Disgaea D2.

0.5
- F1 > Filtros > "Personagens e texturas": HD (padrao), Pixel perfeito ou Original. Troca na hora, sem reiniciar.
- HD: contorno dos personagens, icones e retratos redesenhado na resolucao da tela; cenario e interface com ampliacao bicubica.
- Pixel perfeito: pixels do PS3 nitidos, sem borrao.
- Substitui "Contorno nos personagens", que era do Disgaea D2 e nao fazia efeito aqui.

0.4
- Traducao PT-BR: historia inteira, finais, pos-jogo, conversas da base, menus e guias. Nomes de magias, armas, itens, classes e clubes ficam em ingles.
- Liga com o idioma Portugues no launcher ou no F1. Em English, o jogo fica como no disco. A troca vale ao abrir o jogo de novo.
- O disco nao e alterado: o jogo monta uma copia traduzida em `dados\traducao` na primeira abertura (57 MB).
- Se faltar `traducao\ptbr.d3t` ao lado do executavel, o jogo abre em ingles.

0.3
- Retangulos em volta de personagens e icones: corrigidos. O D3D12 agora usa o filtro e a repeticao que o jogo pede em cada textura.
- Resolucao de saida: a do monitor, enquanto nada for escolhido no F1.
- Registro vazio ou pela metade: corrigido (falta confirmar no Windows).

0.2
- Limite de desenhos por quadro: 2.048 -> 8.192. HUD e dialogos eram descartados nos mapas 3D.
- Linha `[FPS]` no registro a cada 10 segundos.

## Testado (executavel do Windows no Wine, D3D12 por software)
1.7.0 no Windows de verdade: europeia 3.00 (opcoes nativas com teclado e mouse, pack HD, janela e tela cheia, trofeu ganho pulando 100 vezes na base, com aviso e contagem). Europeia 1.00, americana 1.00 e 2.30: compiladas e abertas ate o titulo.
1.6.0: WASD, setas e Espaco na base; arrastar para girar e dar zoom na base e em batalha; ponteiro novo. O analogico direito foi conferido: o jogo nao usa.
1.5.1: ponteiro do jogo na janela, em tela cheia e no menu F1; F10 ligando e desligando.
1.5.0: mouse na americana 2.30 (menus, listas, base, conversas, mapa, enviar e mover unidades) e na europeia 3.00 (titulo e tela cheia); pack de sprites nas duas, por .zip e por pasta; atualizacao por cima da 1.4.0.
1.4.0: americana 1.00 (historia, base, batalha, cheats, gravar) e 2.30 (titulo, base, batalha, cheats, trofeus, gravar), em portugues. Preparacao pelo launcher com o disco americano.
1.0.0: instalacao nova (launcher e jogo criam as opcoes padrao, jogo em ingles). A correcao dos ~42 fps foi conferida em simulacao com os tempos do registro de um PC a 180 Hz.
0.13: abertura inteira com narracao e quadrinhos em portugues.
0.12: base, menu, Status, dialogos com busto, mapa das areas, inicio de batalha e abertura do jogo, com as imagens HD ligadas em Pixel perfeito.
0.11: recuperacao de save em quatro casos (save pendente, arquivo preso por outro programa, dois pendentes, so a copia antiga).
0.10: base igual a 0.9 pixel a pixel; cenas, carregamento e batalha; musica; quadros extras sem piscadas. Processador por quadro na base: jogo de 21 para 13 ms, comandos graficos de 27 para 21 ms (maquina de teste, bem mais lenta que um PC).
0.9: resolucao, formato (janela e tela cheia) e V-Sync trocados com o jogo aberto; reinicio com 8 cliques seguidos; base e batalha sem piscadas nas capturas quadro a quadro; Novidades com versao nova, sem publicacao e sem internet.
0.8: quadros extras na base com o personagem andando, em dialogo e em batalha com a camera em movimento.
0.7: launcher (5 paginas), menu F1, cheats em batalha (EXP x64, 1 golpe), retratos HD, ultrawide 21:9 na base, em cena e em batalha, pulo de cena repetido, musica com atraso forcado.
Antes: titulo, saves, base, dialogos, tela cheia, filtros, batalha, traducao, backup e restauracao.

## Ainda nao testado
1.5.0 no Windows de verdade: mouse, pack escolhido em .rar (depende do tar do Windows) e pack com placa de video real.
1.0.0 em monitor de 180 Hz, com e sem V-Sync.
Troca ao vivo do HDR (o ambiente de teste nao tem suporte).
Quadros extras durante golpes especiais.
HP infinito levando um golpe, velocidade x2/x3 e a tecla de acelerar, troca de teclas no launcher novo, controle e troca de pasta no launcher. fps em placa de video real, som em caixas reais, video de abertura, ultrawide em monitor real.

## Ainda em ingles
Nomes de magias, armas, itens, classes e clubes, de proposito.

## Codigo
`fonte-disgaea3.tgz`: projeto `d3`, correcoes do codigo gerado (`tools/corrigir_lift.py`) e do SDK (`sdk-disgaea3.diff`).
Traducao: `traducao/`. Base: port do Disgaea D2 1.0.56 e ps3recomp (MIT).
Nao distribua o executavel: ele contem codigo convertido do jogo. Publique so o codigo-fonte.
