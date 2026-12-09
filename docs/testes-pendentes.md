# Testes manuais pendentes

Testes que precisam de olho humano. Cada estágio acrescenta aqui os seus.
**Só o Evando marca um teste como feito** (troque ☐ por ☑ e anote a data). O Claude Code nunca marca.

## O que você precisa testar à mão — lista atual (refeita em 19/10/2026)

Refeita a partir dos seus testes de 18/10 ([relato](relato-testes-tameronline-2026-10-18.md)). O que você já testou saiu
daqui; a lista de 14/10 inteira foi para [testes-pendentes-arquivo.md](testes-pendentes-arquivo.md). As falhas que
você achou viraram trabalho no [plano da semana](plano-semana-2026-10-19.md) e voltam aqui como reteste quando forem
corrigidas.

### Novos de 26/10 (semana de arte; no editor, Play)

| Ordem | O que fazer | Esperado visual ou de controle | Status |
|---|---|---|---|
| 26-1 | **Visual da praia:** compare `Saved\Screenshots\TamerOnline_Local\Look\stylized_beach.png` com `middle_beach_3.png`; depois jogue o L_World01 e ande pela praia e pela vila | Diga qual dos dois você quer (areia e água semi-reais, ou tudo estilizado) | ☐ |
| 26-2 | **Criatura 069, Criatura 001, Criatura 003:** `PTGiveCreature 69` (ou 1, 3), solte e ande; mande o Vine Whip num selvagem | Andam de frente; as vinhas só aparecem no Vine Whip e voltam para dentro | ☐ |
| 26-3 | **Voadores:** `PTSetTrainerLevel 60`, `PTGiveCreature 17` (Criatura 017), 18 (Criatura 018), 15 (Criatura 015); solte cada um | Asas fechadas no chão (Criatura 017 ainda um pouco afastadas); Criatura 015 vibra as asas | ☐ |
| 26-4 | **Efeitos dos golpes:** Criatura 004: Scratch e Ember num selvagem; Criatura 007: Water Gun e Tackle | Garra em três riscos, bola de fogo com brasas, jato d'água com respingo; diga se estão pequenos ou fracos | ☐ |
| 26-6 | **Ilha pirata:** abra `Content/_LocalPirate/L_Pirate` no editor e dê Play | Você nasce na vila pirata; o chão de areia, as casas e o mar aparecem; criaturas pelas praias e campos fora da vila (nenhuma dentro) | ☐ |
| 26-7 | **As duas câmeras:** na ilha, aperte **V**; segure o **botão direito** e arraste; dê um clique rápido com o direito numa placa ou NPC; V de novo | V troca entre a câmera de cima e a de terceira pessoa; arrastar gira a câmera; o clique rápido ainda interage; andar segue a câmera. No controle: LT + L3 | ☐ |
| 26-8 | **Ser a criatura:** com uma criatura no time, aperte **X**; ande, ataque (1 a 4); X de novo | O treinador some e você anda e ataca como a criatura (nas duas câmeras); X traz o treinador de volta onde ela está. No controle: LT + R3 | ☐ |
| 26-9 | **Tamanho das criaturas:** solte a sua e olhe os selvagens | Todas 30 % maiores que antes; diga se ainda estão pequenas ou se passou | ☐ |
| 27-1 | **Água até o quadril:** no L_Pirate, ande da praia para dentro do mar, devagar | A água cobre as pernas e para mais ou menos no quadril; um passo além, você volta para a areia e aparece o aviso de que precisa de Surf. Diga se o ponto de parada está raso ou fundo demais | ☐ |
| 27-2 | **Criatura 129 na água:** perto do cais da vila pirata e nas pedras da praia, olhe a água por um tempo | Os cardumes são Criatura 129 (no cesto do cais também, pequenos); os peixes que pulavam saíram. Diga se o Criatura 129 nada de frente | ☐ |
| 27-3 | **Sem os corvos:** olhe o céu sobre o morro da caveira | Os corvos sem asa sumiram; as gaivotas continuam (viram Criatura 016 na próxima etapa) | ☐ |
| 27-4 | **As duas ilhas novas:** no editor, voe pela vista de cima até a ilha ao norte e a ilha ao sul do L_Pirate (no Outliner, `Pirate/Gameplay` → `Zone_PirateVillage_North` / `_South`, duplo clique leva até lá); clique com o direito no chão da vila → **Play From Here**; ande até onde ficava a caveira | Cada uma é a ilha pirata girada, com vila, criaturas e mar em volta; no lugar da caveira, uma coroa de rochedos (Norte) ou ruínas de pedra entre palmeiras (Sul). Diga o que trocar em cada uma para ficarem diferentes | ☐ |
| 27-5 | **Ilha inicial:** abra `Content/_LocalPirate/L_Pirate` e dê Play (sem criatura) | Você nasce na praça da vila inicial (ilha ao sul): laboratório com cúpula, Centro, Mart, sua casa e a do vizinho, com flores, capim e carvalhos em volta. Entre no laboratório (a porta abre, o telhado some) e fale com o professor: ele dá a primeira criatura. A mãe cura na casa; o Centro tem a enfermeira e o computador; o Mart vende | ☐ |
| 27-6 | **Criaturas novas:** saia da vila inicial; depois `Play From Here` na ilha pirata (meio) e na do Norte | Ilha inicial: Criatura 016, Criatura 013, Criatura 069, Criatura 025, Criatura 056, Criatura 035 (Criatura 133 raro). Ilha pirata: Criatura 007, Criatura 014, Criatura 015, Criatura 070, Criatura 074, Criatura 095, Criatura 111, Criatura 092, Criatura 109, Criatura 063, Criatura 081, Criatura 004, Criatura 001. Norte: Criatura 017, Criatura 018, Criatura 005, Criatura 002, Criatura 008, Criatura 026, Criatura 071, Criatura 124, Criatura 147. Diga quem ficou estranho no lugar | ☐ |
| 27-7 | **Plantas novas:** ande pelo morro atrás da vila pirata e pela vila inicial | Pinheiros, arbustos, samambaias e flores estilizados no lugar dos realistas; palmeiras verdes do pacote Kobo; diga se o capim está verde demais e o que mais trocar | ☐ |
| 27-8 | **Voar:** no L_Pirate, `PTSetTrainerLevel 60`, `PTGiveCreature 142` (Criatura 142) e aperte a tecla de montar (ou digite `PTMount`) | O Criatura 142 aparece debaixo do treinador, ele vai sentado de pernas abertas nas costas dele e voa; montar de novo desce. Diga se a altura do assento e o tamanho estão bons | ☐ |
| 27-9 | **Surf:** `PTGiveCreature 130` (Criatura 130) e entre no mar até ficar fundo | O Criatura 130 nada pela metade dentro da água e o treinador vai seco em cima dele (não mais por baixo d'água); ao voltar ao raso ele desce | ☐ |
| 27-10 | **Pássaros e moradores:** olhe o céu das três ilhas; ande pela vila pirata e pela vila da ilha Norte | Bandos de Criatura 016 (e Criatura 017, Criatura 018, Criatura 042, Criatura 142 no Norte) voando em roda no lugar das gaivotas; curandeira, vendedor e um morador em cada vila | ☐ |
| 27-11 | **criaturas novos:** ande pelas ilhas (Play From Here) | Criatura 023, Criatura 024, Criatura 039, Criatura 041, Criatura 042, Criatura 064, Criatura 065, Criatura 066, Criatura 067, Criatura 057, Criatura 079, Criatura 093, Criatura 094, Criatura 120, Criatura 123, Criatura 134, Criatura 135, Criatura 136, Criatura 142, Criatura 148, e agora com modelo Criatura 026, Criatura 035, Criatura 056, Criatura 063, Criatura 092, Criatura 095, Criatura 133, Criatura 147. Diga quem ficou estranho (tamanho, de costas, parado) | ☐ |
| 27-12 | **Mais 19 criaturas:** ande pelas ilhas (Play From Here) ou `PTSpawnCreature 149` (e 160, 181, 115, 127, 36, 40, 80, 121, 196, 197, 172, 179, 180, 158, 159, 105, 246, 169) | Criatura 149, Criatura 160, Criatura 181, Criatura 115, Criatura 127, Criatura 036, Criatura 040, Criatura 080, Criatura 121, Criatura 196, Criatura 197, Criatura 172, Criatura 179, Criatura 180, Criatura 158, Criatura 159, Criatura 105, Criatura 246, Criatura 169, de pé, andando e atacando de frente. Diga quem ficou estranho | ☐ |
| 27-13 | **Efeitos novos dos golpes:** Criatura 004/Criatura 005 com Flamethrower, Criatura 007 com Bubble, Criatura 069 com Razor Leaf, Criatura 063/Criatura 064 com Confusion, Criatura 025 com Thunderbolt, Criatura 016 com Gust | Cada golpe com o seu efeito: jato de fogo, bolhas, folhas girando, anéis rosados, raio grande, rajada de vento (17 golpes ganharam efeito próprio). Diga se algum está pequeno, forte demais ou fora do lugar | ☐ |
| 28-1 | **Mais 35 criaturas:** ande pelas três ilhas (Play From Here) | Os iniciais de Região Dois e Região Três com as evoluções (Criatura 152, Criatura 153, Criatura 252, Criatura 253, Criatura 254, Criatura 255, Criatura 256, Criatura 257, Criatura 258, Criatura 259, Criatura 260), Criatura 247, Criatura 248, Criatura 208, Criatura 212, Criatura 199, Criatura 228, Criatura 229, Criatura 280, Criatura 281, Criatura 282, Criatura 304, Criatura 305, Criatura 306, Criatura 333, Criatura 334, Criatura 349, Criatura 350, Criatura 214, Criatura 359, e de volta Criatura 068, Criatura 104, Criatura 021, Criatura 022, Criatura 074. Diga quem ficou estranho (tamanho, de costas, parado, cor) | ☐ |
| 28-2 | **Montarias novas:** `PTSetTrainerLevel 60`, `PTGiveCreature 334` (Criatura 334) e monte; depois `PTGiveCreature 350` (Criatura 350) ou `260` (Criatura 260) e entre no mar fundo | Voa sentado na Criatura 334; surfa seco em cima do Criatura 350 ou do Criatura 260 | ☐ |
| 28-3 | **Casas no chão:** na vila inicial, ande em volta de cada prédio (laboratório, Centro, Mart, as duas casas) nas duas câmeras | Nenhum prédio flutua: todos têm uma base de pedra até o chão; o laboratório é creme (não mais cinza) e os telhados têm telhas. Diga se a base de pedra aparece demais em algum lado | ☐ |
| 28-4 | **Mais 40 criaturas:** ande pelas três ilhas (Play From Here), ou `PTSpawnCreature` com 37, 83, 122, 137, 233, 167, 168, 173, 174, 211, 225, 227, 302, 303, 307-310, 315-319, 322, 323, 325, 326, 335, 336, 353, 354, 358, 361, 362, 371-376 | Criatura 037, Farfetch'd, Criatura 122, Criatura 137 e Criatura 233, Criatura 167, Criatura 168, Criatura 173, Criatura 174, Criatura 211, Criatura 225, Criatura 227, Criatura 302, Criatura 303, Criatura 307, Criatura 308, Criatura 309, Criatura 310, Criatura 315, Criatura 316, Criatura 317, Criatura 318, Criatura 319, Criatura 322, Criatura 323, Criatura 325, Criatura 326, Criatura 335, Criatura 336, Criatura 353, Criatura 354, Criatura 358, Criatura 361, Criatura 362, Criatura 371, Criatura 372, Criatura 373, Criatura 374, Criatura 375, Criatura 376. Diga quem ficou estranho (Criatura 362 quase não se mexe: é uma cabeça) | ☐ |
| 28-5 | **Cobras:** `PTSpawnCreature 23` (Criatura 023), 24 (Criatura 024), 336 (Criatura 336), 147 (Criatura 147), 148 (Criatura 148); olhe paradas e andando | Deitadas no chão com a frente do corpo e a cabeça erguidas, ondulando de lado ao andar; dão o bote nos golpes. Diga se a cabeça está alta ou baixa demais | ☐ |
| 28-6 | **Mais 34 criaturas:** ande pelas ilhas | Criatura 010, Criatura 011, Criatura 012, Criatura 019, Criatura 020, Criatura 027, Criatura 028, a família Criatura 901, Criatura 038, Criatura 043, Criatura 044, Criatura 045, Criatura 046, Criatura 047, Criatura 061, Criatura 062, Criatura 072, Criatura 073, Criatura 075, Criatura 076, Criatura 077, Criatura 078, Criatura 084, Criatura 085, Criatura 107, Criatura 150, Criatura 380, Criatura 381, Criatura 383 (os lendários são raros, no Norte). Diga quem ficou estranho | ☐ |
| 26-5 | **Estados:** com um selvagem selecionado, `PTStatusTarget Poison` (e Burn, Paralysis, Sleep, Confusion, Freeze) | Bolhas roxas, chamas, faíscas, "Z", estrelas, cristais de gelo, cada um no seu | ☐ |

### Dá para testar agora (teclado e mouse; no build ou no editor)

| Ordem | O que fazer | Esperado visual ou de controle | Status |
|---|---|---|---|
| 1 | **Grupo, com dois jogadores:** o líder remove o outro; forme de novo e passe a liderança ("Tornar líder") | A lista dos dois muda na hora; o novo líder pode remover e convidar | ☐ |
| 2 | **Recusar amizade:** mandar um pedido de uma conta e recusar na outra | O pedido some das duas; dá para pedir de novo depois | ☐ |
| 3 | **Estados que você ainda não viu:** com um selvagem selecionado, no Cmd: `PTStatusTarget Sleep`, bater nele; `PTStatusTarget Freeze`, bater com fogo e com outro tipo; `PTStatusTarget Confusion` no seu parceiro e mandar golpes | Dormindo e congelado quase não andam e não atacam; qualquer dano acorda, só fogo descongela; confuso às vezes erra e perde vida. O chip do estado aparece embaixo da barra de vida | ☐ |
| 4 | **Golpes Sing e Growl:** `PTGiveCreature 35` e `PTSetTrainerLevel 8` (Sing); `PTGiveCreature 133` (Growl) | Sing faz dormir quase sempre; depois do Growl o alvo bate mais fraco por uns segundos | ☐ |
| 5 | **Shiny:** com uma criatura fora, `PTShinyPartner 1` (e `0` para voltar); `PTForceShiny 1` e `PTSpawnCreature 16` para um selvagem shiny | Cores shiny do modelo; o selvagem shiny demora bem mais para cair. Diga se exagerei | ☐ |
| 6 | **Menu Start:** abrir o menu e clicar no chão ou tentar andar | O personagem não anda nem clica no mundo com o menu aberto | ☐ |
| 7 | **Espelho:** na vila, interagir com o espelho; trocar peça, cabelo e cor; Salvar; de novo e Sair sem salvar; afastar | Cada troca aparece na hora; Sair sem salvar volta ao que era; afastar fecha | ☐ |
| 8 | **Renomear e opções:** renomear uma criatura (tela da criatura); Opções > tamanho da interface, qualidade, idioma | O apelido aparece em cima da criatura; a interface muda de tamanho | ☐ |
| 9 | **Treinadores da rota:** lutar com Ben, Milo, June, Theo, Nina, Íris e Bran | Cada um luta uma vez e paga XP; o nome em cima é legível. **Se a vida da criatura dele voltar inteira, é a falha do rival (item 5 do plano): só anote quem** | ☐ |
| 10 | **Números de dano:** fogo na planta, água na planta e um golpe neutro | Laranja maior "Super eficaz", cinza menor "Pouco eficaz", vermelho no neutro; legível de cima | ☐ |
| 11 | **Proporções de tela:** HUD e uma conversa em 16:9 e numa janela larga (21:9) | Nada cortado, legível | ☐ |

### Novos da noite de 20/10 (no editor, mapa L_World01; teclado e mouse e controle)

| Ordem | O que fazer | Esperado visual ou de controle | Status |
|---|---|---|---|
| N28 | **Árvores do L_World01 (21/10, tarde):** ande por Aurora e pela Rota 1 | As árvores têm o tamanho das da área de teste (menores que as casas, não escondem o treinador); arbustos, flores e pedras também menores. Diga se ficou bom ou pequeno demais | ☐ |
| N27 | **Passe de temporada (21/10, tarde):** menu Start → Passe; ganhe XP do passe (derrote criaturas, termine uma missão); resgate o nível 1. Mouse e controle (LB/RB grupo de níveis, analógico direito escolhe, Interagir resgata) | O tempo que falta, o nível e a barra de XP aparecem; os prêmios grátis mostram figura e quantidade; o Premium aparece trancado com o aviso. Diga se o visual serve (canvas 12.2, provisório) | ☐ |
| N26 | **Correio, ranking e guilda (21/10, tarde):** menu Start → Social; abra Correio, Ranking, Procurar guilda e Guilda (logado com a sua conta, pelo `Play.bat`) | Cada tela abre em tela cheia, com o X e as abas; com a conta, as cartas, o ranking e a guilda aparecem; sem servidor dizem que o serviço está fora. Diga o que falta em cada uma (provisórias) | ☐ |
| N25 | **Tela do Mercado (21/10):** no console `PTMarket` (ou fale com uma NPC de Mercado quando houver); aba Vender: escolha um item, ajuste quantidade e preço, Anunciar; aba Comprar com outro jogador: compre a oferta; aba Minhas ofertas: tire uma. Teste com o mouse e com o controle (LB/RB trocam a aba, A confirma) | Os quadrados mostram figura, quantidade e preço; o painel da direita mostra taxa e quanto você recebe; o aviso de cada resposta aparece embaixo do botão. Diga se o visual (emprestado da loja de jogador do canvas) serve | ☐ |
| N24 | **Troca e espelho, de novo (21/10, o que o N18 achou):** troque com outro jogador; use o espelho | O chat não fica por cima da troca (ele some enquanto a troca está aberta e volta depois); a bolsa da troca tem quadrados maiores; no espelho a barra de golpes some e "Sair sem salvar" fica livre | ☐ |
| N23 | **Botão sobre o alvo (21/10):** chegue perto de uma NPC, de um baú e de uma bola no chão (teclado, depois controle); ataque uma criatura selvagem | Ao lado da coisa aparece a pílula escura com borda dourada, a tecla num círculo (E no teclado, a do controle no controle) e a ação; embaixo da NPC o nome dela; sobre a criatura atacada "Nome · alvo" com barra vermelha. Diga se o tamanho e o lugar estão bons | ☐ |
| N22 | **Trocar teclas (21/10):** Opções → Controles; clique em Golpe 1 e aperte F; depois clique em outra ação e aperte uma tecla já usada; feche e abra o jogo de novo. Faça também só com o controle (D-pad e A) | A tecla muda na hora e aparece na barra de golpes; a tecla repetida troca de lugar com a outra; depois de reabrir continua igual; o controle anda pela lista mas os botões dele não mudam | ☐ |
| N21 | **Masmorra sem atraso (21/10; PIE com 3 jogadores e ~150 ms de latência):** entre numa masmorra e ande com a criatura (teclado, clique e controle); use os golpes e o desvio (G / LT+RT); saia da masmorra | A criatura responde na hora ao apertar (antes vinha um pouco atrasada); a câmera segue; ao sair o treinador volta ao lado dela e ela volta a segui-lo | ☐ |
| N20 | **Pontes (21/10):** de Aurora, ande pela ponte do norte até a Rota 1 (com WASD, com clique na Rota 1 e com o controle); na Rota 1 atravesse a ponte do riacho perto do lago | Você sobe na ponte sem degrau, desce do outro lado na Rota 1 sem cair na água; a madeira é marrom fosca (sem o xadrez nem o laranja brilhante). Diga se a cor da madeira ficou boa | ☐ |
| N1 | **Portas e interiores:** andar até a porta de uma casa de Aurora, do Centro e do Mart de Verdélia e do laboratório; entrar | A porta abre sozinha ao chegar perto; o telhado some dentro; o Centro tem balcão com a enfermeira e o computador, o Mart balcão e duas prateleiras, o laboratório mesa e banco | ☐ |
| N2 | **Placas e baú:** ler as placas de Aurora, do laboratório, da Rota 1 e de Verdélia; abrir o baú da Rota 1 (perto do capim alto) | O texto aparece legível; o baú abre uma vez só por personagem | ☐ |
| N3 | **Obstáculos:** com o Criatura 004 na equipe, interagir com a arvorezinha da praça de Aurora e a pedra da Rota 1; sem ele, interagir de novo depois que voltarem | Somem com o Criatura 004 (e voltam depois de 2 minutos); sem ele aparece "uma criatura que saiba Cortar poderia..." | ☐ |
| N4 | **NPCs do Tripo:** olhar o professor, a enfermeira e o vendedor de perto | Coloridos (não cinza), na altura de uma pessoa, sem buracos | ☐ |
| N5 | **Gravata:** vestir a camisa com gravata (pela criação ou espelho) e tingir Cabeça e Corpo de cores diferentes | A gravata fica na cor da Cabeça e a camisa na do Corpo. Se a peça não trocar pelo comando PTWear com o pacote, é a falha que achei hoje (me diga) | ☐ |
| N6 | **Golpes:** a criatura ataca andando com o golpe 1 (sem gastar mana, um por segundo) e para no lugar com Flamethrower, Razor Leaf ou SolarBeam | O básico não para nem gasta mana; os de área e o carregado param a criatura | ☐ |
| N7 | **Reviver:** a criatura desmaia e volta para a bola; usar o Reviver pela mochila ou por um item rápido | Ela volta com metade da vida; o Reviver tem figura na mochila | ☐ |
| N8 | **Megafones:** comprar no Mart; no chat, /shout e uma frase; 2 minutos depois, /announce e outra (com duas janelas, a outra também vê) | A frase aparece em laranja com [Anúncio] em todas as abas; a faixa da região aparece em cima por 8 s | ☐ |
| N9 | **Bestiário de escanear:** clicar numa criatura | Aparece o tipo de criatura, uma frase, altura, peso e raridade (com vírgula) | ☐ |
| N10 | **Muitas criaturas:** `PTSpawnCreature 16 5` várias vezes | Só as 24 mais perto mostram a barra; nada pisca quando você anda | ☐ |
| N19 | **Aurora sem Centro (L_World01; rode o world01_build antes):** entre no laboratório, fale com a Enfermeira e a Escrivã; entre na casa perto da praça e fale com a Mãe ("descansar"); veja o Rival e a Lia na praça | A Enfermeira e a Mãe curam a equipe toda; a cidadania de Aurora custa 500 e você renasce no laboratório; ninguém bloqueia a porta nem a mesa. Diga se os lugares estão bons | ☐ |
| N18 | **Telas de troca e espelho com o visual do canvas** (troque com outro jogador; use um espelho) | Lados, células, moedas e confirmação como no canvas 9.4; o espelho com o arco e as cores do 6.4. Já vi: o chat cobre o canto da troca e a lista da bolsa está apertada; no espelho a barra de golpes cobre "Sair sem salvar". Diga o que mais incomoda | ☐ |
| N17 | **Centro de Verdélia e a masmorra no L_World01:** entre no Centro de Verdélia; depois vá à ilha a oeste de Verdélia e fale com o guardião | No Centro: balcão e estantes de verdade e a Escrivã ao lado da enfermeira (compre a cidadania); na masmorra: a entrada entre pedras, o caminho subindo e três clareiras; diga se o guardião no meio do caminho atrapalha | ☐ |
| N16 | **Painel do grupo (duas janelas do Play):** convide o outro (/invite Nome), solte e recolha a criatura dele | No canto de cima à esquerda aparece o outro com a figura da criatura, o nível e as duas barras; sem criatura fora, SEM CRIATURA em vermelho | ☐ |
| N15 | **Anúncio pela bolsa:** `PTGiveItem 9 1` (e 7, 8), abra a bolsa, no megafone escolha Anunciar..., escreva e aperte Anunciar (teclado e controle) | A caixa diz o alcance e as letras; a faixa dourada aparece para todos; o texto de dica do campo está fraco (como no renomear) e, na foto, o corpo do treinador não apareceu com a caixa aberta: diga se acontece aí | ☐ |
| N14 | **Mercado pelo chat (duas janelas do Play):** num personagem `/sell Potion 2 100`, no outro `/market Potion` e `/buy 1` | As ofertas aparecem numeradas na aba Comércio; os avisos ao lado dizem o que houve; o vendedor recebe o dinheiro | ☐ |
| N13 | **Pesca e Cabeçada no L_World01:** compre a Vara velha na loja (ou `PTGiveItem 41 1`); no lago de Aurora aperte E perto das folhas; quando a boia afundar aperte de novo. Numa árvore da Rota 1 com uma criatura que saiba Cabeçada aperte E (teclado e controle) | A boia aparece e afunda; uma criatura sai na margem; a árvore balança e às vezes cai uma criatura | ☐ |
| N12 | **Montar e voar no L_World01:** `PTSetTrainerLevel 50`, `PTGiveCreature 18`, aperte E sem nada na frente (e D-pad Esquerda no controle); ande por cima do mar e das cercas; aperte de novo | Você sobe e voa mais rápido, sem afundar no mar; de novo, desce e anda; o clique direito no chão não monta | ☐ |
| N11 | **Surf no L_World01:** `PTSetTrainerLevel 50`, `PTGiveCreature 9`, entre no lago de Aurora ou no mar (com teclado e com o controle) | Na margem você anda na água rasa; no fundo nada, rápido, e a criatura volta à bola; sem Criatura 009 volta para a margem com o aviso | ☐ |

### Retestes: corrigidos em 19/10 (teclado e mouse; no editor com três janelas ou no build novo, quando você pedir)

| Ordem | O que fazer | Esperado visual ou de controle | Status |
|---|---|---|---|
| R1 | **Criação depois de apagar:** numa conta com 3 personagens, apagar um, criar; errar o nome (repetido) e corrigir; Voltar | Botões, cores e nome respondem; o erro deixa corrigir o texto; Voltar volta à lista (F13, F14) | ☐ |
| R2 | **Menu Start:** "Trocar personagem" e "Sair do jogo"; na tela de personagens, "Sair da conta" | Os três funcionam; o personagem antigo não fica conectado (F25) | ☐ |
| R3 | **Terceiro golpe:** equipar 3 golpes, sair, entrar e usar o golpe 3 | Ele continua na barra. Se sumir, me mande o log do cliente: agora ele diz o que a barra viu (F02, não reproduzido) | ☐ |
| R4 | **Rival e chefe:** deixar o seu parceiro desmaiar contra o rival e soltar o próximo; numa masmorra, ir até o chefe | A vida do rival não volta; o chefe fica na sala e a masmorra conclui com o prêmio (F03, F10) | ☐ |
| R5 | **Poções:** usar várias seguidas pelo atalho, pela mochila e pela roda | Uma a cada **5 s**, com a "pizza" da recarga no espaço do atalho (F08) | ☐ |
| R6 | **Atacar andando:** andar e mandar golpes ao mesmo tempo (Criatura 004, Criatura 007, Criatura 001) | As pernas continuam andando e o corpo de cima ataca; sem ficar duro nem parar (F11) | ☐ |
| R7 | **Criatura 069:** soltar um Criatura 069 e andar com ele | Anda de frente, não de costas | ☐ |
| R8 | **Mochila:** abrir a pequena logo ao entrar; alternar categorias vazias e cheias na grande | Grade normal, sem item gigante; uma categoria marcada só (F05, F22: não reproduzidos) | ☐ |
| R9 | **Depósito:** abrir no guarda | 35 espaços abertos e 35 com X embaixo, rolando; a mochila ao lado com 20 + 20 | ☐ |
| R10 | **Emotes do personagem novo:** Rir, Celular, Mochila, Pose e Relaxar | Os cinco tocam (as poses ficam 3 s); Pose e Relaxar diferentes | ☐ |
| R11 | **Cor dos óculos:** na criação e no espelho, trocar a cor dos óculos | Mudam os óculos (e o boné, se houver: a mesma região da cabeça), nunca a jaqueta (F31) | ☐ |
| R12 | **Mapa:** clicar no botão Mapa da HUD; olhar o minimapa perto de selvagens e de outro jogador fora do grupo | Abre o mesmo mapa do M; nenhuma marca de criatura nem de estranho, só você, a sua criatura e o grupo (F27) | ☐ |
| R13 | **X das janelas** | Um X fino numa caixinha, igual em todas as janelas | ☐ |
| R14 | **Opções do grupo (dois jogadores):** o líder liga e desliga XP, saque e captura na aba Grupo; o outro tenta mudar | Os dois veem a mudança e um aviso; o membro não consegue mudar | ☐ |
| R15 | **Masmorra em grupo (dois jogadores na mesma área):** o líder fala com o guardião e entra | Os dois entram juntos, cada um com a sua criatura; as criaturas da masmorra lutam com os dois; cada um recebe o seu prêmio (F15) | ☐ |
| R16 | **Troca de criaturas (dois jogadores):** oferecer uma criatura da equipe e uma do depósito; confirmar | Ela some de um e aparece no outro, uma vez só; a que está fora da bola não aparece para oferecer | ☐ |
| R17 | **Amigos cheios:** com 50 amigos, aceitar um pedido | Uma linha diz que a lista está cheia; pedidos continuam chegando | ☐ |
| R18 | **L_World01 (mapa novo, só no seu PC):** abrir `/Game/_LocalWorld01/L_World01` no editor e dar Play; andar por Aurora, pela Rota 1 até Verdélia; entrar no Centro de Criaturas e no Mart | O tamanho do personagem perto das casas parece certo; o telhado some ao entrar; a enfermeira cura e o computador abre o depósito de criaturas; Criatura 016, Criatura 013, Criatura 069 e Criatura 025 sempre nos mesmos lugares da rota. Me diga o que mais incomoda (já sei: texturas, caminhos, copas que tampam a câmera, telhado do laboratório) | ☐ |
| R19 | **Emotes da criatura:** com a criatura fora, segurar T (ou R1) e soltar; ler o meio da roda | O meio diz "clique aqui: emotes da criatura" (no controle, "analógico direito"); clicar leva aos emotes dela e um clique toca | ☐ |
| R20 | **Criatura 016 parado e andando**, de perto | As asas ficam fechadas junto do corpo (abrem para correr e nos golpes). Se a ponta for para a frente em vez de para trás, me diga | ☐ |
| R21 | **Cabelo e chapéu:** cabelo cacheado ou longo com o gorro, o boné e o capacete (criação, espelho e andando) | Nada atravessa o chapéu; tirando o chapéu, o cabelo de antes volta (F32) | ☐ |
| R22 | **NPCs:** chegar perto da enfermeira e dos outros e se afastar | Os de modelo novo respiram de leve; todos viram para você com um giro que começa e termina suave | ☐ |

### Controle e toque

Tudo continua pendente nesses dois aparelhos, para a rodada que você escolher (as linhas antigas de controle estão no
arquivo, seção de 19/10).


## Como preparar o teste (vale para todos os estágios)
1. Abra a Unreal com o projeto `TamerOnline` (o mapa `L_Dev` abre sozinho).
2. Na barra do Play, clique nos três pontinhos ao lado de **Play**:
   - **Number of Players:** 3;
   - **Net Mode:** **Play As Client** (isso cria um servidor dedicado);
   - em **Advanced Settings → Network Emulation**: ligue e escolha **Average** (cerca de 150 ms de atraso).
3. Clique em **Play**. Abrem 3 janelas de jogador.
4. **Onde digitar os comandos:** clique dentro da janela de um jogador e digite o comando no campo **Cmd** do
   **Output Log** (Window → Output Log, campo na parte de baixo). O console do jogo (`~`) pode não abrir no teclado
   ABNT2; use o Cmd.
   - Os comandos que começam com `PT` são de staff. Eles precisam de `DevStaffRole=GOD` no seu `Config/UserGame.ini`
     (seção `[/Script/PTCore.PTStaffSettings]`; você já configurou isso no M1). Sem isso, o servidor recusa o
     comando.
5. Faça cada teste **com teclado+mouse e com o controle** (ligue o controle só para o teste manual; desligue antes de
   rodar a bateria).

---

