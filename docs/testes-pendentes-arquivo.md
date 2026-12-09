# Testes pendentes: arquivo (14/10/2026)

O que saiu da lista atual por estar velho ou coberto por uma linha mais nova. Nada aqui foi marcado como feito; se algo voltar a importar, volta para a lista.


## Lista de 14/10, avaliada pelos seus testes de 18/10

Saiu da lista atual em 19/10/2026. O resultado de cada linha está no [relato de 18/10](relato-testes-tameronline-2026-10-18.md) (seção 5). Nada foi marcado como feito.

| Ordem | O que fazer | Esperado visual ou de controle | Status |
|---|---|---|---|
| 0 | **(14/10) O build de teste:** abrir `Tools\dev\Start-DevServer.bat` (o servidor) e depois `Saved\Builds\Teste-2026-10-14\Windows\TamerOnline.exe`; entrar com a sua conta, escolher o personagem, Jogar | Login, servidores e personagens com a cara do canvas (o botão Jogar está grande demais, já sei), tela de carregamento até o personagem aparecer, e o jogo roda como no editor. A enfermeira, o professor e o vendedor com os seus modelos; a enfermeira no meio da praça. Diga o que travou ou ficou lento | ☐ |
| 0 | **(14/10) Efeitos em Niagara:** Usar os golpes de Criatura 004, Criatura 007, Criatura 001 e Criatura 016; deixar a criatura com bônus, escudo e um estado | Cada golpe com um efeito na cor do tipo; bônus, escudo e estados com o seu visual. Diga os feios | ☐ |
| 0 | **(14/10) Animações das criaturas:** Soltar Criatura 016, Criatura 129, Criatura 001, um quadrúpede | Asas e cauda inteiras mexem, vinhas do Criatura 001, Criatura 129 se debatendo no chão | ☐ |
| 0 | **(14/10) Masmorra:** Guardião da floresta > uma masmorra > dificuldade | Salas em fila, a última com o chefe escuro com aura; não dá para capturar lá dentro | ☐ |
| 0 | **(14/10) Mochila com mouse:** B e Esc > Mochila: arrastar item para o depósito, para outra pilha e para um item rápido; dividir; descartar; usar poção | Arrastar funciona; dividir e descartar perguntam; a poção usada pela mochila dá a mira e vai na criatura clicada | ☐ |
| 0 | **(14/10) Mochila no controle:** Esc > Mochila com o controle: LB / RB | Trocam a aba da categoria | ☐ |
| 0 | **(14/10) Telas:** Renomear a criatura (tela da criatura) com teclado e com o controle; girar o modelo na criação arrastando; loja com os ícones; Opções > tamanho da interface | Teclado na tela aparece no controle; o modelo gira; ícones na loja; a interface muda de tamanho | ☐ |
| 0 | **(14/10) Carga e evolução:** Segurar o golpe do SolarBeam; evoluir uma criatura (de fora e do depósito) | Luz juntando enquanto segura, golpe mais forte solto; brilho branco e só então a troca | ☐ |
| 0 | **(14/10) Escanear e balões:** Com uma criatura selecionada, tocar a tecla do Bestiário; chegar perto dos NPCs | Janela de escanear à direita sem pausar; balão curto em cima do NPC | ☐ |
| 0 | **(14/10) Emotes do personagem novo:** Roda de emotes (T segurado / LB segurado) com o personagem novo; olhar os NPCs um tempo | Cinco emotes tocam no corpo novo; NPCs fazem gestos entre as esperas | ☐ |
| 0 | **(14/10) Diário de missões:** Esc > Missões e Esc > Conquistas; LB / RB no controle | Lista com cores por tipo, abertas primeiro; detalhe com objetivo, progresso e recompensas | ☐ |
| 0 | **(14/10) Baú de escolha:** No L_Starter, margem leste do lago: abrir um dos três baús | A caixa mostra os três com o que têm, pergunta de novo, os itens chegam e os outros dois somem; abrir de novo diz que já escolheu | ☐ |
| 0 | **(14/10) Dicas dos primeiros minutos:** Personagem novo: olhar o cartão da missão com teclado, com o controle e no toque | A dica muda com o aparelho; some a partir do nível 4 | ☐ |
| 0 | **(14/10) Mapa e minimapa:** M (View segurado, botão do canto) no L_Starter; andar olhando o minimapa | Foto de cima do mapa com as marcas; o chão do minimapa anda junto com você e bate com as marcas | ☐ |
| 0 | **(14/10) Rodas:** No controle, segurar D-pad direita com poções na mochila; segurar LB | Roda de itens: o analógico aponta, soltar usa o item na criatura; a roda de emotes com o anel e a fatia dourada | ☐ |
| 0 | **(14/10) Bonés, óculos e roupas novas:** Criação: conjuntos novos (boné, gorro, óculos); jogar com eles e andar | As peças ficam no lugar (o cabelo cacheado atravessa o boné, já sabido); nada some ao andar | ☐ |
| 0 | **(14/10) Espelho:** Na vila, perto do baú da praça: interagir com o espelho; trocar peça, cabelo e cor; Salvar e Sair sem salvar; também no controle | Cada troca aparece na hora; Sair sem salvar volta ao que era; afastar fecha | ☐ |
| 0 | **(14/10) Troca entre jogadores (dois jogadores):** Social > Perto de você > Trocar; o outro aceita; oferecer itens e moedas; Pronto; Confirmar; também cancelar e se afastar | Os dois veem as ofertas; mudar a oferta tira o Pronto; confirmada, os itens trocam de mochila uma vez só; cancelar ou se afastar fecha para os dois | ☐ |
| 1 | Comparar HUD e conversa com Main/Dialogue; olhar 16:9, 21:9, 4:3 e 20:9 | Legibilidade, conversa à frente, XP no canto; avaliar anel, borda, gradiente e brilho; botões elevados em 4:3 registrados como pendência de correção | ☐ |
| 2 | Teclado M/Esc/B; controle View curto/0,4 s/Start, itens 7/8 e LT+X/B; ícones no toque | Uma ação por gesto; navegação/foco/retorno confortáveis, letras legíveis, mochila no tile | ☐ |
| 3 | `PTSetPart Hair 1`, `PTSetPartColor Hair 1`, `PTSetPart Hair 0`; trocar corpo | Cone próprio preso à cabeça, cor/posição aceitáveis e remoção limpa; não é arte final | ☐ |
| 4 | Comparar Login/CharCreate/Loading existentes com seus `.dc.html` | Julgar legibilidade e controle das telas existentes; nova versão de conta/personagem não entregue | ☐ |
| 0 | **(12/10, masmorras) Jogar como a criatura:** no Cmd, `PTDirectControl 1`; andar com teclado, com o controle, no toque e clicando no chão; apertar G (LT+RT no controle, botão "Ficar" no toque) | O treinador some, a câmera segue a criatura e ela anda para onde você aponta; G dá um pulo para a frente e tem recarga; `PTDirectControl 0` traz o treinador de volta. Diga se o atraso do movimento incomoda (ainda não há previsão) | ☐ |
| 0 | **(13/10) Shiny com textura própria:** com uma criatura fora, digitar `PTShinyPartner 1` no console (e `0` para voltar) | A criatura troca para as cores shiny do modelo dela (não o dourado de antes). Diga quais ficaram erradas. O Criatura 004 shiny do modelo é dourado; o preto é o do Criatura 006 | ☐ |
| 0 | **(13/10) Entrar com personagem criado (Play.bat):** criar um personagem e entrar | **Não aparece mais a telinha de Masculino / Feminino**, e o personagem entra com o visual que você montou | ☐ |
| 0 | **(13/10) Menu Start:** abrir o menu e clicar no chão ou andar | O personagem não anda nem clica no mundo enquanto o menu está aberto; a linha de itens rápidos sumiu | ☐ |
| 0 | **(13/10) Bestiário com mais informação:** P, escolher uma criatura vista | Tipos, ataques (com o nível ou o crescimento que libera), fraco contra, resiste a, onde encontrar, evolução (com o que pede) e o cubo de crescimento | ☐ |
| 0 | **(13/10) Convite de grupo no controle e saque dividido, com dois jogadores:** receber um convite jogando no controle; em grupo, um derrota e o outro saqueia | No controle, A entra e esquerda / direita recusa (as dicas aparecem nos botões). O membro do grupo que está perto consegue abrir o saque do corpo na hora; quem não é do grupo espera o prazo | ☐ |
| 0 | **(13/10) Tela da criatura e depósito de criaturas:** Start > Equipe; num ponto de depósito, o botão "Depósito de criaturas" | A tela mostra a criatura, números, crescimento (botão Crescer), golpes e evolução. No depósito: guardar e retirar. Diga o que mais falta em relação ao seu desenho | ☐ |
| 0 | **(13/10) Estados e números:** deixar a sua criatura queimada ou envenenada; derrotar um selvagem; saquear | Um chip com o código e os segundos embaixo da barra de vida e no quadro do parceiro; "+N XP" sobe do corpo; "+2 Poção" sobe do treinador. **Vi o "+60 XP"; os chips eu não vi** | ☐ |
| 0 | **(13/10) Ícones dos itens:** rodar uma vez `Tools/unreal/local_creature_sprites.py` não é preciso (já rodei no seu PC); saquear um corpo e olhar os itens rápidos | Os itens aparecem com o desenho (poção, bola, pedra, materiais, cubos) em vez da letra. Diga os que ficaram feios ou errados | ☐ |
| 0 | **(13/10) Painel Social com três abas:** Start > Social | Abas Grupo, Perto de você e Amigos. Em "Perto de você" cada jogador tem "Convidar para o grupo" e "Adicionar amigo". A aba Amigos, **jogando com conta** (Play.bat), lista pedidos e amigos; no editor sem conta ela avisa que precisa entrar. **A parte com conta nunca foi rodada** | ☐ |
| 0 | **(13/10) Cubos e crescimento:** `PTGiveItem 2010 20` (Cubo Básico de Fogo) com um Criatura 004 na equipe; abrir o painel de golpes e usar a linha "Crescimento" cinco vezes; tentar evoluir antes e depois; vencer a masmorra de teste | A linha mostra o passo, o custo e quantos cubos você tem; cada uso gasta 2, 3, 4, 5 e 6 cubos e a vida máxima sobe um pouco; antes do passo 5 a evolução responde que falta crescimento; a masmorra dá cubos de fogo do nível da dificuldade. **Não vi nada disto rodando, só os testes das regras** | ☐ |
| 0 | **(13/10) Energia da masmorra:** falar com o guardião da floresta | A janela mostra "Sua energia: 100 de 100" e o custo de cada dificuldade (10, 15, 20, 25); vencendo, a energia cai; perdendo, não | ☐ |
| 0 | **(13/10) Depósito só de itens:** abrir a mochila num ponto de depósito | Não aparecem mais linhas de guardar ou retirar criatura | ☐ |
| 0 | **(13/10) Chat fechado e mira da bola:** entrar no jogo; apertar Enter, escrever, mandar; Enter com a linha vazia; apertar Q com uma bola na bolsa e mexer o mouse | O chat começa como uma bolinha no canto de baixo; Enter abre com o cursor na caixa; Enter vazio ou Esc fecha; chega mensagem com ele fechado e aparece um ponto dourado. Ao apertar Q a seta vira a bola **na hora**, e volta ao clicar | ☐ |
| 0 | **(13/10) Luta com treinador sem levar dano:** lutar com um treinador da rota e deixar a sua criatura desmaiar | As criaturas dele nunca batem em você; sem criatura em condições, a luta é perdida e dá para tentar de novo | ☐ |
| 0 | **(13/10) "Perto de você" no controle, com dois jogadores:** Start > Social com o controle; direcional direito escolhe o jogador, A convida; o líder aperta "Tornar líder" | A linha escolhida acende; o outro recebe o cartão por 30 s; a liderança troca e a lista dos dois muda | ☐ |
| 0 | **(13/10) Painel Social e XP dividida, com dois jogadores:** menu Start (Esc) > Social; escrever o nome do outro e "Convidar"; com o grupo formado, derrotar um selvagem com os dois perto e depois com um longe; "Remover" e "Sair do grupo" | O painel abre à direita e lista os membros com o líder primeiro; perto, cada um ganha metade da XP; longe, só quem derrotou ganha (inteira); remover e sair atualizam a lista dos dois. **Só vi a foto do painel** | ☐ |
| 0 | **(13/10) Chat e grupo, com dois jogadores** (PIE com 2 clientes, ou `Start-DevServer.bat` e dois `Play.bat`): apertar Enter, escrever e mandar nas abas Perto, Mundo e Grupo; `/p Nome oi`; `/invite Nome`; o outro clica em "Entrar no grupo"; `/leave` | A caixa fica no canto de baixo, acima da faixa de XP, e não tampa nada. Perto só chega em quem está perto; Mundo chega em todos; o convite aparece no canto de cima à esquerda com os segundos e some ao responder; as respostas ("entrou no grupo", "ninguém chamado…") aparecem em cinza na caixa. **Só vi a foto, não vi dois jogadores conversando** | ☐ |
| 0 | **(13/10) Economia nova:** derrotar selvagens na rota e saquear; vender os materiais na loja; comprar bolas e poções | Nenhum selvagem dá dinheiro; todos dão material; vendendo dá para comprar (bola 50, poção 75). Diga se o ritmo de ganhar dinheiro ficou lento ou rápido demais | ☐ |
| 0 | **(13/10) Registrar no Bestiário:** abrir o Bestiário (P), escolher uma criatura vista e apertar o botão amarelo (A no controle) | O XP do treinador sobe 80 uma vez; o botão passa a dizer "Registrado"; numa não vista o botão fica apagado | ☐ |
| 0 | **(12/10, noite) Treinadores da rota:** no L_Starter, falar com a Lia (vila, perto da placa), o Ben, o Milo, a June e o Theo (rota), a Nina (lago), a Íris e o Bran (floresta), o Pax (vila) | Cada um diz a sua fala e oferece "Vamos lutar!"; a criatura aparece e luta; vencendo vem o aviso com o XP; falando de novo ele diz a fala de depois da luta (sem oferecer outra). O nome de cada NPC aparece em cima da cabeça: diga se está legível sobre o chão claro. Diga se algum está forte ou fraco demais para o lugar, ou parado num lugar ruim | ☐ |
| 0 | **(12/10, noite) Golpes novos:** `PTGiveCreature 35` (Criatura 035) e `PTSetTrainerLevel 8` para Sing; `PTGiveCreature 133` nível 10 para Growl | Sing faz o alvo dormir ("SON" ao lado do nome) na maioria das vezes; depois do Growl o alvo bate mais fraco por 8 s | ☐ |
| 0 | **(12/10, noite) Rota com as espécies novas:** andar pelo L_Starter (rota, flores, lago, pedras, floresta) | Aparecem também Criatura 014, Criatura 056, Criatura 133, Criatura 147, Criatura 074, Criatura 081, Criatura 035, Criatura 015, Criatura 070, Criatura 092, Criatura 109 e Criatura 063; o Bestiário diz onde cada uma vive | ☐ |
| 0 | **(12/10, lista longa) Luta com o rival:** no `L_Starter`, com a sua primeira criatura, falar com o rival e escolher "Vamos lutar!"; soltar a criatura e lutar. Em qualquer mapa, sem NPC: `PTTrainerFight Test` (e `PTTrainerFight Test 1` para lutar de novo) | A criatura dele aparece entre vocês e vem para cima; ao desmaiar some em 2 s e (no treinador de teste) vem a segunda; aviso "Você venceu! +XP"; falar de novo diz que já lutaram; outro jogador não consegue bater nela | ☐ |
| 0 | **(12/10, lista longa) Shiny forte:** `PTForceShiny 1`, `PTSpawnCreature 16` e lutar | Demora bem mais para cair e bate mais forte; é para ser difícil (os números são provisórios: diga se exagerei) | ☐ |
| 0 | **(12/10, lista longa) Estados novos:** com um selvagem selecionado, `PTStatusTarget Sleep`, bater nele; `PTStatusTarget Freeze`, bater com fogo e com outro tipo; `PTStatusTarget Confusion` no seu parceiro e mandar golpes | Dormindo e congelado quase não andam e não atacam ("SON", "GEL" ao lado do nome); qualquer dano acorda, só fogo descongela; confuso às vezes erra e perde vida | ☐ |
| 0 | **(12/10, lista longa) Voltar no ponto de cura (não vi rodando):** falar com a curandeira e curar; ir para longe; `PTDamageSelf 400 Normal` até desmaiar | O treinador volta na frente de quem curou, de pé no chão, e não no começo do mapa. Se nascer dentro do NPC, no ar ou cair, me avise | ☐ |
| 0 | **(12/10, lista longa) Aviso de interação:** chegar perto de placa, baú e NPC com teclado, com controle e no toque | Uma pílula escura de borda dourada ao lado da coisa, com a tecla numa ficha (redonda e verde no controle) e o verbo; acompanha a coisa na tela; clicar nela usa | ☐ |
| 0 | **NPCs diferentes e com vida:** no `L_Starter`, chegar perto de cada um e ficar parado; depois se afastar | Curandeira de branco, professora de cabelo preto e blazer, cada um com cabelo e roupa próprios; viram o corpo para você de forma suave (não "estalam"), e sozinhos olham para os lados. Se o giro parecer robótico, anote | ☐ |
| 0 | **Itens rápidos:** `PTGiveItem 1 3` e `PTGiveItem 2 3` (duas poções diferentes); botão direito no segundo espaço da barra algumas vezes; botão esquerdo; sair do jogo e entrar de novo com o mesmo personagem | O espaço troca de item a cada clique direito (e volta ao padrão no fim); o esquerdo usa o item mostrado; depois de sair e voltar o espaço continua com o item escolhido | ☐ |
| 0 | **Personagem novo no mundo (corrigido à tarde):** `Tools\dev\Play.bat` (ou Play no editor), escolher Feminino, andar e correr; depois Masculino | Braços ao lado do corpo, pés no chão, anda e corre sem sumir; o feminino é mesmo o feminino. Na primeira vez depois de um rebuild o corpo demora uns segundos para aparecer (fica invisível, não vira boneco cinza) | ☐ |
| 0 | **Barra e mouse:** clicar num golpe e num item rápido (botão esquerdo e direito); abrir uma conversa; tentar soltar uma criatura acima do seu nível | O golpe sai e o item é usado sem o personagem andar até o clique; a barra some na conversa e volta; o aviso aparece acima da barra, legível | ☐ |
| 5 | **Tela de criação.** No PowerShell, com a Unreal fechada: `powershell -ExecutionPolicy Bypass -File Tools\dev\Run-CreateScreen.ps1`. Clicar em tudo; no controle, direcional ou analógico direito para cima e para baixo, esquerda e direita para trocar, A no "Criar". Ao lado, abrir `docs/UI/telas/CharCreate.dc.html` | Parecida com o canvas; o personagem gira e troca corpo, pele, cabelo e roupa na hora; nada cortado ou torto. Julgar o **personagem novo**: proporção, juntas, se serve como personagem do jogo | ☐ |
| 6 | **Criar de verdade:** `Tools\dev\Start-DevServer.bat`, depois `Tools\dev\Play.bat`; entrar, "Novo personagem", criar, Jogar | O personagem nasce no mundo com a aparência escolhida, e continua igual depois de sair e voltar | ☐ |
| 7 | **Desmaio:** no jogo, sem criatura solta, `PTDamageSelf 99999` no Cmd | O cartão "Você desmaiou" aparece, conta os segundos e some quando o treinador volta; o XP da barra cai um pouco (se havia XP) | ☐ |
| 9 | **Janela de saque:** derrotar um selvagem e interagir com o corpo; marcar linhas com clique e com o analógico direito | Janela de vidro ao lado do corpo, linha marcada em dourado, dinheiro em dourado, "Pegar tudo" amarelo. Não cobre a missão nem o minimapa | ☐ |
| 8 | **Números de dano:** bater num selvagem com golpe forte e com golpe fraco contra o tipo dele (fogo na planta, água na planta) | Número laranja maior com "!" e "Super eficaz"; número cinza menor com "Pouco eficaz"; vermelho no golpe neutro. Dá para ler de cima? O tamanho incomoda? | ☐ |

## Linhas tiradas da lista atual em 14/10

| Ordem | O que fazer | Esperado | Status |
|---|---|---|---|
| 0 | **(13/10) Mochila de tela cheia:** Esc > Mochila | Ocupa a tela toda: grade grande à esquerda, painel do item à direita com os botões de ação; o HUD (minimapa, botões do canto) não aparece nem pisca por cima; no controle o analógico direito anda pela grade | ☐ |
| 0 | **(13/10) Efeitos dos ataques:** usar os golpes de Criatura 004, Criatura 007, Criatura 001 e Criatura 016 num selvagem | Cada golpe mostra um efeito na cor do tipo (bola, jato, corte, anel, aura, escudo). Diga quais ficaram feios, fora do lugar ou não apareceram | ☐ |
| 0 | **(13/10) Janelas que fecham:** abrir Equipe, depois Golpes, depois Mochila (B), depois o Bestiário; apertar Esc | Só uma janela fica aberta por vez; toda janela tem um X no canto; Esc fecha a janela aberta e só abre o menu quando não há nenhuma | ☐ |
| 0 | **(13/10) Mochila sem itens gigantes:** abrir B e Start > Mochila, mandar itens para o depósito e voltar | Todo desenho de item cabe na célula; o que foi para o depósito some da mochila na hora; atrás da mochila de tela cheia o HUD some | ☐ |
| 0 | **(13/10) NPCs sem pose de cruz:** andar pela vila do L_Starter | Todos os NPCs ficam em pé com os braços para baixo, respirando, e viram para você. **Vi de perto na tela de criação; na vila vi de cima** | ☐ |
| 0 | **(13/10) Duas mochilas e o depósito de itens:** apertar B; abrir Start > Mochila; ir ao ponto de depósito | B abre a mochila pequena na lateral e dá para andar; pelo menu abre a de tela cheia com fundo escuro; no depósito aparecem dois painéis (depósito à esquerda, mochila à direita) e clicar manda o item para o outro lado. No controle a seleção anda pelos itens. **Sem arrastar ainda** | ☐ |
| 0 | **(13/10) Guardião da masmorra na vila:** na praça, ao lado do portão | Ele pergunta qual masmorra (Fogo, Água, Planta, Elétrico, Normal, Inseto) e a dificuldade, mostra a energia e leva você para a clareira | ☐ |
| 0 | **(13/10) Criar personagem sem modelos prontos:** `Tools\\dev\\Run-CreateScreen.ps1` (ou criar um personagem de verdade pelo Play.bat) | À direita: Camisa, Calça e Calçado, cada um com as peças e duas fileiras de cores; a coluna rola; o modelo muda na hora. Criar e entrar no jogo com o que escolheu. **Só vi as fotos; não criei um personagem de verdade** | ☐ |
| 0 | **(13/10) Menu de opções:** Start > Configurações | Qualidade e idioma mudam ao aplicar; "Balanço da câmera" desligado tira o tremor ao levar golpe. **Volumes e tamanho da interface ainda não fazem nada** (ficam guardados) | ☐ |
| 0 | **(13/10) Mochila em grade:** B | Abas de categoria, itens com desenho e quantidade; clicar abre o cartão (usar, mover, evoluir, item rápido 1 a 3). No controle continua a lista de antes, com a célula acesa | ☐ |
| 0 | **(13/10) Masmorras por elemento:** falar com o guardião da floresta (L_Starter) | Ele pergunta qual masmorra (Fogo, Água, Planta, Elétrico, Normal, Inseto) e depois a dificuldade; cada uma tem criaturas do elemento e dá o cubo do elemento | ☐ |
| 0 | **(13/10) NPCs parados em pose de cruz:** abrir o L_Starter no editor e dar Play com as três janelas, como você faz | Os NPCs ficam em pé numa pose de espera (braços para baixo), não mais em cruz. **Eu só vi isso num jogo com servidor e cliente, não no Play do editor** | ☐ |
| 0 | **(13/10) Entrada da masmorra:** no L_Starter, falar com o guardião da floresta e escolher "Mandar a minha criatura"; escolher uma dificuldade; depois testar "Agora não". Sem NPC: `PTDungeon Test 0 3` | Abre a janela com Fácil, Médio, Difícil e Extremo (com o nível de cada uma); ao escolher, o treinador some, você aparece na clareira como a criatura e as ondas vêm no nível escolhido; no fim você volta para onde estava, como treinador. **Não vi rodando depois desta mudança** | ☐ |
| 0 | **(12/10, masmorras) O guardião (não vi no mapa):** no L_Starter, com criatura, atravessar a rota até a floresta e ir para o norte (lado de cima) junto à entrada; falar com o guardião e escolher "Mandar a minha criatura" | Há um NPC ali (com a roupa do guarda); a conversa abre; ao aceitar, o treinador some, as ondas nascem à frente dele e a corrida segue como no comando. Diga se o lugar é ruim (árvores no caminho) | ☐ |
| 0 | **(12/10, masmorras) Uma masmorra:** com duas ou mais criaturas, `PTDungeon Test` num lugar aberto do L_Dev; lutar com os golpes | Três ondas em volta de você (a última é um Criatura 017), avisos "Onda 1 de 3" e "A última onda!"; se a criatura desmaia a próxima entra sozinha; no fim "+150 XP e um prêmio" e o treinador reaparece | ☐ |
| 0 | **(12/10, lista longa) Menu Start:** Esc (ou Start no controle, ou o botão do canto); passar o mouse; no controle, analógico direito e A; ir até a linha "Itens rápidos" e apertar | A tela do canvas com nome, nível, dinheiro e lugar; Equipe, Mochila e Bestiário abrem; os outros dizem "em breve"; cada toque num item rápido troca o item | ☐ |
| 0 | **(12/10, lista longa) Bestiário completo:** P (ou o azulejo do menu); clicar numa criatura vista e numa não vista; filtros | Grade com "???" no que você não viu, bolinha vermelha no capturado, página da criatura com imagem, tipo e evolução | ☐ |
| 0 | **(12/10, lista longa) Evoluir por nível e apelido:** `PTGiveCreature 16`, `PTSetTrainerLevel 18`, abrir Golpes nessa criatura e usar "Evoluir"; uma criatura com apelido solta | O Criatura 016 vira Criatura 017 sem pedra; abaixo do nível a linha só diz o nível; o apelido aparece em cima da criatura | ☐ |
| 0 | **(12/10, lista longa) Golpes de bônus (não vi rodando):** `PTGiveCreature 14` (Criatura 014), soltar, pôr Harden na barra e usar; `PTGiveCreature 16`, `PTSetTrainerLevel 6`, usar Agility | A criatura faz a animação do golpe em si mesma; com Harden apanha menos por 8 s; com Agility anda mais rápido por 6 s. Ainda não há efeito visual do bônus | ☐ |
| 0 | **Criação, de novo (noite):** `powershell -ExecutionPolicy Bypass -File Tools\dev\Run-CreateScreen.ps1`; escolher Feminino, passar pelos 7 penteados e pelos 5 conjuntos de roupa | A mulher começa de cabelo longo; "Casual" é suéter, saia e botas; nenhum penteado deixa a cabeça aparecendo; as roupas servem no corpo (olhar ombro, cintura e barra da saia) | ☐ |
| 0 | **NPCs:** no `L_Starter`, olhar o professor, o rival, a curandeira, o lojista, a mãe, o guarda e a moça do depósito | Cada um é uma pessoa com roupa e cabelo próprios, respirando parado; o contorno amarelo aparece ao chegar perto; conversar funciona como antes | ☐ |

## Decisões provisórias para revisar — sessão de 08/10/2026

- Pacote modular Unity: amostra mínima de corpos M/F, cabeça, camisa/calça; esqueletos novos isolados.
  Não habilitar criação/NPCs nem sliders por existência de assets/morphs. Validar bind pose e animação
  primeiro; a Unreal recuperou automaticamente a pose de quatro meshes masculinas.
- Região de olhos/sobrancelhas permanece no material da cabeça; nenhuma peça fictícia criada para
  completar abas. Cabelo rígido/acessório exige validação de encaixe. Android ainda requer atlas/merge/LOD.
- Pacote, extração e imports locais ignorados por caminhos específicos; /Game/_LocalModularCharacter
  não entra no cook. Ferramentas próprias versionadas; nenhuma Unity ou ferramenta nova instalada.

- Catálogo autorizado acrescenta 10 bytes aos 22 valores originais. IDs estáveis e replicação por
  propriedade mantidos; teste exige 22+10=32 (ADR-007). Não altera budgets.md nem certifica banda real.
- Sliders reservados ficam neutros (128); só altura atua 0,92–1,08. Entrada de cone da engine é teste,
  não arte final. Rotação importada por argumentos nomeados; assets reimportados e teste nativo aprovado.
- View cancelado não abre Bestiário; release duplicado não reabre. Native DeviceCoverage/ViewGesture passaram;
  controle e toque físicos continuam avaliação manual.
- Respeitada a recusa de UI Unreal: build/import/testes/capturas pelo pipeline CLI após o proprietário
  encerrar editor. Bloqueios de PID anteriores são históricos, não impedimento atual.
- Capturas unattended usam `-PTCulture=pt-BR` por padrão; opção ShotCulture permite inglês. Não altera
  cultura dos testes normais ou do jogo do usuário.
- Fixture SQL usa mundo temporário isolado. SQL anterior 71/0 preservado como histórico; não simular
  credenciais nem usar tokens privados para substituir a conta de teste ausente.
- Canvas tem HTML/CSS, mas support.js ausente. Comparação visual é estrutural com referências fornecidas,
  sem alegação de render do canvas ou comparação pixel a pixel.
- Fila completa preservada em `docs/fila.md`; nenhuma funcionalidade grande acrescentada.

<details>
<summary>Arquivo histórico dos testes visuais (não é a fila curta atual)</summary>

## O que você precisa testar à mão (21/10)
A lista em ordem, com o que fazer em cada um, está também em [`docs/resumo-semana-2026-10-08.md`](resumo-semana-2026-10-08.md).
**Só o que precisa de olho ou de controle.** Tudo o que a máquina consegue conferir é conferido por ela e não aparece
mais aqui (regra sua de 10/10); o registro fica em [`docs/testes-automaticos.md`](testes-automaticos.md): nenhuma
verificação automática está falhando. Como preparar o teste: seção "Como preparar", mais abaixo.
**Faça com teclado+mouse e com o controle** (e no toque, quando a linha tiver botão de toque).

| # | O que fazer | Esperado | Por que é manual | Status |
|---|---|---|---|---|
| 00000 | **Ver primeiro: a HUD igual à tela 2.1 (acabamento de 21/10).** No editor, Play em qualquer mapa. Abra ao lado `docs/UI/telas/Main.dc.html`. Solte a criatura (F1), lute, gaste MP, deixe-a apanhar. `PTGiveItem 10 12`, `PTGiveItem 1 5`, `PTGiveItem 4 8`, `PTGiveXp 45`. Use a poção com **R** e a baga com **7** (controle: **R3** e **LT + X**). Clique no botão redondo do canto do orbe. Clique em Mapa e em Menu. Olhe a recarga de um golpe. | **Orbe:** uma esfera com volume, o **desenho da criatura recortado em círculo**, e um **anel liso** em duas metades (vida à esquerda, MP à direita) que esvazia. **3 golpes de cada lado** em arco; o 1 com um **cadeado**; a recarga é uma **fatia escura que vai sumindo** com os segundos em cima. **Ao lado do orbe:** nível e XP do treinador. **Embaixo:** bola, poção e baga **com o desenho de cada uma**, "×12", e a tecla (Q, R, 7, 8); R usa a poção e 7 usa a baga na criatura. O botão do canto mostra o **desenho do treinador** e troca o orbe. Mochila, Mapa e Menu são **botões de ícone**; Mapa e Menu abrem uma caixa **"Em breve"**. O que ainda difere do desenho está em `docs/resumo-semana-2026-10-08.md` (seção 4): diga o que mais incomoda. | É de olho: é o seu desenho. | ☐ |
| 00001 | **A barra da equipe igual à tela 2.1 (20/10).** Tenha 2 ou 3 criaturas (`PTGiveCreature 1`, `PTGiveCreature 7`); solte uma, troque, deixe uma desmaiar. | Pílulas à esquerda, no meio da altura: **o desenho da espécie num círculo da cor do tipo**, o nome, **"ATIVO" em dourado** na que está fora (mais larga, borda dourada), **"DESMAIADO"** na desmaiada (cinza, apagada, sem clique), barra fina de vida (verde, amarela, vermelha). Embaixo, a dica de como trocar. Clicar na que está fora recolhe. | É de olho. | ☐ |
| 00002 | **O pacote de personagem (opcional).** Voltou o treinador antigo. Para ver o pacote de novo: no console `pt.LocalTrainerPack 1` e depois `PTSetBody 2` e `PTSetBody 1`. | Com 0 (padrão): o treinador de antes. Com 1: os modelos do pacote. Se quiser, diga exatamente o que o cabelo fazia (ficava para trás ao andar? fora do lugar?). | Só olho vê. | ☐ |
| 0000 | **Ver primeiro: prédios sem teleporte (18/10).** No editor, abra `/Game/TamerOnline/Maps/L_Starter` e Play. Ande até o prédio de teto dourado ao norte (o laboratório) e entre pela porta; saia; faça o mesmo na casa de teto vermelho, a noroeste. | A **porta abre sozinha** quando você chega perto e você **entra andando**, sem tela de transição. Dentro, o **telhado some** e você vê a sala (a mesa das três bolas, o professor, o rival; na casa, a mãe, a cama e o baú). Ao sair, o telhado volta. Diga se o tamanho das salas, a porta e o telhado estão bons. | Só olho vê a porta e o telhado funcionando. | ☐ |
| 0001 | **Captura com mira e de uma chance só (18/10).** `PTGiveItem 10 10`; derrote duas ou três selvagens perto uma da outra. Aperte **Q**: o cursor vira a bola. Clique num dos corpos. Depois teste: Q e clique no chão; Q e Q de novo. Use `PTForceCapture 2` para a bola quebrar. No controle, RB lança direto no corpo em foco. | Com Q o canto de baixo escreve **"Clique numa criatura desmaiada"** em dourado e o cursor é a bola. O clique lança **no corpo que você escolheu**. Clique no chão ou Q de novo: a bola é guardada, nada é lançado. Quando a bola quebra: **"A bola quebrou! X escapou."** e **o corpo some** (não dá para tentar de novo). Ao lançar a bola o saque daquele corpo é perdido. | É de mouse e de olho. | ☐ |
| 0002 | **Dois consertos (18/10).** Fale com o vendedor, compre algo e saia andando com a caixa aberta. Solte a criatura clicando nela na barra da equipe e clique nela de novo. | A caixa de conversa **fecha sozinha** depois de uns passos. O segundo clique na barra da equipe **recolhe** a criatura. | Era o que você viu; confirme. | ☐ |
| 000 | **Ver primeiro: as missões (novo em 17/10).** No editor, abra `/Game/TamerOnline/Maps/L_Starter` e Play (ou `Play.bat` com um personagem novo). Olhe embaixo do minimapa. Fale com o professor no laboratório, escolha o inicial, saia pelo portão a leste, derrote 5 selvagens. Compre uma Poção na loja e fale com a mãe com a Poção na mochila. Capture uma selvagem. | Embaixo do minimapa: um cartão **PRINCIPAL** (dourado) com "O professor está esperando" e, depois do inicial, um **SECUNDÁRIA** (azul). A cada passo: aviso **"Missão concluída"** à direita, a recompensa chega (XP na barra, bolas no canto, poções na mochila, dinheiro) e a próxima missão aparece. "Selvagens agitados" mostra **1/5, 2/5...** com uma barrinha. A mãe fica com a Poção e paga. Conquistas avisam em roxo ("Primeiros passos", "Peguei!", "Primeira compra"). Diga se os nomes, as recompensas e o ritmo estão bons. | É de jogar: as regras a máquina conferiu. | ☐ |
| 001 | **A caixa de conversa nova (17/10).** No `L_Starter`, fale com o professor, com a mãe e com o vendedor (compre algo); escolha o inicial e digite um apelido. Com o controle: analógico direito escolhe, A responde. Compare com `docs/UI/telas/Dialogue.dc.html`. | Uma **caixa escura de cantos redondos** embaixo, com o **nome de quem fala numa placa dourada**, o texto e as respostas em **linhas com borda fina**; a resposta sob o mouse (ou a escolhida no controle) fica **dourada**. A caixa de digitar usa a letra do jogo. Ainda **sem o retrato** de quem fala. | É de olho: é o seu desenho. | ☐ |
| 00 | **Ver primeiro: o jogo em português e as fontes (novo).** No editor, Play em qualquer mapa (ou `Play.bat`). Leia a HUD, fale com um NPC do `L_Starter`, abra a mochila (B) e o painel de golpes (K). Na tela de login (`PTLogin` ou `Play.bat`), clique na linha "Idioma" e clique de novo. | Tudo em **português, com acentos**: "Mochila", "Dinheiro", "Sim, por favor", "Esqueci a senha". As letras são as do desenho (Barlow nos textos, Teko no nome da criatura e no título, JetBrains Mono nos números pequenos). A linha de idioma troca tudo para inglês na hora e volta. Nomes de espécies, golpes e NPCs: diga o que quer traduzido ou com outro nome. Diga também se alguma frase ficou estranha. | É de olho: é o seu idioma. | ☐ |
| 01 | **XP e nível (novo).** No editor, abra o `L_Starter`, Play, pegue o inicial e derrote selvagens na rota (ou, em qualquer mapa, `PTGiveXp 250`). Olhe o canto de baixo, à esquerda. | Uma **pílula** com o nível num disco dourado e "Treinador · 45 / 100 XP · 45%"; uma **barra fina dourada** ao longo do pé da tela que enche. Cada selvagem derrotada soma XP (uns 35 a 50 das fracas); ao completar, o nível sobe e a barra recomeça. A criatura que estava fora ganha o XP dela (a cada 1500, um ponto de melhoria de golpe no painel K). Diga se o ritmo está bom: 3 abates para o nível 2. | A conta a máquina conferiu; **o ganho de XP ao derrotar dentro do jogo só você vê** (a bateria roda com ele desligado). | ☐ |
| 0 | **Ver primeiro: a HUD do canvas (cresceu em 17/10).** No editor, Play no `L_Starter` (ou em qualquer mapa); solte a criatura (F1), lute, deixe-a apanhar; `PTGiveXp 300`; `PTAnnounce 1 "Hordas às 20:00"`; saia da vila pelo portão. Clique em Mochila, Golpes e Bestiário no canto. Com o controle ligado, olhe as teclas. Compare com `docs/UI/telas/Main.dc.html`, `Alerts.dc.html` e `LevelUpMini.dc.html`. | **Em cima, à direita:** um **minimapa redondo** (você é a agulha azul; selvagens em vermelho, pessoas em dourado, a sua criatura em azul claro) e embaixo o **nome do lugar** ("Vila Inicial", "Rota 1"). Ao trocar de lugar, o **nome aparece grande** no meio por uns segundos. **Embaixo, à direita:** os botões **Mochila, Golpes, Bestiário** com a tecla (B, K, P; no controle Start, L3, View) e, quando você tem bola, a bola e a quantidade. O anúncio aparece numa **faixa no topo** com a etiqueta EVENTO. Embaixo: a faixa de vidro com os golpes, o orbe com o arco que esvazia, a pílula de nível e o cartão "SUBIU DE NÍVEL!". Diga o que está diferente do desenho. | É de olho: é o seu desenho. | ☐ |
| A | **Ver primeiro: entrar no jogo de verdade (novo).** 1) Feche a Unreal. 2) Dois cliques em `C:\games\TamerOnline\Tools\dev\Start-DevServer.bat` e espere a linha `Server registered in the backend` na janela preta (deixe aberta). 3) Dois cliques em `C:\games\TamerOnline\Tools\dev\Play.bat`. 4) Entre, escolha o mundo, crie um personagem, clique em **Play**. | O jogo abre **na tela de login**, sem comando. Depois do Play você nasce no `L_Starter` com **o nome do personagem em cima da cabeça**. Um personagem novo **não tem criatura** (ela vem do professor: linha C, quando existir). Se a conta nova não entrar, falta clicar no e-mail de confirmação (ou desligar a confirmação: dúvida 3 do README). | É de olho; e o e-mail só você recebe. | ☐ |
| B | **Fechar e voltar (novo).** Jogando pelo `Play.bat` (linha A): capture uma criatura (ou `PTGiveCreature 4`), pegue itens, ande até outro lugar. Feche o jogo e abra de novo. Depois, com o jogo aberto, feche a janela preta do servidor de repente, abra o servidor e o jogo de novo. | O jogo abre **já logado** (não pede senha). Ao entrar, as criaturas, os itens, o dinheiro e o Bestiário estão lá, e você nasce onde parou. Depois de derrubar o servidor, a criatura capturada continua lá (itens e dinheiro pegos no último minuto podem não estar: eles são salvos a cada 60 s e ao sair). | A máquina já conferiu os números; falta você sentir se é assim que quer. | ☐ |
| C | **Laboratório, inicial e rival (mudou em 14/10).** `Play.bat` com um personagem novo, ou no editor: `/Game/TamerOnline/Maps/L_Starter` e Play. 1) Tente sair pelo portão a leste. 2) Vá ao prédio de teto dourado e **entre andando pela porta** (18/10: não há mais teleporte). 3) Dentro: fale com o professor (ele responde perguntas), escolha "I came for my first creature", escolha um dos três, **digite um apelido** (ou deixe vazio) e confirme. 4) Fale com o rival, à direita. 5) Saia pela porta e saia da vila. | 1) O jogo te devolve e avisa. 2) Você entra na sala com a mesa das três bolas. 3) A caixa de conversa mostra as respostas; o apelido aparece no nome da criatura; apelido com número é recusado na própria caixa. 4) O rival diz qual criatura pegou (a que vence a sua). 5) O portão deixa passar. | É de olho e de jogar. | ☐ |
| D | **A loja da vila (novo).** No `L_Starter` (editor ou `Play.bat`): a casa de teto azul a sudeste tem uma banca na frente e o vendedor. Antes, consiga dinheiro (derrote selvagens e saqueie, ou `PTGiveMoney 500`). Fale com ele (agora ele conversa: escolha "Let me see what you have"); compre 5 Potions; veja a segunda página ("More..."); venda 2; tente comprar sem dinheiro; afaste-se com a caixa aberta e tente comprar. | A caixa mostra **Buy / Sell / Leave** e o seu dinheiro. Comprar: lista com preço, depois x1 / x5 / x10. Depois de cada pedido ela diz o que você comprou ou vendeu e quanto sobrou; os itens aparecem na mochila (B). Vender paga a metade. Sem dinheiro: "You don't have enough money for that." Longe: "Come closer to the counter." | É de olho e de jogar (as contas a máquina já conferiu). | ☐ |
| E | **Casa, conversas e placas (novo).** No `L_Starter`: entre na casa de teto vermelho a oeste do laboratório (a sua); fale com a mãe; abra o baú ao lado da cama. Fale com o curandeiro e com o guarda do portão. Leia as placas. Saia do jogo e volte (pelo `Play.bat`) e tente abrir o baú de novo. | A mãe oferece descanso (cura) e um conselho. O curandeiro **pergunta antes de curar** e dá para dizer não. As placas dizem o que é cada lugar. Depois de sair e voltar, o baú **continua aberto** ("There is nothing more to do here"). | É de olho e de jogar. | ☐ |
| F | **Tela de login pelo controle e pelo toque (novo).** `Play.bat`, com o controle: ande pelas linhas com o analógico direito, aperte A numa caixa de texto; digite com o teclado que aparece (analógico direito anda, A digita, "done" fecha). Com o mouse, clique nas teclas. Teste também "I forgot my password" com um e-mail seu. | O teclado na tela aparece embaixo das caixas e escreve nelas; a linha em que o controle está fica amarelada. "Esqueci a senha" manda um e-mail do Supabase com o link. | É de olho, de controle, e o e-mail só você recebe. | ☐ |
| G | **Controle: A é o golpe 1 (mudou em 14/10).** No editor (PIE), com o controle: lute e aperte A, Y, X, B; segure LT e aperte de novo. Chegue perto de um NPC e aperte A; numa conversa, escolha com o analógico direito e responda com A. | A = golpe 1, Y = 2, **X = 3**, B = 4; com LT: 5, 6, 7, 8 na mesma ordem. Perto de algo usável e fora de combate, A interage; numa caixa aberta, A responde. | Dispositivo físico. | ☐ |
| H | **O mapa novo.** No editor, abra `/Game/TamerOnline/Maps/L_Starter` e aperte Play. Ande da vila até a floresta; fale com o NPC de cura e com o do depósito; lute na rota. | Vila com casas, poço, o laboratório, a loja e cinco NPCs; portão a leste; rota com grupos de selvagens de espécies diferentes; uma margem com Criatura 129; lago em que não dá para entrar; floresta com bosques e uma clareira com selvagens; rocha em volta de tudo. É de blocos e cores lisas: diga o que mais incomoda. | É de olho e de jogar. | ☐ |
| 2 | **Ficar / Voltar e a barra da equipe:** solte a criatura, aperte **G** (controle: **LT + RT**; toque: "Stay"), ande uns 8 m, aperte de novo. Depois mande um golpe num alvo e olhe a barra da equipe. | Ela fica; depois volta, **mesmo com um alvo selecionado**. Na barra da equipe, a criatura solta mostra "Staying" (azul) parada e "Attacking" (vermelho) enquanto bate sozinha. | A lógica passou; falta ver na tela e sentir no controle. | ☐ |
| 3 | **Controle de verdade:** X/Y/A/B, **LT + X/Y/A/B (golpes 5 a 8)**, RT, LT + RT, D-pad ↑↓ e ←, RB, **LT + RB (troca a bola)**, LB; mochila e painel de golpes abertos (analógico direito e D-pad ←). | Cada botão faz o que a tabela de controles do README diz; com LT segurado os quatro botões viram 5 a 8 (e não disparam o 1 a 4 junto); LT + RB troca a bola sem lançar. | Dispositivo físico. | ☐ |
| 4 | **Uma luta olhando:** parceiro contra uma selvagem, andando em volta; `PTStatusTarget Poison` e `Paralysis`. | Os dois ficam de frente um para o outro; tremor curto de câmera a cada golpe; a criatura pisca branco; "[PSN]" e "[PAR]" no nome com os números flutuando. | É de olho. | ☐ |
| 5 | **Uma captura olhando:** `PTGiveItem 10 10`, `PTForceCapture 2` e depois `1`, **Q** / **RB** / "Ball" num corpo. | Arco da bola, o corpo se desfaz para dentro dela, balança, luz **vermelha** (quebrou) e **verde** (capturou). O corpo desmaiado fica sem nome e sem barra. | É de olho. | ☐ |
| 6 | **Marcas no chão:** `PTEquipMove 7 3` (círculo); com Criatura 006, `PTEquipMove 6 3` (cone) e `PTEquipMove 8 4` (linha). | Círculo, triângulo e faixa vermelhos antes do golpe, do tamanho do alcance. | É de olho (eu só vi o círculo). | ☐ |
| 7 | **Corpos e criaturas paradas:** deixe um corpo ficar até sumir; olhe as criaturas vivas nos presets Low e Epic. | O corpo se desfaz em pontinhos no fim; as vivas estão sólidas, nada pontilhado. | É de olho. | ☐ |
| 8 | **Shiny:** `PTForceShiny 1`, `PTSpawnCreature 4`, `PTForceShiny 0`; capture e solte. | Dourada e com "(Shiny)" no nome, antes e depois de capturada; as normais continuam iguais. | É de olho. | ☐ |
| 9 | **Janela de saquear:** marque uma linha; ande para longe com a janela aberta; com o mouse, botão direito num inimigo vivo com a janela aberta. | "[x]" na linha (no controle, a linha escolhida mais clara); a janela fecha sozinha; o parceiro ataca e o saque não é pego. | É de olho e de mouse. | ☐ |
| 10 | **Painel de golpes (K / L3 / "Moves"):** mude um golpe de espaço com a criatura fora; "next creature >". | A criatura é recolhida e sai com a barra nova; o painel troca de criatura; o espaço 1 aparece dourado e afastado. | É de olho. | ☐ |
| 11 | **Evolução e depósito com a criatura fora:** use a Fire Stone com ela solta; guarde no `Npc_TestDepot` a criatura que está fora. | Ela volta para a bola com um clarão e sai evoluída; ao guardar, volta para a bola e vai para o depósito. | É de olho. | ☐ |
| 12 | **Mini-chefe e Capitão Shadow:** na zona de teste derrote 3 da mesma espécie e continue até 6 (ou `PTSpawnCreature 4 1 2` e `4 1 3`). | No 3º nasce o "(Mini-boss)", no 6º o "Shadow Captain": maiores, atacam ao ver, a bola diz que não pode. | A regra passou; nascer na zona e o tamanho são de olho. | ☐ |
| 13 | **Líder queima o treinador:** sem parceiro, deixe um `PTSpawnCreature 5 1 1` te atacar. | Às vezes você fica queimado e perde vida por alguns segundos. | É sorteio: precisa ver acontecer. | ☐ |
| 14 | **Selvagem perseguindo:** fuja até ela desistir. | Olha para você enquanto persegue; ao desistir vira e anda para casa de frente. | É de olho. | ☐ |
| 15 | **Clima por bioma, HUD menor e cursores:** ande pelas três faixas do L_Dev; passe o mouse numa selvagem e num baú. | Fantasma roxo e escuro, vulcão avermelhado, neve clara e fria; textos pequenos; cursor de espada e de mão (35 % menores). | É gosto seu. | ☐ |
| 16 | **Números ×10:** uma luta de Criatura 004 contra Criatura 004 e uma Poção. | Os números conferem (900 de vida, Poção 400, ~12 s): o que falta é você dizer se quer maiores. | É decisão sua. | ☐ |
| 17 | **Seleção (o bug que você viu):** ande perto de criaturas selvagens com o controle, sem apertar nada; depois aperte um golpe (X) olhando para uma. | Nenhuma criatura fica marcada sozinha. O golpe marca a da frente e o parceiro ataca (ela revida). A seleção fica até ela desmaiar ou você se afastar. | A regra passou; preciso que você confirme que era isso que incomodava. | ☐ |
| 18 | **Leitura e decisões:** `docs/gdd/mundo.md` (§0, §13, §14), as "Decisões provisórias" abaixo e as dúvidas do README. | Aprovar ou pedir mudança. | É decisão sua. | ☐ |
| 19 | **Barra de golpes com ícone de tipo (novo):** solte a criatura e olhe a barra. | Um ícone pequeno do tipo do golpe ao lado do número de cada espaço (fogo no Ember, normal no Scratch). | É de olho. | ☐ |
| 20 | **Mini-chefe com drop próprio (novo):** `PTSpawnCreature 4 1 2`, derrote com o parceiro e abra o saque. | Além do saque comum e do de Líder, vêm Poções e Capture Orbs garantidas. | A regra passou; ver a janela é de olho. | ☐ |
| 21 | **(Cancelado em 20/10: a barra voltou a 6 golpes, linha 00000.)** | | | ☐ |
| 22 | **Trocar a bola (novo):** `PTGiveItem 10 5`, `PTGiveItem 11 5`, `PTGiveItem 12 5`; aperte **Z** (controle: LT + RB; toque: "Next ball") e lance num corpo. | Embaixo da barra da equipe: "Ball: Capture Orb x5", depois Great, Ultra, e volta. A bola lançada é a escolhida (o contador dela cai). | É de olho. | ☐ |
| 23 | **Cursores (novo, só no mouse):** passe o mouse numa selvagem com e sem criatura solta; num NPC de conversa; num corpo desmaiado com e sem bola na mochila. | Espada com criatura solta, **bloqueado** sem; **balão de fala** no NPC; **bola** no corpo quando você tem bola, mão quando não tem. Todos 35 % menores. | É de olho. | ☐ |
| 24 | **Anéis:** no controle, ande perto de selvagens sem apertar nada; solte a sua criatura; mande um golpe e olhe o anel do alvo. | Anel de **foco** embaixo da criatura que um golpe pegaria (some quando ela vira o alvo); **nenhum anel embaixo da sua criatura** (tirei, como você pediu); o anel do alvo **pulsa** enquanto a sua criatura bate sozinha. | É de olho. | ☐ |
| 25 | **Painel de golpes com ícone de tipo e mini-chefe com golpe extra (novo):** abra o painel (K); `PTSpawnCreature 4 1 2` e lute. | Ícone do tipo antes do nome de cada golpe; o mini-chefe Criatura 004 usa um golpe a mais (Fire Spin) além de Scratch e Ember. | É de olho. | ☐ |
| 26 | **Site (novo):** abra `docs/site/index.html` no navegador. | A página abre inteira; no lugar da criatura 3D aparece "O modelo 3D da criatura não acompanha esta cópia do site." | É de olho. | ☐ |


</details>

## Os seus testes de 08/10: o que passou, o que eu corrigi e o que falta retestar
Você testou o M2 (S1 a S8 e os blocos), o M3 e parte do M4. **Tudo o que você deu como ok saiu deste arquivo.**
O que você apontou:

| # | O que você viu | O que era | O que eu fiz | Reteste |
|---|---|---|---|---|
| 1 | Criatura 006 dado por comando não saía (S2); a criatura evoluída não saía da bola (bloco 1b) | O nível do treinador estava abaixo do mínimo da espécie. O servidor recusava certo, mas **sem dizer nada** ao jogador (contava como pedido inválido) | Agora aparece "Your trainer level is too low for that creature." e o parceiro que estava fora não é recolhido à toa | `PTGiveCreature 6`, tente soltar (F2): aparece o aviso. `PTSetTrainerLevel 36` e solte de novo: sai. ☐ (bateria: passou em 09/10) |
| 2 | A barra da equipe às vezes não trocava (bloco 7) | A troca tem 5 s de espera e clicar numa criatura desmaiada era recusado, as duas coisas **sem aviso** | Avisos na tela: "Wait a moment before swapping again." e "That creature is fainted." | Troque duas vezes seguidas (F1, F2, F1) e clique numa desmaiada: aparecem os avisos; depois de 5 s troca. Teclado, clique na barra e controle. ☐ (bateria: passou em 09/10) |
| 3 | O corpo desmaiado ficava com o nome e a barra de vida | Faltava esconder | O corpo fica sem nome e sem barra | Derrote uma selvagem: só o corpo no chão. ☐ |
| 4 | `PTSpawnCreature` duas vezes: as duas nasciam no mesmo lugar | O comando sempre usava o mesmo ponto à frente | Se o lugar está ocupado, a nova nasce ao lado, em volta de você | `PTSpawnCreature 4 1 1` duas vezes: dois Líderes lado a lado. Depois disso dá para testar o **sumiço por distância** (S7 item 8): afaste-se ~60 m e volte. ☐ |
| 5 | `PTListTeam` no jogador 2 mostrava a equipe do jogador 1 | No editor, com várias janelas, o console pode responder pela outra janela. Não é a equipe que vaza: é o comando que roda na janela errada | A linha agora diz de quem é: "Team of <nome>: N creature(s)" | Rode nas duas janelas e confira o nome. Se o nome for o do jogador 1 na janela 2, o console do editor é que está na janela errada (clique dentro do jogo antes do `). ☐ |
| 6 | "Dar criatura" mostrou 2 criaturas em vez de 1 | O jogador já começa com um Criatura 004; o texto do teste estava errado | Nada a corrigir no jogo | — |
| 7 | A criatura de teste (S2 teste 5) não mostrou a barra cheia e chegou a HP 0 | É a `Creature_SelectTest`, um boneco do M1 parado no mapa, que as selvagens novas tornaram desnecessário. "Stuck and failed to move" é ela presa no próprio lugar | Não mexi: a bateria ainda a usa num passo. Fica como pendência trocar o passo e tirar o boneco | — |
| 8 | Criatura 004 com Cut, Rock Smash, Headbutt e Dig | **Não são golpes de luta.** São as *capacidades de campo* (F12): o que a espécie pode fazer no mapa (cortar arbusto, quebrar pedra...), como os HMs. Os golpes do Criatura 004 são só Scratch e Ember (mais Fire Spin e Rest por nível) | Não tirei. É a dúvida 1 do README: se você não quer que o Criatura 004 corte e cave, é uma coluna do CSV | — |
| 9 | Validate Assets (S2 teste 7) | Você não rodou | A bateria roda a validação dos dados de criatura a cada execução (testes `PT.Editor.*`) e passa | — |
| 10 | Vida baixa: "o legal de um MMO é vida grande e dano alto" | Decisão de balanceamento | Ver as decisões de 08/10 logo abaixo | — |
| 11 | Arte estilizada: não gostou (água feia, vazio, texturas repetidas, sombra escura) | Decisão de arte | Ver as decisões de 08/10 logo abaixo | — |

## Decisões provisórias para revisar (21/10)
- **Teclas 7 e 8 = itens rápidos 3 e 4** (resposta sua). No controle usei **LT + X e LT + B** (os botões que eram os
  golpes 7 e 8); você escreveu "LT + A / LT + B", mas LT + A é o golpe 5. Está nas dúvidas do README.
- **A poção dos itens rápidos é a do R** (o jogo escolhe: vida se a criatura está ferida, senão mana). O número ao
  lado conta as Poções comuns.
- **Baga Oran** (item novo, id 4): cura 150 de vida, vale 20, empilha 20. Números provisórios. Ainda não é vendida
  nem cai de selvagem: só por `PTGiveItem 4 n`.
- **Ícones de mochila, mapa, menu, cadeado e treinador foram desenhados por script**, copiando o traço do canvas (o
  pacote de arte não tem esses arquivos). Se você tiver os seus, é só trocar os PNG em `Art/UI/Icons/Line/`.
- **Mapa e Menu abrem uma caixa "Em breve"** (a caixa de conversa do jogo), sem tecla.
- **O anel do orbe tem pontas retas**, e o espaço vazio não tem borda tracejada.

## Decisões provisórias para revisar (20/10)
- **Ícone da criatura:** usei o desenho oficial grande (o mesmo do retrato) reduzido para 128 px, e não os ícones
  pequenos em pixel da pasta: ao lado do visual do canvas os de pixel destoavam. É uma linha do script para trocar.
- **A pasta dos sprites chama-se `docs/maps/sprits`.** O script procura `sprits`, `Sprites` e `sprites`.
- **Teclas 7 e 8 e LT + X / LT + B não fazem nada** agora. Diga o que quer nelas.
- **Sem criatura fora, a barra continua na tela** com o orbe mostrando o treinador (antes a barra sumia).
- **O botão do canto do orbe mostra uma letra** (a inicial de quem aparece ao clicar), não um desenho.
- **Poção nos itens rápidos:** mostra só a quantidade; usar por ali ainda não existe.
- **Mapa e Menu aparecem apagados**; os botões Golpes e Bestiário saíram do canto (continuam nas teclas K e P).
- **Tamanho das letras:** o canvas dá pixels e a Unreal usa pontos; converti (px x 0,75) na barra e na barra da equipe. As
  outras telas feitas antes ainda usam os tamanhos antigos, um pouco maiores.
- **Catálogo de partes do personagem não foi feito:** o treinador antigo é uma malha só (não tem cabeça nem cabelo
  separados). Preciso saber de onde vêm as partes para o catálogo ter o que guardar.

## Decisões provisórias para revisar (19/10)
- **O pacote de personagens fica só no seu PC** (fora do git), porque não veio arquivo de licença junto. No jogo de
  outra máquina o treinador continua o boneco cinza.
- **Corpo 1 = masculino, corpo 2 = feminina alta.** A feminina baixa do pacote ficou de fora (o catálogo tem dois corpos).
- **Roupa padrão escolhida por mim:** cabeça clara, moletom, calça jeans, tênis, cabelo curto (ele) e médio (ela).
- **Não usei o criador de personagem do pacote** (é um Blueprint com tela própria; a regra do projeto é C++). Usei só
  as peças e a animação dele. A tela de criação com escolha de rosto, cabelo e roupa é o bloco 5.
- **Com o modelo do pacote, as roupas e tinturas do catálogo do jogo não aparecem** (foram feitas para o boneco cinza).
- **Triângulos:** o masculino montado passa do orçamento (24,8 mil contra 20 mil); a feminina está no limite (20,4 mil).
  Para o teste no PC deixei assim.

## Decisões provisórias para revisar (18/10)
- **A porta é só visual:** abre sozinha e nunca bloqueia (nem jogador, nem criatura). Porta trancada, quando existir,
  será outra coisa (uma parede que some com a chave).
- **O telhado some só para quem está dentro.** Quem está fora continua vendo o telhado, mesmo com gente dentro.
- **Tamanho dos prédios:** laboratório 9 x 6,4 m por dentro, casa 7 x 5,6 m. As casas do curandeiro e do depósito
  mudaram de lugar para caber (curandeiro a oeste da praça, depósito a nordeste).
- **A mira da bola usa o cursor da bola** que já existia (não há um desenho de mira no pacote). No controle e no toque
  a bola continua indo no corpo em foco.
- **Saquear e depois capturar o mesmo corpo dá as duas coisas: aprovado por você em 19/10**, fica assim.
- **A caixa de conversa fecha a 2,5 m** de onde abriu.
- **Personagem salvo dentro de uma sala antiga** nasce no começo do mapa (a sala não existe mais).

## Decisões provisórias para revisar (17/10)
- **A caixa de conversa não tem o retrato** de quem fala (o desenho tem): precisa de uma imagem do personagem do
  próprio jogo, que ainda não existe. A caixa é mais estreita que a do desenho (760 de 1180) para não cobrir a luta.
- **Missões são linhas do `DefaultGame.ini`** (`[/Script/PTGameplay.PTQuestSettings]`), não um CSV com asset: a lista
  é pequena. As missões **abrem sozinhas** em cadeia (não há "aceitar" nem "entregar" num NPC ainda).
- **Recompensas provisórias:** professor 30 XP; inicial 60 XP e 5 Esferas de Captura; sair da vila 60 XP e 3 Poções; 5 derrotas
  150 XP e 300 de dinheiro; poção da mãe 80 XP e 200; primeira captura 100 XP e 3 bolas. Conquistas pagam dinheiro,
  bolas ou um pouco de XP.
- **O rastreador mostra só duas missões** (a principal e uma secundária) e fica embaixo do minimapa; os avisos descem.
- **Missões salvas sem mexer no banco:** a concluída é uma marca do personagem, a contagem vai junto das marcas.
- **O minimapa é um radar de pontos**, sem o desenho do chão: o chão precisa de uma captura do mapa, que vem com a
  tela do mapa. Alcance: 30 m (`MinimapRange`).
- **Os botões do canto são Mochila, Golpes e Bestiário** (o desenho tem Mochila, Mapa e Menu): só pus botão para tela
  que existe. Mapa e Menu entram quando as telas existirem.
- **Itens rápidos: só a bola** (nome, quantidade e tecla), no canto de baixo à direita, e não embaixo da barra de
  golpes como no desenho. Poção por atalho ainda não existe no jogo.
- **Nomes de lugar provisórios:** "Vila Inicial", "Rota 1", "Campo de testes" (`PTWorld.csv`, chaves `Zone.*`).
- **Anúncio do servidor** hoje só sai por comando de equipe (`PTAnnounce tipo "texto"`; 0 servidor, 1 evento,
  2 manutenção, 3 GM), fica 10 s e não corre de lado como no desenho.
- **Avisos laterais:** no máximo 4, 6 s cada. Hoje só "Novo correio" usa; missões e conquistas vão usar.

## Decisões provisórias para revisar (15/10)
- **Da HUD do canvas ficaram de fora:** buffs, itens rápidos, botões de sistema, minimapa, e as telas de interação,
  números de dano, saque, alertas e anúncios. As capturas em 21:9, 4:3 e 20:9 também: o script só captura em 16:9.
- **O arco de vida do orbe é feito de 40 pedacinhos** (sem material): esvazia do fim para o começo.
- **Letras do controle nas teclas:** "A, Y, X, B" e "LT A, LT Y, LT X, LT B" (texto, ainda sem os ícones coloridos).
- **XP:** o treinador tem o nível e o XP. **A criatura continua sem nível** (era a decisão do projeto: o nível do
  treinador é que a fortalece). Ela guarda o XP dela e, a cada 1500, ganha 1 ponto de melhoria de golpe. É a dúvida 3
  do README: se você quer nível de verdade na criatura, muda bastante coisa.
- **Números de XP (chute meu):** abate = 5 % da vida da vítima (Criatura 004 45); nível 2 pede 100; o nível 99 pede
  60.000; a soma até o 99 dá uns 1,8 milhão. Tudo em `Tools/unreal/data/trainer_xp.csv` e no `DefaultGame.ini`.
- **Sem aviso de "subiu de nível" na tela por enquanto** (é a tela 2.6, que vem com o resto da HUD).
- **Idioma sem a ferramenta de tradução da Unreal:** o inglês fica onde estava e cada outro idioma é uma pasta de
  arquivos CSV (`Content/Localization/StringTables/pt-BR/`). Para corrigir uma frase, edite a linha da chave nesse
  arquivo. Para traduzir uma chave nova, acrescente a linha (o teste falha se faltar).
- **Nomes de espécies e de golpes ficaram em inglês** (Criatura 004, Ember): são nomes próprios. Os itens eu traduzi
  ("Poção", "Esfera de Captura", "Pedra do Fogo"): se preferir os nomes em inglês, é só trocar no CSV.
- **Nomes provisórios em português:** "Professor Arruda", "Vila Inicial", "Mãe", "Enfermeira", "Vendedor".
- **Status curtos:** QUE (queimado), VEN (envenenado), PAR (paralisado).
- **No editor, o jogo aparece em português mas a Unreal continua no idioma dela.** A bateria e os testes rodam em
  inglês, para não dependerem do PC.
- **Licença das fontes:** o Google Fonts entrega os arquivos só com o endereço da licença. O texto da OFL 1.1 que
  guardei é o texto padrão escrito por mim, não um download; confira com o oficial antes de publicar o jogo.
- **As caixas de digitar** (e-mail, senha, apelido) ainda usam a letra da Unreal.

## Decisões provisórias para revisar (14/10)
- **HUD do canvas: fiz a barra de golpes com o orbe e a barra da equipe.** O resto da tela 2.1 (minimapa, missões, nível e
  XP, buffs, itens rápidos, botões de sistema) e as telas 2.3 a 2.8 não. As fontes são as da Unreal (as do canvas não
  estão no projeto: dúvida no README). O anel do orbe muda de cor com a vida em vez de esvaziar como um arco.
- **4 + 4 golpes** em volta do orbe (o desenho tem 3 + 3 e o jogo tem 8).
- **As telas do canvas estão em `docs/UI/telas/`** (não em `telas-fonte/`, que é o nome do zip). Subi a pasta.
- **Mapas de referência: continuam dois.** Falta o mapa pequeno, então o bloco do mapa do mundo ficou pulado.
- **Botão A = golpe 1.** Para isso troquei X e A: A, Y, X, B são os golpes 1 a 4 (com LT, 5 a 8). A também responde
  caixas e painéis abertos.
- **Interiores são salas do mesmo mapa**, numa faixa fora da borda, sem teto. Não dá para chegar andando; só pela
  porta. Mapa separado por interior fica para quando houver troca de servidor.
- **A luta com o rival não foi feita** (você marcou como opcional). Ele já existe como personagem e diz o que pegou.
- **A caixa de correio é uma placa** que aponta para a mochila (o correio já abre por lá).
- **Queda de conexão em combate:** o corpo fica 10 s no mundo. O personagem é salvo como estava no instante da queda;
  como morrer ainda não custa nada, o que acontece com o corpo vazio não muda o personagem.
- **Senha:** mínimo de 8 caracteres com letra e número. Cinco senhas erradas seguidas: o jogo espera 30 s (e mais a
  cada erro, até 5 min). O Supabase tem o limite dele por cima.
- **Diálogo só em inglês.** O projeto ainda não tem alvo de tradução; os textos estão num arquivo só
  (`PTDialogue.csv`), prontos para traduzir. É a dúvida 2 do README.
- **A caixa de diálogo continua com o visual simples.** No índice das telas, a 7.3 (diálogo), a 8.1 (cura) e a 8.2
  (loja) estão como "a rever"; não copiei o desenho delas. É a dúvida 1 do README.
- **Apelido pelo controle:** a caixa do inicial ainda não tem teclado na tela (a de login tem).
- **Blocos 1 a 4 num commit só:** foram escritos e testados juntos.

## Decisões provisórias para revisar (13/10)
- **Loja:** vende Potion, Super Potion, Ether, Capture Orb e Great Orb pelo valor de cada item; compra de volta pela
  metade. A tela é a mesma caixa de escolha do professor (cabe cinco itens); a loja desenhada vem com a UI.
- **Do bloco 7 só fiz a loja.** Diálogo guiado por dado, o curandeiro perguntando antes de curar, placa, Scan/Return
  e armazém da conta ficaram para a próxima.
- **Um erro meu nesta sessão:** para parar um script de teste travado, usei um comando que fecha janelas do
  PowerShell pelo nome. Se alguma janela do PowerShell que você tinha aberta sumiu, foi isso. Nada do projeto foi
  afetado; não repito (anotado em `docs/colaboracao.md`).
- **Inicial:** os três são Criatura 001, Criatura 004 e Criatura 007. O potencial é sorteado no servidor, como numa captura.
  **O apelido ainda não tem campo na caixa** (o servidor já aceita: `PTChooseStarter 4 Brasa`).
- **O rival** ainda não existe como personagem: o jogo só guarda qual inicial ele levou (o que vence o seu) e o
  professor conta isso.
- **Laboratório:** é uma casa com a mesa do lado de fora. Interior de verdade vem com os portais (bloco 9).
- **Nomes provisórios:** "Professor Arruda", "your rival", "Aurora Town" (em inglês, como o resto dos textos; a tradução
  pt-BR vem com a passada de textos). Troque onde quiser em `Source/PTGameplay/Private/PTGameplayModule.cpp`.
- **Selvagens novas sem evolução:** Criatura 016, Criatura 013, Criatura 069, Criatura 129 e Criatura 025 ainda não evoluem. Hoje toda
  evolução é por item, e eu não inventei os itens delas.
- **No `L_Starter` ninguém começa com criatura** (nem no Play do editor), para você ver a escolha. No `L_Dev` e na
  bateria o Criatura 004 de teste continua.
- **Os números das espécies novas são chute meu** (vida, ataque, chance de captura), no padrão do Criatura 004.
- **As telas do canvas não chegaram:** `docs/UI/telas/` não existe neste PC. HUD e menus (blocos 5 e 6) não foram
  feitos; eu não invento o desenho. É a dúvida 1 do README.
- **Botão A:** interage quando há algo usável na frente e fora de combate; senão faz o golpe 3 (o dele na sua ordem
  X, Y, A, B). Você escreveu "golpe 1": dúvida 2 do README.
- **O servidor de desenvolvimento se registra sozinho no banco.** Ele cria uma senha própria na primeira vez e guarda
  em `Saved/PTOnline/` (fora do git). Isso só é aceito no mundo "Dev" (uma marca no banco); num mundo com jogadores de
  verdade essa porta fica fechada.
- **Quando salva:** criatura nova, evolução ou troca de lugar de criatura: na hora (meio segundo). O resto (itens,
  dinheiro, lugar, Bestiário): a cada 60 s se mudou, e quando você sai. Se o servidor cair, perde-se no máximo o último
  minuto de itens e dinheiro, nunca uma criatura.
- **Uma sessão por conta:** entrar de novo com a mesma conta derruba a sessão antiga em até 30 s.
- **Sessão lembrada:** o jogo guarda a sessão no seu PC, cifrada para o seu usuário do Windows. "Sign out" apaga.
- **Ainda não é salvo:** o correio de recompensas e os baús já abertos (continuam valendo só até o servidor fechar).
- **Digitar com o controle na tela de login: não fiz.** Como a sessão fica lembrada, a senha é digitada uma vez no
  teclado. O teclado na tela entra com a UI de verdade.
- **O `Play.bat` abre o `L_Starter`; o editor e a bateria continuam no `L_Dev`.**

## Decisões provisórias para revisar (12/10)
- **Da sua lista de 26 blocos eu fiz 4** (o 1, a primeira parte do 2, o 8 e o 12) e escolhi a ordem pelo que dá para
  ver: o login e o mapa. O resto está no devlog e nas pendências, com o ponto de partida de cada um.
- **HUD e menus "do canvas" (blocos 4 e 5): não comecei.** As telas do canvas não estão no repositório (em `docs/UI`
  só há ícones e a logo). Sem a imagem de cada tela eu inventaria o desenho. É a dúvida 1 do README.
- **Login:** abre com o comando `PTLogin` (ou sozinho, se você ligar `bLoginAtStart` no `DefaultGame.ini`). Deixei
  desligado para não atrapalhar os seus testes com 3 jogadores. A sessão não fica guardada ao fechar o jogo.
- **A conta nova pede confirmação por e-mail** (é o padrão do Supabase). Dá para desligar no painel do Supabase
  (Authentication > Sign In / Providers > "Confirm email"); eu não mexo em configuração do painel.
- **L_Starter é de blocos**, com os materiais do projeto. Não fiz a variante com o pacote de arte comprado. O servidor
  e a bateria continuam no L_Dev.
- **Nas zonas do L_Starter só há Criatura 004, Criatura 005 e Criatura 006** (são as espécies que existem nos dados).
- **Anel de aliado removido.**

## Decisões provisórias para revisar (11/10)
- **M5, as "portas" são funções do banco, não Edge Functions.** A sessão consegue aplicar SQL pelo MCP, mas não
  publicar Edge Functions. As regras são as mesmas e ficam num lugar só; quando houver Edge Function ela só repassa.
  O verificador de segurança do Supabase avisa disso em 4 funções (é esperado; some com as Edge Functions).
- **M5: 3 personagens por conta** (o livro diz 5; é uma coluna do mundo, muda sem código). **Golpes equipados no banco
  são uma lista**, sem tamanho fixo.
- **Os testes do banco não deixam nada lá:** criam duas contas de teste, conferem 35 coisas e desfazem tudo.
- **8 golpes:** teclas 7 e 8, LT + A e LT + B, dois botões novos no toque. A barra ficou mais larga: veja se incomoda.
- **Troca de bola:** tecla **Z**, **LT + RB**, botão "Next ball". A bola escolhida aparece embaixo da barra da equipe (texto
  simples; o desenho do canvas vem com a etapa de UI). Acabou a bola escolhida: volta para a primeira que você tem.
- **Cursor "bloqueado":** usei para "você está com o mouse numa selvagem, mas não tem criatura solta" (o treinador
  não ataca). **Cursor da bola:** sobre um corpo desmaiado quando você tem bola. **Cursor de fala:** sobre NPC de conversa.
- **Anel de foco:** no controle e no toque, marca a criatura que um golpe pegaria (agora que nada é selecionado
  sozinho, é assim que você vê em quem vai bater). **Anel de aliado:** embaixo da sua criatura. Só você vê os dois.
- **Marca no alvo:** o anel do alvo pulsa enquanto a sua criatura ataca sozinha.
- **Golpe extra do mini-chefe:** o próximo golpe da lista da espécie (o Criatura 004 mini-chefe usa Fire Spin). Um por
  enquanto (`BossExtraMoves`). A contagem de abates já é por zona; por mundo eu não fiz.
- **Terceiro teste de arte aprovado por você:** saiu da lista; o mapa do M7 segue aquela composição.

## Decisões provisórias para revisar (10/10)
- **Seleção sozinha: tirei.** O que você viu eram duas coisas diferentes: no controle e no toque o jogo marcava
  sozinho a criatura mais próxima (essa **não** atacava), e quando você clicava ou trocava de alvo ela era provocada
  (essa atacava). Agora nada é marcado sozinho. No controle e no toque, apertar um golpe sem nada marcado marca a
  criatura da frente e ataca.
- **"Voltar" mantém a seleção** (como você respondeu) e o parceiro volta para você mesmo assim. **"Ficar" para o
  ataque automático**; se você mandar um golpe, ele ataca de novo.
- **barra da equipe:** a criatura solta mostra "Staying" e "Attacking". É a "marca na HUD" pedida, do jeito mais simples;
  a marca no próprio alvo fica para a arte da UI.
- **Arte, terceiro teste:** segui o seu retorno (chão com textura, grama, bosques, contraste, clareiras). O chão é
  um plano com textura repetida, ainda não um terreno pintado (isso é do mapa de verdade, M7).
- **Site (`docs/site/tameronline.html`): não subi.** O arquivo tem dentro dele quatro modelos provisórios de criatura
  (Criatura 004, Criatura 007, Criatura 001, Criatura 025, com textura). Pela regra do projeto esses modelos nunca entram no git.
  Sugestão: eu subo uma cópia sem os modelos (o visualizador 3D fica com um aviso) quando você disser (dúvida no README).
- **M5:** escrevi as 4 migrations da ADR-026 como arquivos (`Backend/supabase/migrations/`). **Não apliquei em lugar
  nenhum e não rodei:** este PC não tem Postgres, nem a CLI do Supabase, nem Deno, e a sessão não teve permissão
  para olhar o projeto Supabase. As funções com teste ficam para quando houver onde rodar.
- **Mini-chefe:** ganhou tabela de drop própria (Poções e bolas garantidas; Fire Stone no Criatura 006). Os números são
  um chute meu. O golpe extra e a contagem de abates por mundo **não fiz**: pedem decisão de desenho.
- **O boneco `Creature_SelectTest` saiu do L_Dev.** Nenhum passo da bateria dependia dele.
- **Não feito desta lista:** golpes 7 e 8 (a ficha da criatura guarda 6 golpes: mudar para 8 mexe em dado salvo,
  rede e UI, quero a sua confirmação antes), troca do tipo de bola no RB, cursores de falar/capturar/bloqueado e
  anéis de foco e aliado.

## Decisões provisórias para revisar (09/10)
- **Bug da vida ao trocar de criatura: corrigido.** Era real e só aparecia com o treinador acima do nível 1: o
  parceiro ganha vida máxima com o nível do treinador (×3 no nível 50), mas a ficha guardava a vida numa escala sem
  esse bônus. Uma criatura "cheia" saía com um terço da barra. Agora a vida passa da ficha para o corpo (e de volta)
  como **fração**. Reteste: `PTSetTrainerLevel 50`, cure tudo no `Npc_TestHealer`, troque de criatura (F1, F2): as
  duas saem com a barra cheia. (bateria: passou em 09/10)
- **Wing Attack virou o básico do Criatura 006** com os números que o Tail Swipe tinha (sem custo, 1 s, força 50); o
  Tail Swipe ficou com os números antigos do Wing Attack (8 MP, 4 s, força 60, nível 40). Só troquei os dois.
- **Cursor 35 % menor:** de 64 para 42 px. O número fica no script de import (`CURSOR_SCALE`), porque cursor de
  hardware é uma imagem pronta: mudar o número pede rodar o script de novo.
- **View / P:** o Bestiário agora abre **ao soltar** o botão (antes era ao apertar), para dar tempo de saber se você
  segurou. Segurar 0,4 s pede o mapa, que ainda não existe: nada acontece.
- **Mega evolução:** só o desenho no papel (`docs/gdd/mega-evolucao.md`), com três dúvidas no README.
- **Arte, segundo teste (para você aprovar olhando):** importei o "Stylized Nature & Environment Vol. 1" só no seu PC
  (`Content/SoStylized`, fora do git) e montei um mapa cheio com três lugares de 30 × 30 m, cada um com o clima que
  já existia: floresta de dia com flores e caminho, neve nublada, ilha escura de Fantasma (tocos, troncos caídos,
  raízes). **Os 9 prints estão em `Saved/Screenshots/TamerOnline_Local/arte_densa/`** (abra a pasta no Explorer). Para
  andar no mapa: abra `/Game/_LocalArtTest/L_ArtTest_Dense` no editor.
  - O pacote foi feito para câmera em terceira pessoa (carvalho de 15 m, pedra de 9 m). Reduzi tudo para a nossa
    câmera de cima (árvore de 5 a 7 m). Mesmo assim, **a copa esconde o chão**: num mapa de verdade vai precisar de
    clareiras ou de a copa sumir perto do jogador.
  - A grama do pacote fica preta sem o terreno dele; usei samambaias pequenas. O chão é uma cor lisa (terreno pintado
    é do M7).
  - **Não coloquei os prints no git nem no README.** A pasta do pacote tem um atalho para `psdly.com`; você disse que
    comprou, mas eu só publico imagem dele quando você confirmar a licença com quem vende o original (dúvida 4 do
    README).

- **Ficar / Voltar (novo):** um botão só, que alterna. Teclado **G**, controle **LT + RT**, toque botão "Stay".
  A criatura parada não te segue nem anda até o alvo selecionado; **se você mandar um golpe, ela vai e ataca** (e
  fica onde o golpe a deixou). Se você se afastar mais de 25 m, a ordem acaba sozinha e ela volta. Recolher ou
  trocar de criatura também acaba com a ordem. Por enquanto o único sinal é o aviso na tela ("Your creature stays
  here." / "Your creature follows you again."); a marca na HUD fica para a etapa de UI. **LT + RT é escolha
  minha** (dúvida 5 do README).
  - Reteste (teclado, controle e toque): solte a criatura, aperte G, ande uns 8 m: ela fica. Aperte G de novo:
    ela volta. Sem criatura fora: "No creature is out." ☐ (bateria: passou em 09/10; falta sentir no controle)
- **Ataque básico automático na bateria:** o passo novo 4.11 liga o ataque automático só nele e confere: um
  comando de ataque, depois a vida do alvo continua caindo sozinha; tirou a seleção, para.

- **M5 no papel (nada criado no Supabase):** completei `docs/gdd/contas.md` e escrevi a ADR-026 com as tabelas.
  As escolhas, todas do livro (Vol. 4 cap. 1 a 3): login só com e-mail e senha; o jogo nunca fala com o banco (o
  cliente fala com o login e com 3 funções; o servidor fala com a "game API"); a chave mestra fica só dentro do
  Supabase; entrar no servidor é com um ticket de 60 s que vale uma vez; uma sessão por conta; captura e evolução
  salvam na hora, o resto a cada 2 a 5 minutos. Sem backend configurado, o editor e a bateria continuam
  funcionando como hoje. Três dúvidas no README (6, 7 e 8).

- **Verificação automática dos seus testes (o que eu decidi sozinho):**
  - Uma linha é "de bateria" quando o esperado é número, texto, estado do servidor ou log. Quando ela também tem
    algo de olho (um brilho, uma marca, um "[PSN]" no nome), classifiquei como parcial e deixei só o olhar para você.
  - **"A ball is already on it." quase nunca aparece.** Só numa corrida de verdade (as duas bolas dentro do atraso
    da rede). Meio segundo depois, o jogo do segundo jogador já vê a bola no corpo e responde "No fainted creature
    in reach.". Não mudei o jogo; se você preferir que ele diga sempre "A ball is already on it.", é uma linha.
  - **O parceiro vai até a criatura selecionada, mesmo longe.** Numa rodada da bateria, ao mandar "voltar", ele
    terminou a 13,6 m do treinador. A causa provável (não confirmei: nas outras rodadas não havia nada
    selecionado) é a regra que já existia: com alvo selecionado ele anda até o alvo. Com "Ficar/Voltar" isso pode
    surpreender. Sugestão: "voltar" também tirar a seleção. Não fiz: é decisão sua (dúvida 9 do README).
  - No passo 4.12 o tempo do dono do corpo é 6 s (no jogo continua 25 s), porque o corpo da bateria dura 20 s.
  - Três linhas poderiam ser automáticas e ainda não são (linha 17 da tabela do topo).

## Decisões provisórias para revisar (08/10)
- **Vida e dano ×10.** Você pediu vida grande e dano alto. Multipliquei por 10 **as duas coisas juntas**: Criatura 004
  900 de vida, Criatura 005 1050, Criatura 006 1350, treinador 1500; Poção cura 400. O tempo de cada luta não mudou (os
  testes de tempo de luta passam iguais). Para voltar atrás são dois números no `DefaultGame.ini` e três planilhas.
  Detalhe em `docs/gdd/combate.md` §10a.
- **Ataque básico automático.** Depois que você manda o primeiro golpe num alvo, o parceiro continua usando o
  Ataque (espaço 1) sozinho nesse alvo, enquanto ele for o seu alvo selecionado e estiver vivo. Trocar de alvo, ou
  tirar a seleção, para. Desliga em `bAutoBasicAttack`. **A bateria roda com ele desligado** (os passos contam cada
  golpe), então ele só tem teste de unidade: é o teste manual 2.
- **Ataque básico por espécie:** é o primeiro golpe da espécie na planilha. Criatura 004 e Criatura 005: Scratch.
  Criatura 006: "Tail Swipe" (criei; nome e números provisórios, dúvida 3 do README). Por causa disso a IA selvagem
  agora tenta os golpes do último espaço para o primeiro: um Criatura 004 selvagem abre com Ember, não com Scratch.
- **Controle:** apliquei o seu mapeamento (golpes em X/Y/A/B, LT+X/Y para o 5 e o 6, RT solta/recolhe/troca, D-pad
  ↑↓ escolhe a criatura, D-pad ← interage, RB captura, LB emotes, Start mochila, View Bestiário). Três coisas ficaram
  diferentes do seu texto, de propósito, até existirem os sistemas: **View abre o Bestiário** (não há mapa), **Start
  abre a mochila** (não há menu principal) e o **analógico direito troca de alvo** (a câmera é fixa). Fora do seu
  texto: **L3** abre o painel de golpes e **R3** usa o item rápido. Golpes 7 e 8, a roda por categorias e a troca do
  tipo de bola no RB ainda não existem.
- **Captura:** sem os 3 pontinhos. A bola balança e acende **verde** (capturou) ou **vermelho** (quebrou). A cor é
  uma esfera de luz sobre a bola: veja se dá para ler na câmera do jogo.
- **Clima por bioma (a parte de arte que dava para fazer agora):** cada tipo de lugar tem a sua luz, o seu céu, a
  sua névoa e a sua cor, como dado, e não existe ciclo de dia e noite. Criei seis (floresta, neve, fantasma, deserto,
  ruínas, vulcão). No L_Dev o mapa todo é "floresta" e as três faixas de bioma viraram fantasma, vulcão e neve.
  **Achei por que as sombras eram pretas:** a luz de céu quase não preenchia; agora ela é uma luz ambiente simples.
  Todos os números são um chute meu, vistos só em print: diga o que mudar.
- **O que eu NÃO fiz da arte, e por quê:** deixar o mundo cheio (objetos, flores, caminhos), água bonita, neve no ar
  e pegadas. Isso é conteúdo: precisa dos pacotes importados na nova direção e de um mapa de verdade. Também não
  refiz o mapa de teste que você reprovou, e não importei o pacote "Stylized Nature & Environment Vol. 1" (você
  confirmou que comprou; é a dúvida 4 do README).
- **HUD menor:** a barra de golpes, a barra da equipe e as mensagens usavam a fonte padrão da engine (24). Agora 13 / 11 / 9
  e caixas menores. Continua provisória, sem a arte do canvas.
- **Mini-chefe e Capitão Shadow:** nascem por contagem de abates na zona (mini-chefe: abates de uma espécie; Shadow:
  abates de qualquer uma). Na zona de teste os números são baixos de propósito (3 e 6). Vida ×3 e ×4, dano ×1,5 e
  ×1,75, agressivos, não capturáveis. O visual escuro do Shadow espera a arte: hoje ele só é maior e tem o nome.
- **Nome do jogo:** "Tamer Online" no título da janela, no README e no `CLAUDE.md`. O projeto continua `TamerOnline`.
- **Evolução em 16 e 36** para a linha do Criatura 004 (o Criatura 006 passou a exigir nível 36 para ser usado).
- **Pacote de UI:** importei os cursores, os anéis de chão, o marcador de destino e os 18 ícones de tipo. Os
  arquivos antigos do cursor de espada ficaram no disco sem uso (dúvida 5 do README: posso apagar?).
- **Ainda de 07/10, sem resposta sua:** a janela de saquear (o primeiro "interagir" só mostra a lista; o segundo
  pega), o tremor de câmera ao acertar, os dois comandos de equipar golpe (`PTSetMove` do jogador e `PTEquipMove`
  de staff), e a logo animada versionada pelo LFS (você respondeu que pode).

## Decisões provisórias para revisar (dia 06/10, autônomo)
- **Captura só no corpo desmaiado (diferente do que você escreveu).** Você pediu "falha: a criatura se solta e fica
  hostil" e também "siga o livro, não invente". O Vol. 2 cap. 11 diz: a bola só é lançada no **corpo desmaiado**; se
  falhar, a bola quebra e o corpo continua lá para tentar de novo. Segui o livro (ADR-023). Se você preferir a
  captura na criatura enfraquecida, as checagens ficam num lugar só e a fórmula já aceita o modificador de vida.
- **Modificadores de vida e de estado: existem, mas neutros (1,0).** A fórmula do livro não tem os dois, e um corpo
  desmaiado sempre tem 0 de HP. Ficaram como dado (`CaptureLowHealthMultiplier`, `CaptureStatusMultiplier` no
  `DefaultGame.ini`) para você ligar se quiser.
- **Números da captura (provisórios):** chance da espécie: Criatura 004 45 %, Criatura 005 25 %, Criatura 006 10 %; bolas ×1,
  ×1,5, ×2 (as do livro); shiny ×0,25; limites 1 % a 95 %. Potencial por atributo: Regular 60 / Good 28 / Great 10 /
  Perfect 2. Alcance da bola: 12 m. Espera entre lançamentos: 1 s.
- **Corpo desmaiado:** fica 60 s (livro: 45 a 90), só o dono saqueia e captura por 25 s (livro: 20 a 30), não bloqueia
  ninguém. O dono é quem causou mais dano (crédito de abate).
- **Saque: "Saquear" pega tudo de uma vez** (E / botão A / toque). A janela listando os itens fica para a HUD. O loot
  direto continua existindo como opção (`bLootOnBody=False`).
- **Qual bola é usada:** a primeira bola da bag, na ordem em que a bag mostra. Escolher a bola à mão fica para a HUD.
- **A criatura capturada chega com HP e MP cheios** (o livro não diz; achei mais gostoso do que chegar desmaiada).
- **Capturar um Líder dá uma criatura normal** (o livro: Líder é variante de spawn e nunca vai para a ficha).
- **Depósito de criaturas mínimo:** a sétima capturada vai para lá (cabe 120, provisório) e você é avisado; guardar e
  retirar no ponto de depósito é o bloco 6.
- **Evolução (bloco 3):** as duas evoluções da linha passaram a exigir a **Fire Stone** (item 20), como no livro.
  Os níveis ficaram 16 (Criatura 004→Criatura 005) e 30 (Criatura 005→Criatura 006), iguais ao nível mínimo para usar a espécie
  nova; o livro sugere 20 e 40, mas isso mexeria nos níveis mínimos das espécies, que você ainda não validou.
- **Quem evolui quando você usa a pedra:** a criatura que está fora, se a pedra serve para ela; senão a primeira da
  equipe que a pedra evolui. Escolher pela interface fica para a HUD.
- **Não evolui em combate** (provisório: o livro só fala isso para trocar golpes; apliquei a mesma regra).
- **Golpes ao evoluir:** os que ela tinha ficam nos mesmos slots; os slots vazios recebem os golpes iniciais da espécie
  nova. HP e MP mantêm a mesma proporção.
- **Efeito provisório:** o mesmo clarão de soltar a criatura. A sequência de verdade é da biblioteca de VFX.
- **Evolução só por nível (sem pedra):** a regra e a ação existem e têm teste, mas nenhuma espécie usa e não há botão.
- **Pontos de aprimoramento (bloco 4), números provisórios:** 1 ponto a cada **2 níveis do treinador**, mais os pontos
  de bônus da própria criatura (missões; até 60). Cada aprimoramento custa 1 ponto. Tabela (em `DefaultGame.ini`):
  níveis 1, 2 e 4 dão +5 % de poder; no 3º você escolhe **A** (+10 % de poder) ou **B** (-15 % de cooldown); no 5º,
  **A** (+15 % de poder) ou **B** (-25 % de MP e +5 % de chance de status). Tudo em A: poder ×1,46.
- **Reembolso:** desfaz **todos** os níveis de um golpe de uma vez, custa 200 moedas por nível, só fora de combate.
- **Os pontos são da criatura, mas a parte do nível vem de quem a segura:** numa troca os aprimoramentos e os pontos de
  bônus vão junto; se o novo dono tiver nível menor, ela fica "devendo" pontos (não perde nada, só não compra mais).
- **A tabela ficou no `DefaultGame.ini`** (Project Settings → TamerOnline Move Upgrades), não num CSV: é uma regra só para
  todos os golpes. Se preferir Data Table/CSV, a regra não muda.
- **Sem tela ainda:** aprimorar, reembolsar e trocar os 6 golpes são ações de servidor validadas, mas por enquanto só
  por comando de console (`PTUpgradeMove`, `PTRefundMove`, `PTSetMove`). O painel da criatura fica para a HUD.
- **Trocar golpe com a criatura fora:** ela volta para a bola e sai de novo (os golpes são dados quando ela sai).
- **Cadeado de golpe por nível do treinador:** passou a valer **ao equipar** (não dá para pôr na barra um golpe acima
  do seu nível). Os golpes que já vêm equipados numa criatura nova continuam sem cadeado (como estava).
- **Shiny (bloco 5):** chance por zona de spawn (a zona de dev ficou com **2 %**, provisório). O visual é um
  parâmetro de material: a cor pintada vira um **dourado** (provisório). O shiny do livro troca 4 cores por região
  usando uma máscara que os modelos provisórios não têm. O nome ganha "(Shiny)". **Não vi com os olhos.**
- **Bestiário (bloco 5):** "visto" = a primeira vez que você (ou a sua criatura) e uma selvagem daquela espécie se
  acertam (o livro diz "enfrenta"); só ver de longe não conta. "Capturado" = ter uma: captura, evolução, presente e a
  inicial contam. Só o dono recebe a própria Bestiário.
- **Tecla do painel:** **P** no teclado, **View/Select** no controle, botão **"Dex"** no toque (ao lado do "Bag"). Me
  diga se prefere outras.
- **Sem XP por registrar** (o "dar dex" do livro): entra com o sistema de XP do treinador.
- **Depósito de criaturas (bloco 6):** usa o **mesmo ponto** do depósito de itens (o `Npc_TestDepot`). Cabe 120
  (provisório). A equipe fica sempre com 1 a 6. Na interface, aparece dentro do painel da bag quando o depósito está
  aberto ("> store ..." / "> withdraw ..."), com mouse e toque; no controle, por enquanto, só pelos comandos
  `PTStoreCreature <posição na equipe>` e `PTWithdrawCreature <posição no depósito>`.
- **Guardar a criatura que está fora:** ela é recolhida antes (o HP dela vai junto).
- **Não dá para guardar nem retirar em combate** (mesma regra da troca de golpes).
- **Capacidades (bloco 7), provisório:** Criatura 004 e Criatura 005: Cut, Rock Smash, Headbutt, Dig. Criatura 006: Cut,
  Rock Smash, Headbutt, Fly, Ride (velocidade de montaria 900). Qualquer criatura da equipe "empresta" a capacidade
  (mesmo desmaiada, como as HMs), menos as que o seu nível ainda não deixa usar. **Não existe modo de movimento nem
  obstáculo ainda**, então não há nada para ver no jogo além do comando de conferência.
- **Zonas:** uma caixa (`APTZoneRulesVolume`) com o que é proibido, o que pede VIP e o que é exigido para entrar. Não
  coloquei nenhuma no L_Dev (sem mexer no mapa sem você).
- **Comandos de GM (bloco 8):** os que você pediu já existiam ou nasceram nos blocos de hoje (spawnar, dar criatura,
  nível do treinador, curar, forçar captura, forçar shiny). Só acrescentei a opção de shiny no `PTGiveCreature`. A
  tabela completa está em `docs/gdd/rede.md` ("GM commands of M4").
- **Moldes de golpe (bloco 2):** a área é congelada na hora do golpe e marcada no chão; o servidor acerta quem
  estiver dentro quando o tempo acaba (dá para desviar saindo da marca). Tempos da marca: Flamethrower 0,4 s, Dragon
  Breath 0,5 s, Fire Spin 0,7 s. Tamanhos: cone de 50° e 7 m; linha de 1,4 m de largura e 9 m; círculo de 3 m de raio.
- **Flamethrower virou Cone** (era alvo único), como no livro. Os números de dano não mudaram.
- **Golpes novos não vêm equipados:** Fire Spin (área), Dragon Breath (linha, 20 % de paralisia) e Rest (cura 50 % do
  HP, em si mesmo) estão na lista das três espécies, mas com `starting=0`. Motivo: equipar por padrão mudaria os tempos
  de luta de referência e o comportamento das selvagens, que você ainda não validou. Para testar: `PTEquipMove <golpe>
  <slot>` (staff). A escolha dos 6 golpes pelo jogador é o bloco 4.
- **Rest é provisório:** no jogo original ele faz dormir; aqui só cura (não existe Sono ainda).
- **Errar devolve metade do cooldown** (`miss_refund` 0,5 em todos os ataques). Num golpe em área, "errou" = havia
  alguém na área e ninguém foi acertado; área vazia gasta o cooldown inteiro.
- **Selvagem só usa golpe de cura abaixo de 50 % do HP** (hoje nenhuma selvagem tem um equipado).
- **Material da criatura virou Masked** para o sumiço em dither (sem translucidez). **Não vi com os olhos:** os
  materiais foram montados sem tela. Se o corpo aparecer pontilhado ou errado parado, me avise: basta um
  `git checkout` do `M_PT_Creature.uasset` para voltar.
- **A marcação no chão usa formas da engine** (cilindro, cubo e cone achatados) com um vermelho pontilhado; é provisório
  até a biblioteca de VFX. O cone desenhado é um triângulo (aproximação do setor).

## Decisões provisórias para revisar (noite de 05→06/10)
- **`/docs/maps/` no `.gitignore`** (commit próprio, `0c81ec4`): os pacotes de arte comprados ficam só no seu PC.
- **Status (M4):** queimadura e veneno dão dano por segundo pela mesma conta de dano (a tabela de tipos vale: água
  toma metade da queimadura); paralisia deixa lento e faz 25 % dos golpes falharem. Imunes: fogo não queima, veneno e
  aço não envenenam, elétrico não paralisa. Como **todas as criaturas atuais são de fogo**, a queimadura dos golpes
  (10 % em Ember, Fire Fang, Flamethrower) hoje só aparece no **treinador**. O status aparece como `[BRN]`, `[PSN]`,
  `[PAR]` ao lado do nome, até existirem ícones. Ao recolher o parceiro o status some (a ficha ainda não guarda).
- **Tabela de tipos:** agora são os 18 tipos completos (120 linhas), a clássica. Os tempos de luta de referência não
  mudaram (fogo contra fogo já existia).
- **Usar item (M4):** não criei ação de input nova: liguei o `IA_QuickItem`, que já existia nos três dispositivos
  (**R**, D-pad esquerda, botão "Item"). Ele escolhe sozinho: poção de HP se o parceiro está ferido, senão de MP. Para
  escolher à mão, a bag tem a linha "> use on your creature" embaixo de cada poção. Espera de 1 s entre usos
  (`ItemUseCooldown`). Poção não revive criatura desmaiada (isso é do NPC de cura). Valores provisórios: Potion 40 HP,
  Super Potion 100 HP, Ether 30 MP.
- **Loot direto para o dono (M4):** ao derrotar uma selvagem, o dono (quem causou mais dano) recebe os itens na bag
  (ou no correio, se não couber) e o dinheiro na carteira, com um texto na tela. **Ainda não há corpo no chão para
  saquear** nem janela de loot: isso entra junto com a captura. As chances estão em `Tools/unreal/data/drops.csv`
  (valor esperado por abate: Criatura 004 23,6; Criatura 005 137; Criatura 006 283,8), provisórias.
- **Vínculo do item:** três níveis (livre, conta, personagem) e só pode ficar **mais** restrito. Como ainda não existe
  troca nem correio entre jogadores, hoje o vínculo só aparece no texto da bag e impede pilhas diferentes de se
  juntarem; a regra que as trocas vão usar (`PTItems::CanTransfer`) já está pronta e testada.
- **Pacotes de arte (bloco 2):** achei 4 pastas em `docs/maps`. Usei **Wildlands**, **Beach_Environment** e o
  **Stylized Nature MegaKit** (este é CC0, confirmado no próprio pacote). **Não importei o "Stylized Nature &
  Environment Vol. 1"**: a pasta tem um atalho para `psdly.com`, então não consegui confirmar a origem; me diga onde
  ele foi comprado. Não achei pastas chamadas "Green Meadows" nem "Tropical Beach".
- **Licenças:** os dois pacotes de Unreal não trazem arquivo de licença; registrei como "declarado por você como
  comprado, não verificado por mim" em `docs/pipeline/external-art.md`.
- **Bioma de fogo:** os pacotes não têm lava; usei árvores secas e pedras dos pacotes e a lava com o nosso material.
  **Floresta:** chão de grama escurecida com uma clareira de terra. **Água do lago:** a do pacote saía branca vista de
  cima; usei as texturas dela num material opaco. **Peças pesadas** (pinheiros de 13–17 mil triângulos): forcei um LOD
  menor; as de 47–160 mil ficaram de fora.
- **Prints:** tirados pelo editor (não pelo jogo), com o treinador parado em pose A e sem animação. Os presets Low e
  Epic foram aplicados pelos grupos `sg.*`.
- **Virar para o alvo:** vale para selvagem e parceira, enquanto houver alvo de combate. O alvo da **parceira** é a
  criatura que você selecionou (ela já ia até ela); sem alvo selecionado ela gira pelo movimento, como antes.
- **Alcance da seleção:** baixei de 25 m para **15 m** (e a seleção se perde a 17,25 m; antes 30 m). É um número em
  `DefaultGame.ini` (`TargetSelectRange`, `TargetKeepRangeFactor`): se ficar curto no zoom mais aberto, aumente.
- **NPC de cura:** cura o treinador vivo; **não revive** treinador morto (como você pediu).
- **NPCs de teste mudaram de lugar:** o de cura e o de depósito ficavam entre o início e a área de teste; na bateria
  final um Líder da área matou um bot parado no depósito. Agora ficam do lado oposto (a ~6 e ~8 m do início).
- **Depósito:** só abre num ponto de depósito e fecha ao se afastar mais de 4 m (`DepotAccessDistance`). Como a cidade
  é do M6, o único ponto é o NPC de teste `Npc_TestDepot` (boneco cinza ao lado do NPC de cura). Mochila com itens
  dentro não pode ser guardada.
- **Correio:** só do sistema. Pegar o correio com a bag cheia pega o que couber e deixa o resto lá (nada some). Não há
  caixa de correio no mundo: os correios aparecem no fim do painel da bag.

## Decisões provisórias para revisar (noite de 02→03/10)
Decisões que tomei sozinho, com a opção recomendada, para você conferir. Cada uma diz onde mudar.
- **README sempre atualizado:** a regra entrou no `CLAUDE.md` (fluxo, passo 6). O README em português segue o
  `docs/status-geral.md`.
- **`docs/escopo.md` em português:** é a cópia do catálogo da série (como o Vol. 0 pede), com uma coluna de status.
- **Selvagens vagam** num raio de 4 m, a 40 % da velocidade, com pausas de 2–6 s (`WanderRadius`, `WanderSpeedScale`,
  `WanderPauseMin/Max` em `DefaultGame.ini`). Escolhi passeio lento (o clipe de andar) em vez de correr.
- **Botão direito em criatura hostil = selecionar + golpe 1 do parceiro** (o "atacar" do Tibia, já que ainda não existe
  ataque automático, que fica para o M4). Sem parceiro, só seleciona.
- **A cápsula das criaturas agora bloqueia o raio do cursor** (canal Visibility). Efeito colateral aceito: uma criatura
  entre o treinador e uma placa pode bloquear a linha de visão da interação.
- **Parceiro:** acelera 1,6× além de 7 m; teleporta depois de 3 s além de 12 m; com um alvo seu selecionado, vai até
  ele (a 2 m) em vez de seguir, mas **não ataca sozinho** (o ataque automático do livro fica para o M4).
- **Contorno amarelo (ADR-020):** o `arte.md` reservava ciano para interativos; segui o seu pedido (amarelo) e
  atualizei o `arte.md`. A qualidade é lida quando o corpo aparece: mudar a qualidade no meio da partida só vale no
  próximo respawn (atualizar ao vivo vem com o menu de opções).
- **Material das criaturas:** rugosidade 0,65, especular 0,35, borda 0,12 (valores em `m2s4_creature_assets.py`).
  **Normais:** recalculadas (ponderadas, MikkTSpace) em todos os LODs no import local.
- **Esferas de Captura:** só a bola padrão foi importada (as outras do zip ficam para quando houver tipos de bola). A criatura
  já existe no servidor na hora; no cliente ela fica escondida 0,35 s (o voo da bola). Os efeitos são formas simples
  (esfera e cilindro que brilham), não Niagara (isso é do M4). O **recolher é imediato** no servidor: o feixe aparece
  depois que a criatura some. Tempos e tamanhos em `DefaultGame.ini` (`Ball*`).
- **Força por estágio (bloco 8), a decisão mais importante da noite para você rever:** para o treinador cair em
  8 / 6 / 4 s e as lutas entre iguais ficarem em 12 s, **aproximei os atributos dos três estágios** (Ataque 26 / 27 /
  28; antes 15 / 20 / 28). A evolução agora vale por **HP** (90 / 105 / 135) e pela **lista de golpes**, não por
  ataque bruto. O Criatura 006 ainda derruba um Criatura 004 em ~5,5 s. Também: Arranhão com recarga de 1,0 s (era 1,5) e
  a defesa do treinador 12 / 14 (era 24). Se preferir manter os atributos bem diferentes, os alvos 8/6/4 não fecham;
  aí a alternativa é um multiplicador de dano contra treinador por estágio (rejeitei por criar uma regra à parte).
- **Roda de emotes (S8):** sem ação de input nova. Segurar 0,25 s abre; o toque rápido passou a tocar **ao soltar**
  (era ao apertar). Duas páginas (treinador / criatura), troca pelo botão do centro ou pelo "trocar alvo". Soltar sem
  apontar deixa a roda aberta (foi a forma de o toque funcionar). No controle, o analógico **esquerdo** aponta
  enquanto R1 está seguro. O treinador só tem 1 emote (Cheer) até termos mais animações. Os emotes da criatura
  usam os clipes dos "idle breaks" provisórios; nomes em inglês até o pt-BR (M6).
- **`docs/gdd/mundo.md` (bloco 10):** escrevi em **português** (é um documento para você decidir, como o
  `escopo.md`). Nada ali está decidido: o §13 lista 8 decisões com a minha proposta em cada uma, e o §14 é a lista do
  que modelar, em ordem. Dois pontos eu **não** conferi no código da engine e marquei no texto: o limite de camadas do
  Landscape no celular e como a navmesh se divide com World Partition.
- **Bateria:** no bloco 7 a primeira rodada falhou no passo 1.2 (a travada conhecida, com Chrome/Discord/Steam
  abertos) e a segunda passou; não contei como falha do bloco.

## Push
Feito na máquina (não mais por SSH): o Claude Code faz o push depois de cada commit aprovado e confere com
`git ls-remote`.

| Desde o commit | Status |
|---|---|
| `2e5b390` (M2 · S1) até `ac72817` (M2 · S2) | feito pelo Claude Code em 01/10/2026; `git ls-remote` mostra `ac72817` |
| até `7b5ba33` (M2 · S7) | feito pelo Claude Code em 02/10/2026; `git ls-remote` mostra `7b5ba33` |
| até `ac55872` (os 8 blocos de 02/10) | feito pelo Claude Code em 02/10/2026; `git ls-remote` confere a cada commit |
| até o fim da noite de 02→03/10 (os 10 blocos) | feito pelo Claude Code em 03/10/2026, um push por bloco; `git ls-remote` confere a cada commit |
| sessão de 03/10 e noite de 05→06/10 (até `3a7a354` e o commit de fecho) | feito pelo Claude Code, um push por bloco; `git ls-remote` confere a cada commit |
| dia 06/10 (blocos 0 a 8 e o fecho) | feito pelo Claude Code, um push por bloco na `main`; `git ls-remote` confere a cada commit. A branch `wip/m4-move-shapes` é **local** (sem push) |

## Captura de desempenho (uma por estágio)
Com o PC ocioso (Chrome, Steam e jogos fechados, Unreal fechada, controle desligado), no PowerShell:
`powershell -ExecutionPolicy Bypass -File Tools\test\Run-Acceptance.ps1 -PerfOnly`. Abre uma janela por ~4 min.

| Estágio | Status |
|---|---|
| S1: já capturada antes do SSH (run `20261001-122912`, 0 acima do orçamento; ver devlog) | não precisa |
| S2: run `20261001-210204` (Discord aberto, sem chamada; Chrome e Steam fechados) | feita: 1 linha acima (render thread Epic p95 10,02 ms para 10); ver devlog |
| S3: nada novo roda no jogo (os assets provisórios ficam só no editor) | não precisa |
| S4, S4c e S5: com as criaturas na tela (o robô 1 anda até a área de teste); run `20261002-123713`, PC ocioso | feita: 3 linhas acima (game thread Low 5,55 ms; render thread e GPU Epic 11,5 e 11,0 ms). Causa provável: os esqueletos provisórios (até 200 ossos) e a animação sem otimização; o S7 liga URO e o tick de pose só quando renderizado, e mede de novo |
| S7 em diante (URO, tick de pose só quando renderizado, tudo até os status do M4) | feita em 06/10: run `20261005-111036`, **0 linhas acima do orçamento** (frame p95 4,55 ms no Low e 9,88 ms no Epic; game thread 4,57 / 3,96 ms; render thread e GPU do Epic 9,86 e 9,69 ms, perto do limite de 10). Uma aba do Chrome e o Steam estavam abertos. Ver devlog e `budgets.md` |
| M4 de 06/10 a 09/10 (corpo desmaiado, captura, evolução, aprimoramento, shiny e Bestiário, depósito, F12, ×10, ataque automático) | feita em 09/10: run `20261006-071327`, com um trecho em combate; **0 linhas acima do orçamento** (frame p95 4,80 ms no Low e 9,54 no Epic; em combate 10,11 ms e 2.900 B/s por jogador). Ver devlog e `budgets.md` |

## Detalhe das linhas manuais e parciais (o texto original de cada teste)
A tabela do topo resume estas linhas. Nas parciais, a lógica já passou na bateria: falta só o que está escrito no status.
As linhas que a máquina confere sozinha saíram deste arquivo em 10/10 (estão em `docs/testes-automaticos.md`).

## Noite 02→03/10 · bloco 10: o plano do mundo (só leitura)

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 1 | Leia `docs/gdd/mundo.md` (o resumo do §0 e as decisões do §13). | Você consegue responder as 8 decisões, ou anotar o que faltou explicar. | ☐ |
| 2 | Veja a lista do §14 (o que modelar, em ordem). | A ordem faz sentido para você; se não, diga o que trocar. | ☐ |

## 05/10 · três correções (virar para o alvo, cura do treinador, seleção presa)

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 1 | Com parceiro, selecione uma selvagem e ataque (1/2). Ande em volta durante a luta. | A **parceira** fica de frente para a selvagem o tempo todo, e a **selvagem** de frente para a parceira. Ninguém bate de costas. | ☐ (bateria: a lógica passou em 09/10; falta olhar: olhar a luta inteira, andando em volta) |
| 2 | Derrote a selvagem (ou tire a seleção). | A parceira volta a girar pelo movimento e te segue normalmente. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver a parceira voltar a girar pelo movimento) |
| 3 | Deixe uma selvagem te perseguir e fuja até ela desistir. | Enquanto persegue, olha para você; ao desistir, vira e anda para casa de frente. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver para onde a selvagem olha na ida e na volta) |
| 8 | Repita 1, 6 e 7 no controle. | Igual (no controle a seleção automática pode marcar outra criatura próxima depois). | ☐ |

## 05/10 · M4: efeitos de status e tipos

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 1 | Selecione uma selvagem e digite `PTStatusTarget Poison`. | O nome ganha "[PSN]" e o HP cai ~3 por segundo por 8 s, com números flutuando, sem ninguém atacar. Depois o "[PSN]" some. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o "[PSN]" no nome e os números flutuando) |
| 2 | `PTStatusTarget Paralysis`. | "[PAR]"; a criatura anda mais devagar por 5 s e alguns golpes dela não saem. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o "[PAR]" no nome) |
| 5 | Sem parceiro, deixe um Criatura 005 Líder (`PTSpawnCreature 5 1 1`) te atacar com golpes de fogo. | Às vezes você (treinador) fica queimado e perde HP por alguns segundos. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver acontecer com o Líder (é sorteio)) |

## 07/10 · M4: janela de saquear, espaço 1 da barra, painel de golpes, listas pelo controle, tremor de câmera, marca dos golpes
Teste com teclado+mouse, com o controle e no toque.

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 2 | Clique ou toque numa linha; no controle, analógico direito para cima/baixo e depois para o lado. | A linha fica com "[x]"; no controle a linha escolhida fica mais clara. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o "[x]" e a linha mais clara no controle) |
| 5 | Abra a janela e ande para longe; abra de novo e espere o corpo sumir. | A janela fecha sozinha nos dois casos; o que ficou no corpo some com ele. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver a janela fechar ao se afastar) |
| 6 | Mouse: com a janela aberta, botão direito num inimigo vivo. | O parceiro ataca; o saque não é pego. | ☐ |
| 9 | `PTSetMove 1 3 2` e `PTSetMove 1 3 0`. | O Ember vai para o espaço 3; depois o espaço 3 fica vazio ("-"). O espaço 1 aparece dourado e afastado dos outros. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o espaço 1 dourado e afastado) |
| 13 | Use a linha de um golpe; depois "put in slot 4"; depois "take off the bar". | Abrem as linhas do golpe; ele vai para o espaço 4 e some da barra ao tirar. A criatura solta é recolhida e solta de novo com a barra nova. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver a criatura solta ser recolhida e sair com a barra nova) |
| 16 | Com 2+ criaturas: "next creature >" (controle: analógico direito para os lados). | O painel troca de criatura, com os golpes e os pontos dela. | ☐ (bateria: a lógica passou em 09/10; falta olhar: trocar de criatura no painel (analógico para os lados)) |
| 17 | **Controle:** bag aberta (Menu); analógico direito cima/baixo; D-pad baixo numa poção, numa linha de correio e, no `Npc_TestDepot`, em "> store ..." / "> withdraw ...". | A linha escolhida fica mais clara; D-pad baixo faz o mesmo que o clique. Com a bag fechada, o D-pad baixo volta a interagir com o mundo. | ☐ (bateria: a lógica passou em 09/10; falta olhar: linha de correio e de depósito pelo controle) |
| 18 | **Mouse e toque** com a bag ou o painel abertos: E / botão direito num inimigo, toque no aviso de um baú. | Continuam atacando e interagindo: só o controle é capturado pelo painel. | ☐ |
| 10 | Lute com o parceiro contra uma selvagem selecionada, olhando a câmera. | Tremor curto quando o parceiro ou o alvo leva o golpe; nenhum tremor por lutas de outros jogadores. | ☐ (bateria: a lógica passou em 09/10; falta olhar: sentir o tremor da câmera) |
| 11 | Com um Criatura 006 em primeiro na equipe: `PTEquipMove 6 3` (Flamethrower, cone) e `PTEquipMove 8 4` (DragonBreath, linha); use os dois num alvo. | A marca vermelha tem o comprimento do alcance e aponta para o alvo; quem sai da marca não toma o golpe. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver a marca do cone e da linha) |

## 06/10 · M4: corpo desmaiado, saque e captura
`PTGiveItem 10 10` (Capture Orb), `PTGiveItem 11 5` (Great), `PTGiveItem 12 5` (Ultra). Teste com teclado+mouse, com o
controle e no toque (botão "Ball").

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 3 | Com bolas na bag, perto de um corpo: **Q** (controle: LT; toque: "Ball"). | A bola voa em arco, o corpo some dentro dela, ela balança e: "Gotcha! ... joined your team." (criatura nova na barra da equipe) ou "The ball broke!" (o corpo reaparece). Uma bola a menos nos dois casos. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o arco, o corpo entrar na bola e o balanço) |

## 06/10 · M4: moldes de golpe, marcação no chão, piscar e sumiço
Preparo: `PTSetTrainerLevel 50`, `PTGiveCreature 6` (Criatura 006) ou use o seu Criatura 004. Com a criatura **recolhida**:
`PTEquipMove 7 3` (Fire Spin no slot 3), `PTEquipMove 8 4` (Dragon Breath, só Criatura 005/Criatura 006), `PTEquipMove 9 5`
(Rest). Depois solte a criatura. Teste com teclado+mouse e com o controle (os botões de golpe são os mesmos de antes).

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 1 | `PTSpawnCreature 4 2`, selecione uma e use o golpe 3 (Fire Spin). | Um **círculo vermelho** aparece no chão em volta do alvo e enche por ~0,7 s; depois as **duas** tomam dano. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o círculo vermelho encher) |
| 3 | Com um Criatura 006: selecione um alvo e use o Flamethrower (slot 1 dele). | Um **triângulo** vermelho sai do Criatura 006 na direção do alvo; quem estiver dentro toma dano. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o triângulo) |
| 4 | Use o Dragon Breath (slot 4). | Uma **faixa** vermelha reta até 9 m; acerta todos na linha. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver a faixa) |
| 8 | Bata numa criatura (qualquer golpe). | Ela **pisca branco** por um instante a cada dano, inclusive no golpe final. | ☐ |
| 9 | Capture um corpo desmaiado (Q). | O corpo **se desfaz em pontinhos** para dentro da bola; se a bola quebrar, ele volta. | ☐ |
| 10 | Deixe um corpo desmaiado ficar os 60 s. | No último ~1,5 s ele se desfaz em pontinhos antes de sumir. | ☐ |
| 11 | Olhe as criaturas paradas, de perto e de longe, nos dois presets (Low e Epic). | Corpo **sólido** como antes (nada pontilhado, nada transparente). | ☐ |

## 06/10 · M4: evolução por pedra
`PTGiveItem 20 3` (Fire Stone). Abra a bag (**B**; controle: Menu; toque: "Bag").

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 4 | Com o Criatura 005 **fora** e `PTSetTrainerLevel 30`, use outra pedra. | Ele volta para a bola com um clarão e sai de novo como **Criatura 006**. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o clarão e a criatura sair de novo evoluída) |

## 06/10 · M4: shiny e Bestiário
Teste com teclado+mouse, com o controle e no toque (ação nova: `IA_Dex`).

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 5 | `PTForceShiny 1`, `PTSpawnCreature 4`, `PTForceShiny 0`. | A criatura nasce **dourada** e com "(Shiny)" no nome, para todos os jogadores. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver o dourado e o "(Shiny)" no nome) |
| 7 | `PTForceCapture 1` e capture a shiny; solte-a. | Ela continua dourada e com "(Shiny)"; o Bestiário mostra "caught (shiny too)". | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver que ela continua dourada ao soltar) |
| 10 | Olhe as criaturas normais. | Iguais a antes (nada dourado, nada lavado). | ☐ |

## 06/10 · M4: depósito de criaturas
Tenha 2 ou mais criaturas (`PTGiveCreature 4`, `PTGiveCreature 5`). O ponto de depósito é o `Npc_TestDepot`.

| # | O que fazer | Esperado | Status |
|---|---|---|---|
| 7 | Com a criatura fora, guarde-a (com pelo menos 2 na equipe). | Ela volta para a bola e vai para o depósito. | ☐ (bateria: a lógica passou em 09/10; falta olhar: ver a criatura que está fora voltar para a bola antes de ir) |

