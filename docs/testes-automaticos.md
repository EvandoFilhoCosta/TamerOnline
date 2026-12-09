## Sessão de 12/10/2026 — o que a máquina confere de novo

Rodada de referência: build sem avisos, **141 testes de unidade, 0 falhas**; uma rodada do cenário com três robôs: 524 verificações, 0 falhas (rodada 20261012-094556, sem captura de desempenho).

| O que é conferido | Onde |
|---|---|
| (21/10) Passe grátis: janela UTC, níveis por XP, resgate único, eventos sem repetição e limites por fonte; XP, resgate e histórico voltam do save; pela rede o nível 1 entrega 5 poções e o segundo pedido é recusado | `U Gameplay.SeasonPass.Rules/Events/Data`, `U Gameplay.Persistence.Snapshot`; `BATERIA PickBody+SeasonPass -Bots 1` (8 de 8, rodadas 20261021-175932 e 20261021-180626); unidades: 208 iniciadas e 208 com sucesso |
| (20/10) Megafones: /shout gasta o megafone e a frase chega ao chat como anúncio; /announce logo depois é "um a cada 2 minutos"; frase com link é barrada; o que foi barrado não gasta; regras de link, telefone, palavra e fila | `BATERIA Megaphone -Bots 1` (4 de 4, duas vezes), `U Gameplay.Social.Megaphone` |
| (20/10) Importância das criaturas: barra de vida só nas 24 mais perto até 25 m; longe de todos os jogadores o movimento roda mais devagar | `U Gameplay.World.Significance`, `BATERIA PickBody+Team+Partner+Wild+PartnerOrders -Bots 1` (62 de 62, duas vezes) |
| (20/10) Painel do grupo: com dois robôs no grupo, o painel de cada um mostra o outro com nível e vida | `BATERIA Party -Bots 2` (14 de 14, duas vezes), `U UI.PartyPanel` |
| (20/10) Recompensa do Ancestral entre dois robôs: os dois ferem o chefe até ele cair; cada um recebe o título, a experiência e os itens de quem ajudou, com aviso | `BATERIA AncientReward -Bots 2` (4 de 4, duas vezes), `U Gameplay.World.AncientReward` |
| (20/10) Cidadania no L_Dev: sem dinheiro avisa e não cobra; com dinheiro compra e cobra o preço; depois de desmaiar volta ao lado do Centro da cidade | `BATERIA Citizenship -Bots 1` (3 de 3, duas vezes), `U Gameplay.World.Citizenship` |
| (20/10) Chat da guilda entre dois robôs: a linha /g chega aos dois membros; fora da guilda não se ouve e a própria linha é recusada com aviso | `BATERIA GuildChat -Bots 2` (4 de 4, duas vezes), `U Online.Guilds.Answers` |
| (20/10) Grade espacial: um círculo acha os itens das células que toca e nenhum longe; os golpes com forma continuam acertando quem devem | `U Gameplay.World.SpatialGrid`, `BATERIA Shapes -Bots 2` (8 de 8, duas vezes) |
| (20/10) Mercado entre dois robôs pelo chat: /sell tira as poções da bolsa; a própria oferta não se compra; /market acha, /buy 1 traz as poções e cobra o preço; o vendedor recebe o preço menos a taxa; a mesma oferta de novo já não existe | `BATERIA Market -Bots 2` (6 de 6, duas vezes), `U Gameplay.Economy.Market` |
| (20/10) Pesca no L_Dev: sem vara avisa; apertar antes da fisgada espanta; a fisgada vem depois da espera; apertar dentro dela traz uma criatura selvagem para a margem | `BATERIA Fishing -Bots 1` (4 de 4, duas vezes), `U Gameplay.World.Fishing` |
| (20/10) Cabeçada no L_Dev: a árvore balança para quem tem Cabeçada; a criatura que cai é selvagem e fica ao lado; depois a árvore descansa | `BATERIA Headbutt -Bots 1` (3 de 3, duas vezes) |
| (20/10) Montar e voar: sem criatura que carregue, o pedido é recusado com o aviso; com Criatura 018 o treinador voa acima do chão e mais rápido; outro toque o põe a pé no chão | `BATERIA Mount -Bots 1`, `U Gameplay.World.Mount` |
| (20/10) Surf: sem criatura que surfe, a água funda devolve o treinador à margem com o aviso; com uma (nível do treinador suficiente), ele nada lá e sem aviso | `BATERIA Surf -Bots 1` (4 de 4, duas vezes), `U Gameplay.World.Surf` |
| (20/10) Baú de escolha no L_Dev: o segundo baú do grupo LakeVault dá os seus itens e grava a escolha; outro baú do grupo depois não dá nada | `BATERIA ChoiceChest -Bots 1` (3 de 3, duas vezes) |
| (20/10) Espelho no L_Dev: ao lado dele uma cor nova do corpo é aceita; de longe nada muda | `BATERIA Mirror -Bots 1` (2 de 2, duas vezes) |
| (20/10) Obstáculo de campo: a árvore que pede Cortar some para todos quando a equipe tem quem corte; a que pede Mergulhar fica; regras e textos | `BATERIA Obstacles -Bots 1` (5 de 5, duas vezes), `U Gameplay.World.FieldObstacle` |
| (20/10) Itens rápidos 3 e 4: a escolha fica gravada; a primeira tecla depois dos golpes usa o item 3 (poção: cura, uma a menos), a seguinte o item 4 (éter com mana cheia: sem efeito); IA_CycleBall troca para o outro tipo de bola e volta | `BATERIA QuickItems -Bots 1` (4 de 4, duas vezes) |
| (20/10) Reviver: sem ninguém desmaiado é "sem efeito" e fica na bolsa; a parceira desmaia, volta para a bola, o Reviver acorda e é gasto. Regras: o primeiro desmaiado que não está fora, metade da vida, ao menos 1 | `BATERIA UseItem -Bots 1` (10 de 10, duas vezes), `U Gameplay.Items.Use` |
| (20/10) Ataque básico sem mana e rápido; golpe marcado `cast_standing` | `U Gameplay.Move.Upgrades` |
| (19/10) Grupo com dois robôs: convite aceito, as opções do líder (XP e saque) chegam aos dois, o membro não muda as opções, os dois entram juntos na masmorra e saem quando o líder sai, sair do grupo desfaz o grupo de dois | `BATERIA PickBody+Team+Party -Bots 2` (29 de 29, duas vezes) |
| (19/10) Troca de criaturas com dois robôs: os dois veem a criatura na troca, ela muda de dono uma vez só (um a menos, um a mais) e sai do dono antigo | `BATERIA PickBody+Team+TradeCreatures -Bots 2` (22 de 22, duas vezes) |
| (19/10) Troca de criaturas: a que está fora da bola, a de outro, a mesma duas vezes e a última da equipe são recusadas; uma de cada lado troca inteira; equipe cheia recebe no depósito; sem espaço nada muda | `U Gameplay.Social.TradeCreatures` |
| (19/10) Opções do grupo: só o líder muda, bits estranhos caem, o grupo que acaba leva as opções; região: zona com região, cidade do mapa, resto do mapa, duas rotas são duas regiões; líder que cai passa a liderança para o sorteado | `U Gameplay.Social` |
| (19/10) Masmorra em grupo: a criatura da masmorra luta com o membro do grupo e não com um estranho | `U Gameplay.Trainer...` (hostilidade) |
| (19/10) Atacar andando: pernas, quadril e cauda andam, coluna, cabeça e braços atacam; perna presa na coluna anda; corpo sem coluna (peixe) ataca inteiro | `U Gameplay.Creature.AnimLegs` |
| (19/10) Amigos: sem limite de pedidos esperando; lista cheia não aceita ninguém | `U UI.Social.ChatTabs` (FriendRoomLeft) |
| (19/10) Cor dos óculos: o acessório usa a região da cabeça (reproduzido falhando antes da correção) | `U Gameplay.Appearance.Creation.Rules` |
| (14/10) Diário: missão trancada não aparece, abertas antes das feitas, filtros por tipo, contagem nunca passa do pedido; chave da dica por aparelho e só até o nível do tutorial | `U UI.QuestJournal.Lines` |
| (14/10) Baú de escolha: longe é recusado, baú que não existe é recusado, segunda escolha só mostra a primeira; os registros dizem qual foi; o grupo do jogo tem três baús com nome e conteúdo | `U Gameplay.Chests.Choice` |
| (14/10) Mapa: o centro é o meio da foto, +X é para cima, +Y para a direita; L_Starter e L_Dev têm foto | `U UI.Map.Picture` |
| (14/10) Espelho: longe é recusado, mudar o corpo é recusado; a linha do cabelo gira e volta | `U UI.Mirror.Rules` |
| (14/10) Troca: sem espaço não acontece nada; troca justa acontece e a soma das unidades não muda (nada duplica); dinheiro a mais, unidades a mais, pilha do outro e item-chave são recusados sem mudar nada | `U Gameplay.Social.Trade` |
| (14/10) Mochila: descartar e renomear de ponta a ponta com robôs | `BATERIA PickBody+Items`, `PickBody+Team` |
| (14/10) Evolução com brilho, evoluir no depósito, carga do golpe | `BATERIA PickBody+Team+Partner+Moves+Evolve+CreatureDepot` (65 de 65, duas vezes) |
| (13/10) Mochila de tela cheia: andar na grade em duas direções (borda, última linha incompleta) | `U UI.Bag.Full.Navigation` |
| (13/10) Efeitos de ataque: posição do projétil, arco do corte, curvas de tamanho e opacidade, limite de efeitos vivos | `U Gameplay.Moves.Vfx` |
| (13/10) Janelas: laterais se substituem, uma de tela cheia fecha as outras, Esc fecha a aberta antes de abrir o menu | `U Gameplay.Panels.Rules` |
| (13/10) Mochila: só o que está na bolsa e na mochila aparece na mochila; só o que está no depósito aparece no depósito | `U UI.Bag.Panes` |
| (13/10) Shiny: com texturas próprias usa as texturas, sem elas usa o tom dourado, não shiny não usa nada | `U Gameplay.Creatures.ShinyLook` |
| (13/10) Mochila: a que painel cada linha pertence (mochila ou depósito) e o que a mochila pequena mostra por categoria | `U UI.Bag.Panes` |
| (13/10) Bestiário: linhas de resistências, do que libera cada golpe e do que cada evolução pede | `U UI.Dex.Lines` |
| (13/10) Mochila refeita: passos de itens, saque, uso de item e painéis no controle continuam passando | `BATERIA Items, Loot, UseItem, Panels` (rodados em separado) |
| (13/10) Família de animação: todo golpe tem a sua; o clipe da família é usado quando existe, senão o físico ou o especial | `U Gameplay.Moves.AnimFamily`, `U Editor...CreatureData` |
| (13/10) Saque no grupo: o dono sempre, membro do grupo só perto, os outros só depois do prazo | `U Gameplay.Social.LootShare` |
| (13/10) Bateria completa da manhã: 529 de 530 nas duas rodadas (só o `4.10 Panels` conhecido) | `BATERIA` completa |
| (13/10) Criação sem modelos prontos: cada peça de cada conjunto inicial é oferecida uma vez, a escolha padrão é válida, toda combinação de primeira e última peça é aceita, peça fora da lista é recusada, os visuais antigos continuam aceitos, a tela mostra no máximo 12 cores com a padrão primeiro | `U Gameplay.CharacterCreation...`, `U UI.CharacterCreate...` |
| (13/10) Opções: cada valor dentro da faixa, idioma desconhecido vira o padrão, passo do controle, próximos idioma e qualidade, todo texto existe | `U UI.Options.Rules` |
| (13/10) Tela da criatura: as linhas que dependem de número (vida, crescimento, custo, o que falta para evoluir) | `U UI.CreatureScreen.Lines` |
| (13/10) Mochila em grade: a categoria de cada tipo de item e as ações que cada célula oferece | `U UI.Bag.Grid` |
| (13/10) Estados: ordem fixa dos seis, código de 2 ou 3 letras nas duas línguas, segundos arredondados para cima e nunca zero; textos de "+N XP" e "+2 Poção" | `U UI.Status.Chips`, `U UI.Numbers.Texts` |
| (13/10) Crescimento libera golpe: o primeiro golpe aprendido abre no primeiro passo da lista, nenhum além da lista; seis passos no dado | `U Gameplay.Growth.Rules` |
| (13/10) Amigos: leitura da resposta do banco (amigos com personagens e online, pedidos recebidos e enviados, linhas inválidas ficam de fora) | `U Online.Friends.Answers` |
| (13/10) Crescimento: as quatro faixas, o custo de cada um dos 20 passos (2, 3, 4, 5, 6), 20 cubos por faixa, o item do cubo de cada elemento e nível, o multiplicador por passo, cada resposta do pedido, evolução só com a faixa completa | `U Gameplay.Growth.Rules` |
| (13/10) Evolução recusada por falta de crescimento tem a sua resposta e o seu texto; a linha de crescimento do painel de golpes | `U Gameplay.Evolution...`, `U UI.Answers...`, `U UI.Moves...` |
| (13/10) Energia da masmorra: cheia para quem nunca gastou, 1 ponto a cada 12 minutos, não passa do máximo, os minutos já esperados contam, custo maior que o saldo é recusado; toda dificuldade cabe numa energia cheia e nunca custa menos que a anterior | `U Gameplay.Dungeons.Energy` |
| (13/10) Bônus de grupo: sozinho nada, dois dividem 105 %, quatro dividem 115 % | `U Gameplay.Social.Party` |
| (13/10) Criatura de treinador nunca bate em treinador, nem sem criatura na frente; bate na criatura do desafiante | `U Gameplay.Trainers.Rules`, `U Gameplay.Social.Party` |
| (13/10) Registro do Bestiário por estágio: base, segunda e terceira forma pagam cada vez mais; estágio de cada espécie | `U UI.Dex...` (arquivo `PTDexWidgetTest`) |
| (13/10) Passar a liderança: só o líder, só para um membro, ninguém sai, a ordem dos outros fica | `U Gameplay.Social.Party` |
| (13/10) Lista "Perto de você": sem você e sem quem já é do grupo; o controle para nas pontas da lista | `U UI.Social.Texts` |
| (13/10) Missão paga o dinheiro que está no dado da missão (o teste não guarda mais cópia do número) | `BATERIA 8.1 Quests` |
| (13/10) XP dividida no grupo: partes iguais, arredonda para baixo, nunca menos que 1, sozinho leva tudo | `U Gameplay.Social.Party` |
| (13/10) Painel Social: o primeiro nome é o líder; sem grupo não há líder | `U UI.Social.Texts` |
| (13/10) Banco social: pedido de amizade (repetido, a si mesmo), aceitar e remover, bloqueio barra pedido e privado, limite de 100 amigos, grupo só do mesmo mundo e até 4, só o líder remove, líder sai e outro assume, chat com limite de tamanho e de ritmo, quem não é do grupo não lê, tabelas fechadas, as duas listas de pendentes | `SQL Backend/supabase/tests/m8_social_test.sql` (29 conferências) |
| (13/10) Chat: linha aparada e em uma linha só, vazia ou com mais de 200 caracteres é recusada, `/p Nome texto` é privado | `U Gameplay.Social.Chat` |
| (13/10) Grupo: convite, recusa, convite vencido, quem convidou lidera, só o líder convida e remove, cheio com 4, vaga tomada no meio do caminho, o próximo vira líder, grupo de um acaba | `U Gameplay.Social.Party` |
| (13/10) Toda resposta do servidor sobre chat e grupo tem texto, e todo canal tem nome (nas duas línguas) | `U UI.Social.Texts`, `U UI.Text.Languages` |
| (13/10) As cinco ações sociais têm regra de limite de pedidos | `U Gameplay.Net...` (as regras do `.ini`) |
| (13/10) Masmorra: as quatro dificuldades do dado, dificuldade que não existe é recusada, a janela lista as quatro e "agora não" com o nível de cada uma | `U Gameplay.Dungeons.Rules` |
| (13/10) Economia sem dinheiro em drop: o saque só tem itens; duas pessoas no mesmo corpo com duas linhas | `BATERIA 4.1 Loot`, `4.12 Contested` (rodados em separado; a bateria completa é sua) |
| (13/10) Evolução nos níveis novos (20 e 50) e forma evoluída usável no nível em que evolui | `U Gameplay.Evolution.Data`, `BATERIA Evolve` |
| (13/10) Registrar no Bestiário: uma vez só, nunca o que não foi visto, a marca sobrevive ao salvamento, os três textos do botão | `U Gameplay.Persistence.Snapshot`, `U UI.Dex.Lines` |
| (13/10) Shiny: multiplicador de captura na faixa de cerca de 8 % | `U Gameplay.Dex...` (arquivo `PTDexTest`) |
| (noite, masmorras) Controle direto: quando o cliente avisa a direção (começou, parou, virou, de tempos em tempos), para onde o servidor manda a criatura, quando a esquiva pode sair (recarga, desmaiada, dormindo) | `U Gameplay.DirectControl.Rules` |
| (noite, masmorras) Masmorra: o pedido de entrada (não existe, sem criatura, já ocupado), onde a onda nasce (num anel, nunca no mesmo ponto), quando perde, a lista do projeto sem erro, os avisos com texto | `U Gameplay.Dungeons.Rules` |
| (noite) Criatura de treinador e de masmorra sabe os golpes do nível dela | `U Gameplay.Loot...` (teste dos golpes de chefe, no arquivo `PTKillCreditTest`) |
| (noite) IA: cura só machucada, bônus só sem bônus ativo, golpe de efeito não é repetido em quem já tem o efeito | `U Gameplay.Wild.EffectMoves` |
| (noite) Golpe que enfraquece o alvo: o atributo cai e o bônus próprio do alvo continua | `U Gameplay.Combat.StatusEffects` |
| (noite) Bestiário: onde encontrar (gerado das tabelas), fraquezas pela tabela de tipos, golpes com o nível | `U UI.Dex.Lines` |
| (noite) Nome em cima do NPC virado para a câmera; a fala de quem já foi vencido é o nó "after"; a lista de treinadores (11) e as 17 conversas sem erro | `U Gameplay.Trainers.Rules`, `U Gameplay.Dialogue.Data` |
| **Falta escrever (item 76):** passos da bateria para masmorra e controle direto com dois robôs | — |
| (tarde, lista longa) Treinador do mapa: a equipe que ele manda (o rival começa com a criatura dele), o pedido de luta (não existe, já venceu, já está lutando, sem criatura), quem ainda pode lutar, quando perde (desmaiou, ninguém de pé, foi embora), a lista do projeto sem erro e os avisos com texto | `U Gameplay.Trainers.Rules` |
| (tarde, lista longa) Criatura de treinador: só o lado do desafiante bate nela e apanha dela; outro jogador e criatura selvagem não; nunca é capturada | `U Gameplay.Trainers.Rules` |
| (tarde, lista longa) Shiny: selvagem multiplica vida e ataque (junto com o de Líder), capturado fica com uma vantagem menor, quem não é shiny não ganha nada | `U Gameplay.SpawnTable.LeaderRoll` |
| (tarde, lista longa) Evoluir só por nível: no nível a linha evolui, abaixo dele só diz o nível | `U UI.Moves` |
| (tarde, lista longa) Apelido em cima da criatura: aparece no lugar da espécie, vazio ou só espaços mostra a espécie, nunca é traduzido | `U Gameplay.Creature.NicknameOverHead` |
| (tarde, lista longa) Menu Start: os 12 azulejos do canvas com texto e ícone, o caminho do controle pela grade e pela linha de itens rápidos, a porcentagem de XP | `U UI.StartMenu.Rules`, `U UI.Hud.Canvas` (os 14 ícones existem) |
| (tarde, lista longa) Bestiário completo: número com três dígitos, os três filtros, a linha de evolução a partir da primeira forma (sem laço), o caminho do controle pela grade | `U UI.Dex.Lines` |
| (tarde, lista longa) Sono, Congelamento e Confusão: quando o golpe não sai (dormindo e congelado sempre, confuso por sorteio e se machuca, paralisia como antes), o que acorda (qualquer dano) e o que descongela (só fogo), gelo nunca congela; aplicados num corpo de verdade e tirados pelo golpe certo | `U Gameplay.Combat.StatusEffects` |
| (tarde, lista longa) Voltar no último ponto de cura: a marca diz o mapa e quem curou, vale só no mapa dela, a nova apaga a antiga e as outras marcas ficam | `U Gameplay.Framework.RespawnCenter` |
| (tarde, lista longa) Aviso de interação: fica à direita da coisa, passa para o outro lado na borda, nunca sai da tela | `U UI.Interaction.Prompt` |
| (tarde, lista longa) Golpe em si mesmo com bônus: o atributo certo sobe pelo multiplicador, um bônus novo entra no lugar do antigo, vida não pode ser aumentada assim, nome desconhecido é recusado; e a regra dos dados "evoluir nunca perde golpes" | `U Gameplay.Combat.StatusEffects`, `U Gameplay.Evolution.Data` |
| (tarde, lista longa) Cura como número: mostra o que voltou, nada para subida pequena, para dano ou para quem volta do zero; escrito com "+" | `U Gameplay.Combat.HitFeedback` |
| **Falta escrever (item 38):** um passo da bateria com dois robôs para a luta de treinador (o segundo não consegue bater na criatura do primeiro) | — |
| (noite) Itens rápidos: quais espaços existem, a escolha vence o padrão, a troca passa por cada item usável carregado e volta ao "não escolhido", a escolha é escrita no salvamento como `Quick.N` e volta ao carregar | `U Gameplay.Items.QuickItems` |
| (noite) NPC: vira para quem está perto, nunca além do limite, e sem ninguém perto olha para o lado sorteado | `U Gameplay.Appearance.Creation.Rules` |
| (noite) Com o pacote local: 2 corpos, 80 aparências de criação e 7 NPCs, todas aceitas | `U Gameplay.Appearance.Creation.Catalog` com `-PTModularCatalog` |
| (tarde) Toda aparência que a tela de criação oferece no catálogo em uso é aceita pelo servidor como pedido de jogador e sobrevive à ida e volta do banco; todo NPC do catálogo consegue vestir a sua aparência (com o pacote local: 2 corpos, 24 aparências, 7 NPCs) | `U Gameplay.Appearance.Creation.Catalog` (rodar com `-PTModularCatalog`) |
| (tarde) Aparência de NPC: veste o que o dado diz, roupa que não serve no corpo ou cabelo de outro corpo deixa o NPC sem figura (fica o bloco), sem roupa indicada usa a inicial | `U Gameplay.Appearance.Creation.Rules` |
| (tarde) Clique na barra: acha o espaço sob o cursor, nunca um escondido, nada nos vãos | `U UI.Hud.Canvas` |
| (tarde) Nível máximo 999: a curva de XP sobe sem cair até o fim e o último nível não pede XP | `U UI.Progression` |
| Trocar de corpo tira a parte que só serve no corpo antigo e põe a do corpo novo; peça que não carregou some; catálogo de partes recusa malha dupla, escala negativa e cor fora de 0 a 1; a cor da parte não usa o espaço da pele | `U Gameplay.Appearance.BodyParts.Rules` |
| Criação de personagem: quais corpos, penteados e conjuntos de roupa são oferecidos; qualquer escolha (mesmo uma que não existe) vira uma aparência que o servidor aceita; roupa paga nunca entra num conjunto inicial | `U Gameplay.Appearance.Creation.Rules` |
| Criação: o aviso certo para nome curto, longo ou com número; as listas dão a volta; os nomes do "Sortear" são nomes aceitos; todo texto existe | `U UI.Login.CharacterCreate` |
| Desmaio: perde 5 % do XP dentro do nível, arredondado para baixo, nunca o nível; a contagem mostra segundos inteiros | `U UI.Progression` (linhas de "faint") |
| Desmaio: o salvamento do personagem é **igual** antes e depois, fora o XP (nada perdido, nada duplicado: itens, dinheiro, criaturas, Bestiário, registros) | `B Death` (verificação nova no servidor) |
| Número de dano: neutro, super eficaz, pouco eficaz, imune ou erro, a partir do que o servidor manda; o texto e a legenda de cada caso | `U Gameplay.Combat.HitFeedback` |
| Janela de saque: as linhas (nome, quantidade, dinheiro por último e marcado como dinheiro) | `U UI.LootWindow` (linhas de "Rows") |
| O material da captura do personagem (`M_PT_UI_Capture`) está no projeto | `U UI.HudCanvas` |

# Verificação automática dos testes manuais

Feito em 09/10/2026. Cada linha de `docs/testes-pendentes.md` foi classificada:
- **BATERIA:** o esperado é um número, um texto de aviso, um estado do servidor ou uma linha de log. Um teste confere.
- **MANUAL:** depende de ver, ouvir, sentir ou de um dispositivo de verdade na mão.
- **PARCIAL:** tem as duas coisas. A lógica tem teste; sobra para você só o que é de olho.

**Onde está a prova:** `B 4.12` é o passo 4.12 da bateria de aceitação (robôs jogando num servidor dedicado, com atraso e
perda de pacote); `U Nome` é o teste de unidade `PT.<módulo>.Nome`. Rodada de referência: `20261006-084615` (build sem avisos,
122 testes de unidade, o cenário duas vezes). Os textos de aviso são conferidos letra por letra em `PT.UI.Text.Answers`.

## Validação integrada atual — 08/10/2026

### Pacote Unity modular — escopos separados

| Escopo executado nesta entrega | Resultado / evidência |
|---|---|
| Segurança do extrator | 7/0; Tools/assets/test_unitypackage_extract.py; traversal, nomes Windows, links/duplicatas, destino e preservação |
| Extração final/idempotência | 620 registros; SHA original preservado; Saved/modular-extraction-final.log |
| Auditoria Blender instalada | 106 FBX lidos, sem execução de C#; inventário local blender-audit.json |
| PNG/GUID Unity | 136 PNG ≤2048,309 YAML; LightingData binário de preview não decodificado; unity-reference-audit.json |
| Build Unreal atualizado | 7 ações, exit0, zero erros/avisos de compilação; rodada20261008-125253/build.log |
| Unidades nativas da base | 136/0; rodada20261008-125253/unit/index.json |
| Multiplayer **da base existente** | 3 robôs, uma rodada523/0; scenario-1/server.json; NÃO usa o novo pacote |
| Assets locais persistidos | 144/0, commandlet novo, zero erros/avisos; Saved/Logs/modular-validate-final.log e unreal-validation.json local |
| Retarget / preparação — correções | Peso em bone terminal detectado em2 tentativas; preservado. Assets em memória não salvos:18/44; corrigido save_directory + indentação; rerun exit0 |
| Online | Guard do Run-OnlineSave bloqueou por ambiente sem credenciais; nenhuma sessão iniciada |
| Gameplay do pacote,2 jogadores,criação/NPCs,save e capturas | NÃO executados; não há catálogo/fluxo conectado. Avisos de bind pose masculina e materiais/montagem ainda exigem validação |

Relatório detalhado e retomada: (relatório apagado em 12/10/2026, no histórico do git) (relatório apagado em 12/10/2026, no histórico do git).
Números de referência abaixo pertencem à integração anterior; não são prova do pacote novo.

Build Unreal atualizado aprovado, catálogo/material próprios reimportados pelo commandlet e assets validados.
Unidades: **136/0**. Diagnóstico com dois robôs: **41/0** (`20261008-093253`), incluindo parte, remoção,
IDs/slider reservado inválidos e View curto/longo. Bateria final com três robôs: **523/0 + 523/0**
(`20261008-093641`), sem filtros. Injeção automatizada de ações não substitui controle ou toque físico.
Run-OnlineSave bloqueado: PT_LOGIN_EMAIL/PASSWORD/CHARACTER ausentes. Save nativo e SQL anterior não
comprovam reconexão pelo jogo. SQL 71/0, Python 10/10 e helper MSVC 11/11 são resultados anteriores,
não reexecutados nesta passagem. Nenhum benchmark novo: -SkipPerf. Capturas e diferenças no checkpoint
(relatório apagado em 12/10/2026, no histórico do git) (relatório apagado em 12/10/2026, no histórico do git).

Falhas diagnosticadas e corrigidas: alias do próprio array em BodyParts.Rules; WireSize conservando
22 valores originais e contabilizando 10 novos explicitamente (ADR-007); recorte SetBody requer Dye.
Dois testes nativos contêm warnings esperados de fixtures negativas; zero warning de compilador.
Pendentes automáticos: save/load online pelo jogo; CPD visual/paletas e orçamento real de rede;
cobertura de sprites em todas as telas e fluxos de conta/personagem ainda não entregues.

## Retomada anterior — 08/10/2026: diagnóstico e verificações executadas

Relatório: (relatório apagado em 12/10/2026, no histórico do git) (relatório apagado em 12/10/2026, no histórico do git).
Resultados finais: MSVC helper de View 11/11; Python importador 10/10; SQL contas 35/0,
servidor 23/0, save 9/0 e XP 4/0 — **71 verificações SQL, zero falhas**, com rollback.
Contas falhou inicialmente em 2 checks por fixture concorrendo com servidor Dev; mundo temporário resolve.
Save inclui IDs/paletas/sliders, save parcial e formato antigo; não substitui Run-OnlineSave pelo jogo.
Auditoria: 65 referências e 15 espécies; nenhuma arte local rastreada.

Unidades Unreal, build nativo, bateria e screenshots de gameplay **não executados** nesta retomada.
MCP PIE iniciou três treinadores, depois foi encerrado por nós; não é teste de replicação de partes.
Captura examinada era viewport do editor, sem HUD, descartada como prova de canvas.
Editor preexistente preservado; interface recusada pela revisão automática; MCP sem compilação exposta.
Blender addon inacessível. Conta online sem variáveis necessárias.
Automáticos pendentes: compilar DeviceCoverage e BodyParts.Rules/Save ampliados, reimportar rotação,
cenário com dois robôs para montagem/CPD/rejeições/privacidade e Run-OnlineSave; depois bateria duas rodadas.

## Sessão anterior de 08/10/2026 — histórico, não resultado atual

Retomada autônoma: duas tentativas novas de `Run-Acceptance.ps1 -ScenarioRuns 1 -SkipPerf`
recusadas no setup por editor PID 27144 aberto. Não houve execução do compilador nem dos testes nativos.
`Tools/test/audit_local_inputs.py` passou: 65 telas indexadas presentes, 15/15 espécies com fonte local,
ícone/retrato importados e asset genérico de tipo; zero arquivos de arte local rastreados.
É um portão de arquivos, não comprovação do render ou de sprites em todas as telas.
Os nove testes CSV foram reexecutados e passaram. Variáveis da conta de teste online ausentes;
o teste real do banco não foi iniciado. Fila/pontos de retomada: `docs/fila.md`.

| Verificação | Resultado e prova |
|---|---|
| CSV: IDs uint8, duplicatas, malha ambígua, osso ausente, NaN e paletas inválidas | PASS: 9 testes, `Tools/test/test_body_parts_data.py`, Python da engine com `-B` |
| Importação idempotente do catálogo e material CPD | PASS: retry exit 0, zero erros/warnings; `Saved/Logs/body-parts-import-retry.log` |
| Build antes dos testes novos | Up-to-date; não prova a compilação dos testes novos |
| Build depois dos testes novos | BLOQUEADO duas vezes: Live Coding ativo no editor preexistente PID 27144 |
| `PT.Gameplay.Appearance.BodyParts.Rules` e `.Save` | ESCRITOS, NÃO COMPILADOS/EXECUTADOS; `Source/PTGameplay/Private/Tests/PTBodyPartsTest.cpp` |
| `PT.UI.Input.DeviceCoverage`, bateria de uma rodada e fechamento com duas | NÃO EXECUTADOS: o roteiro recusa editor aberto |
| Replicação das partes e componentes visuais | PENDENTE AUTOMÁTICO: acrescentar cenário com dois robôs, não delegar ao usuário |
| Aparência salva/carregada no banco | PENDENTE AUTOMÁTICO: integrar `Run-OnlineSave.ps1`; teste JSON não equivale a banco |
| Ícone/retrato ou substituto em todas as espécies e telas | PENDENTE AUTOMÁTICO: cobertura completa do bloco 3 falta |

As aprovações abaixo são históricas. `Saved/Automation/PTTest/20261008-023534/summary.json` registra 133 testes,
não os 135 citados no devlog anterior, e não contém os dois testes novos desta sessão.

## Resumo histórico
| | Linhas |
|---|---|
| BATERIA que passou | 74 |
| BATERIA que falhou | 0 |
| PARCIAL: a lógica passou, falta só olhar | 28 |
| MANUAL | 13 |
| Seriam de bateria, mas ainda não têm teste (ficam com você) | 0 |
| Linha desatualizada (o jogo mudou depois dela) | 1 |
| **Total** | **116** |

**Testes novos escritos para esta verificação:**
- Passo **4.12 Contested**, com dois robôs no mesmo corpo: dentro do tempo do dono o outro jogador não recebe o aviso
  de Loot e a bola dele volta com "Someone else defeated it"; a linha marcada vem sozinha; depois do tempo do dono os dois
  pedem tudo ao mesmo tempo e o servidor soma (cada item foi para um só); os dois lançam a bola no mesmo instante (uma
  captura, a outra recusada e guardada); um segundo corpo é deixado e o saque some com ele.
- Passo **4.11 PartnerOrders**: Ficar / Voltar e o ataque básico automático (ligado só nesse passo).
- Passo **4.3 Status**, dois itens a mais: sem alvo o comando cai no parceiro; a cura completa tira o status.
- `PT.Gameplay.Combat.BigNumbers`: vida de cada espécie, do treinador e a cura das poções, sempre derivadas da escala.
- `PT.UI.Text.Answers`: 40 textos de aviso, letra por letra. `PT.Gameplay.Partner.Stay`. As palavras do `PTCheckCapability`.

**O que a bateria achou:** nenhum defeito do jogo. Dois ajustes foram do próprio roteiro de teste:
- "A ball is already on it." só aparece numa corrida de verdade (as duas bolas dentro do atraso da rede). Meio segundo
  depois, o jogo do segundo jogador já sabe que há uma bola no corpo e responde "No fainted creature in reach." sem
  nem perguntar ao servidor. O teste manual 9 da captura deve ser lido assim.
- O passo antigo 4.5 (moldes) falhou uma vez em seis rodadas (uma selvagem passiva saiu do círculo antes do golpe). Não
  é defeito do jogo; fica anotado no devlog.

## Acrescentado em 21/10

| O que a máquina confere | Estado | Onde |
|---|---|---|
| As teclas depois dos golpes usam os itens rápidos: a 7 o terceiro, a 8 o quarto; uma tecla de golpe não é item | passou | U `PT.UI.Hud.Canvas` |
| A tecla escrita em cada item rápido: Q, R, 7 e 8 no teclado; LT + botão no controle para os dois últimos | passou | U `PT.UI.Hud.Canvas` |
| Os três materiais da HUD e os cinco ícones de traço existem no projeto | passou | U `PT.UI.Hud.Canvas` |
| A "pizza" da recarga: metade do tempo é meia fatia; nunca mais que inteira | passou | U `PT.UI.Hud.Canvas` |
| Os três materiais compilam sem erro | passou | script `ui_materials.py` (falha se não compilar) |
| A Baga Oran existe no catálogo de itens, com nome nos dois idiomas | passou | script `m3_item_data.py`; U `PT.UI.Text.Languages` |
| Com tudo isso, os robôs continuam usando item, golpes e captura como antes | passou | B bateria completa |

## Acrescentado em 20/10

| O que a máquina confere | Estado | Onde |
|---|---|---|
| Seis golpes em jogo: o sexto espaço vale, o sétimo é recusado; a ficha continua com lugar para oito | passou | U `PT.Gameplay.Move.UpgradeChecks` |
| O painel de golpes oferece só os espaços em jogo | passou | U `PT.UI.Moves.Rows` |
| A barra: 3 de cada lado; o de fora desce 14 px, o do meio 6, o de dentro 0, nos dois lados | passou | U `PT.UI.Hud.Canvas` |
| O anel do orbe: a metade da vida sobe pela esquerda a partir de baixo, a do MP pela direita | passou | U `PT.UI.Hud.Canvas` |
| O orbe mostra o treinador sem criatura fora ou quando o botão pede; senão a criatura | passou | U `PT.UI.Hud.Canvas` |
| Botões do canto: tecla só no que funciona (Mochila); Mapa e Menu sem tecla | passou | U `PT.UI.Hud.Canvas` |
| barra da equipe: criatura saudável na bola não tem etiqueta; a dica muda com teclado, controle e toque; "ATIVO" nos dois idiomas | passou | U `PT.UI.Hud.Canvas`; U `PT.UI.Text.Answers`; U `PT.UI.Text.Languages` |
| Com 6 golpes, os robôs continuam equipando, melhorando e usando golpes pelo painel e pela barra | passou | B passos Moves, MoveUpgrade, Panels, Shapes |
| O pacote de personagens fica desligado para os robôs (corpos do jogo) | passou | B passos PickBody, SetBody, Look |

## Acrescentado em 19/10

| O que a máquina confere | Estado | Onde |
|---|---|---|
| O modelo local do treinador só é usado quando está ligado e o arquivo local tem aquele corpo; uma transformação (look) continua ganhando | passou | U `PT.Gameplay.Appearance.Catalog` |
| O arquivo local fica sempre fora do conteúdo do projeto (`/Game/_LocalPlaceholder/`) | passou | U `PT.Gameplay.Appearance.Catalog` |
| Com os robôs (corpos cinza) nada da aparência mudou: escolher corpo, tingir, vestir, transformar | passou | B passos PickBody, Dye, Wear, Unwear, SetBody, Look |
| O pacote de personagens medido contra o orçamento (ossos, triângulos, LODs, texturas) | medido | script `pack_characters_audit.py` (tabela em `docs/pipeline/external-art.md`) |

## Acrescentado em 18/10

| O que a máquina confere | Estado | Onde |
|---|---|---|
| Captura de uma chance só: a bola quebra, a bola é gasta, **o corpo some** e nada entra na equipe | passou | B passo Capture |
| A captura seguinte, em outra criatura, entra na equipe com a bola certa; duas bolas gastas em dois arremessos | passou | B passo Capture |
| Duas bolas no mesmo corpo ao mesmo tempo: uma captura, a outra é recusada e fica com a bola | passou | B passo Contested |
| O texto de quando a bola quebra ("escapou") existe nos dois idiomas | passou | U `PT.UI.Text.Answers`; U `PT.UI.Text.Languages` |
| Mira da bola: com mouse a tecla mira, no controle e no toque lança direto; clique num corpo ao alcance lança, longe avisa, em qualquer outro lugar guarda a bola | passou | U `PT.Gameplay.SpawnTable.LeaderRoll` |
| A caixa de conversa fecha depois que o treinador andou 2,5 m; não fecha por um passo | passou | U `PT.Gameplay.SpawnTable.LeaderRoll` |
| Porta: abre com alguém perto, fica fechada com alguém longe. Telhado: some para quem está dentro, não para quem está na porta | passou | U `PT.Gameplay.SpawnTable.LeaderRoll` |
| No `L_Starter` existe caminho a pé, inteiro, da praça até dentro do laboratório e da casa; o lago continua fechado | passou | script `m7_starter_map.py` (falha se não houver) |

## Acrescentado em 17/10

| O que a máquina confere | Estado | Onde |
|---|---|---|
| O minimapa: o que está à frente da câmera fica em cima, à direita fica à direita, gira com a câmera, fora do alcance não aparece | passou | U `PT.UI.Hud.Canvas` |
| O nome do lugar: a chave do mapa, e a da vila dentro da área segura | passou | U `PT.UI.Hud.Canvas` |
| Os botões do canto têm tecla no teclado e no controle, nenhuma no toque, e texto nos dois idiomas | passou | U `PT.UI.Hud.Canvas`; U `PT.UI.Text.Languages` |
| Em tela 4:3 os botões do canto sobem para não bater na barra de golpes | passou | U `PT.UI.Hud.Canvas` |
| Avisos: cada tipo de anúncio tem etiqueta e cor; aviso vencido sai e o mais antigo cede a vez quando passam de quatro | passou | U `PT.UI.Hud.Canvas` |
| Anúncio da equipe: o servidor corta para uma linha de até 200 letras e recusa o vazio | passou | U `PT.UI.Hud.Canvas` |
| Anúncio da equipe chega uma vez a cada um dos três jogadores, com o tipo e o texto certos | passou | B passo StaffGate (3 robôs) |
| Jogador sem cargo não consegue anunciar (`PTAnnounce`) | passou | B passo StaffGate |
| Missões, as regras: aberta só depois da anterior; só conta o que a missão pede; a contagem nunca passa do pedido | passou | U `PT.Gameplay.Quests.Rules` |
| Missões, a lista do projeto: sem id repetido, sem requisito que não existe, com texto nos dois idiomas; 5 missões e 10 conquistas; a primeira é falar com o professor | passou | U `PT.Gameplay.Quests.Rules`; U `PT.UI.Text.Languages` |
| Missões no salvamento: a concluída e a contagem pela metade voltam iguais | passou | U `PT.Gameplay.Quests.Rules` |
| Missão fechada não anda; a conquista do mesmo acontecimento anda | passou | B passo Quests |
| Falar com o professor conclui a primeira e abre a segunda; o inicial conclui a segunda e paga 5 bolas | passou | B passo Quests |
| Chegar à rota paga 3 poções; cinco derrotas concluem a seguinte e pagam 300 de dinheiro | passou | B passo Quests |
| Estar em outro lugar não conclui missão de lugar | passou | B passo Quests |
| As missões de um jogador não chegam aos outros, e o que ele faz não mexe nas deles | passou | B passo Quests (3 robôs) |
| Jogador sem cargo não consegue usar `PTQuestEvent` | passou | B passo StaffGate |
| O rastreador: "3/5" só quando a missão pede mais de um; aviso de atualizada e de concluída | passou | U `PT.UI.Hud.Canvas` |

## Acrescentado em 10/10
Regra nova do Evando: o que a máquina consegue testar **nem entra** na lista dele. As linhas de bateria saíram de
`docs/testes-pendentes.md`; este arquivo é o registro delas.

| O que | Resultado | Evidência |
|---|---|---|
| Nada é selecionado sozinho: só um comando de ataque escolhe a criatura da frente (controle e toque) | passou | U `SpawnTable` ("Gamepad or touch, nothing selected...", "With a mouse the player clicks", "A living selection is kept") |
| "Ficar" termina o ataque automático e mantém a seleção | passou | B 4.11 "Stay ends the automatic Attack and the target stays selected" |
| "Voltar" com o alvo ainda selecionado: o parceiro volta para o treinador, não para o alvo | passou | B 4.11 (243 cm do treinador, alvo a 8 m e selecionado) |
| A barra da equipe diz o que a criatura solta faz: "Staying", "Attacking" | passou | B 4.11 "the owner's HUD state follows the partner"; U `Partner.Stay` (`DescribeOrder`); U `UI.Text.Answers` |
| Mini-chefe e Capitão Shadow têm linhas próprias de drop (condição MINIBOSS) | passou | U `Items.LootRoll` ("A Leader doesn't get the mini-boss row", "A mini-boss: the common rows, the Leader row and its own") |
| Cada um dos 18 tipos tem ícone e o arquivo existe | passou | U `UI.MoveBar.TypeIcons` |
| As duas selvagens do passo 4.5 ficam paradas (o passo falhava 1 vez em 6) | passou | B 4.5 nas rodadas de 10/10 |

## Acrescentado em 15/10
| O que | Resultado | Evidência |
|---|---|---|
| Toda chave de texto de todas as tabelas (interface, mundo, combate, itens, diálogo, variantes) tem o texto em pt-BR, com os mesmos argumentos `{...}` do inglês | passou | U `PT.UI.Text.Languages` |
| Os acentos chegam inteiros ("nível", "Poção", frase com vírgula e aspas) | passou | U `PT.UI.Text.Languages` |
| Com o idioma em pt-BR o jogo mostra português, inclusive num texto criado antes da troca e numa fala de diálogo; de volta ao inglês, mostra inglês | passou | U `PT.UI.Text.Languages` |
| Nenhum texto escrito direto no código da interface | passou | U `PT.UI.Text.Languages` (varre `Source/PTUI`) |
| Toda chave de texto citada no código existe numa tabela | passou | U `PT.UI.Text.Languages` (varre PTUI, PTGameplay e PTOnline) |
| O jogo pega o idioma do jogador; servidor, bateria e testes ficam em inglês; a escolha dá a volta | passou | U `PT.UI.Text.Languages` |
| As 9 fontes vêm só do Google Fonts e têm as letras acentuadas do português | passou | `Tools/ui/fetch_fonts.py` (`RESULT: OK`) |
| As 9 fontes viraram assets | passou | `Tools/unreal/ui_import_fonts.py` (`RESULT: OK`) |
| XP: falta pouco e guarda; passa de nível sem sobra; um ganho grande paga vários níveis; o nível 99 é o último; ganho negativo não tira nada | passou | U `PT.Gameplay.Progression.Xp` |
| XP por abate segue a vida da vítima (Líder e mini-chefe pagam mais); nunca menos que 1 | passou | U `PT.Gameplay.Progression.Xp` |
| A curva do projeto: todo nível pede XP, nunca menos que o anterior; o primeiro nível custa de 2 a 20 abates | passou | U `PT.Gameplay.Progression.Xp` |
| XP da criatura vira ponto de golpe a cada degrau | passou | U `PT.Gameplay.Progression.Xp` |
| O XP é salvo e volta; save antigo (sem XP) começa em 0; um save que não manda XP não o apaga; nunca negativo | passou | U `PT.Gameplay.Progression.Xp`; SQL `m5_trainer_xp_test.sql` (4) |
| A pílula escreve XP, quanto falta e o percento (nunca 100 % antes de completar) | passou | U `PT.Gameplay.Progression.Xp` |
| O arco de vida do orbe: cheio, metade, um fiapo ainda mostra um pedaço, zero não mostra nada | passou | U `PT.UI.Hud.Canvas` |
| As teclas da barra: número no teclado; A, Y, X, B e LT + letra no controle, uma para cada espaço | passou | U `PT.UI.Hud.Canvas` |
| "+N XP" só para ganho dentro do nível; nível novo mostra o cartão; os textos existem nos dois idiomas | passou | U `PT.UI.Hud.Canvas`; U `PT.UI.Text.Languages` |

## Acrescentado em 14/10
| O que | Resultado | Evidência |
|---|---|---|
| Entrar com a mesma conta uma segunda vez: a cópia antiga é avisada, salva e encerrada antes de a nova carregar; nada duplica nem se perde | passou | `Tools/test/Run-OnlineSave.ps1`, sessão 4 (dois clientes de verdade; 19 verificações ao todo) |
| Um save antigo (formato 1) continua carregando; um save de formato mais novo que o jogo é recusado | passou | U `PT.Gameplay.Persistence.OldSaves` |
| Correio esperando (com o item dentro) e baú já aberto voltam depois de salvar e carregar | passou | U `PT.Gameplay.Persistence.Snapshot`; SQL `m5_save_format_test.sql` (6) |
| No banco: formato gravado, correio reclamado some, registro de baú nunca some, save parcial mantém os dois | passou | SQL `Backend/supabase/tests/m5_save_format_test.sql` (6) |
| Queda de conexão em combate: o corpo fica; fora de combate ou morto sai na hora; 0 s desliga | passou | U `PT.Gameplay.Interaction.FaceButton` |
| Senha: 8 caracteres com letra e número; espera depois de 5 senhas erradas (30 s, crescendo até 5 min) | passou | U `PT.Online.Client` |
| Tela de login: "esqueci a senha" sempre; "mandar a confirmação de novo" só quando faz sentido | passou | U `PT.UI.Login.Rows` |
| Teclado na tela: dá para digitar um e-mail; maiúscula, apagar, espaço, limite; o controle anda pelas teclas e dá a volta | passou | U `PT.UI.Login.Rows` |
| Botão A é o golpe 1 e o botão de contexto | passou | U `PT.Gameplay.Interaction.FaceButton`; U `PT.UI.Input.DeviceCoverage` |
| Portas: destino que não existe, longe, em combate, sem criatura quando pede | passou | U `PT.Gameplay.Dialogue.Data` |
| L_Starter: cada porta leva a outra que existe, os pontos de chegada têm navegação, e não se chega às salas andando | passou | `Tools/unreal/m7_starter_map.py` (falha se não) |
| Conversas: toda conversa tem começo, 1 a 4 respostas, resposta que leva a algo que existe, texto na tabela, ação que um NPC faz | passou | U `PT.Gameplay.Dialogue.Data` (os dados do projeto) |
| O curandeiro pergunta antes de curar (curar é uma resposta, e dá para dizer não); `{Player}` vira o nome | passou | U `PT.Gameplay.Dialogue.Data` |
| O rival diz qual criatura pegou a partir da marca do personagem | passou | U `PT.Gameplay.Dialogue.Data` |
| Loja em páginas: 4 por página, "More..." só quando há mais | passou | U `PT.Gameplay.Dialogue.Data` |
| HUD do canvas: os golpes se dividem igual dos dois lados do orbe; o que o orbe e os espaços escrevem (tempo de recarga, "300/900", nunca acima do máximo) | passou | U `PT.UI.Hud.Canvas` |
| HUD do canvas: a barrinha de vida da barra da equipe (metade, desmaiada, nunca acima de cheia); verde, dourado e vermelho pela vida; os 18 tipos têm cor | passou | U `PT.UI.Hud.Canvas` |
| A HUD nova não quebrou nenhum passo da bateria (os robôs usam os golpes e a barra da equipe) | passou | bateria completa, duas rodadas |

## Acrescentado em 13/10
| O que | Resultado | Evidência |
|---|---|---|
| "Jogar" leva ao servidor; o servidor resgata o ticket, carrega o personagem e você nasce com o nome dele | passou | `Tools/test/Run-OnlineSave.ps1` (servidor e cliente de verdade contra o banco de desenvolvimento) |
| Uma criatura ganha é salva na hora; **derrubar o servidor** logo depois não perde a criatura | passou | `Run-OnlineSave.ps1`, sessão 1 e 2 |
| Fechar o jogo e voltar encontra criaturas, itens e dinheiro | passou | `Run-OnlineSave.ps1`, sessão 2 e 3 |
| O que se salva volta igual: equipe, depósito, itens e o lugar de cada um, dinheiro, nível, Bestiário, marcas de "uma vez por personagem" | passou | U `PT.Gameplay.Persistence.Snapshot` |
| Um personagem sem mudança não é salvo de novo | passou | U `PT.Gameplay.Persistence.Snapshot` |
| Portas do servidor no banco: registrar, heartbeat, carregar, salvar com versão, versão velha recusada, salvar sem sessão recusado, uma sessão por conta, jogador não consegue chamar | passou | SQL `Backend/supabase/tests/m5_server_test.sql` (23) |
| Regras do servidor: sem backend tudo como antes; na bateria nunca; ticket exigido ou não; servidor sem registro | passou | U `PT.Online.Client` |
| O jogo abre no login só no jogo standalone ou empacotado (nunca no PIE nem na bateria) | passou | U `PT.UI.Login.Rows` |
| O endereço do backend no `.ini` é lido inteiro | passou | U `PT.Online.Client` |
| Botão A do controle: interage com algo usável na frente e fora de combate; senão é o golpe | passou | U `PT.Gameplay.Interaction.FaceButton` |
| Inicial: escolher uma vez; a segunda tentativa é recusada; longe do professor é recusado; espécie fora das três é recusada; apelido só com letras | passou | U `PT.Gameplay.Creature.Starter` |
| Inicial: a criatura entra na equipe como "Starter", com o potencial sorteado, e o que é salvo leva a criatura e a marca (reconectar mantém) | passou | U `PT.Gameplay.Creature.Starter`; U `PT.Gameplay.Persistence.Snapshot` |
| O rival fica com o tipo que vence o seu (planta → fogo → água → planta) | passou | U `PT.Gameplay.Creature.Starter` |
| Personagem do banco nunca recebe o Criatura 004 de teste; no L_Dev e na bateria ele continua; no L_Starter ninguém recebe | passou | U `PT.Gameplay.Creature.Starter`; a bateria inteira (inalterada) |
| O portão devolve quem não tem criatura e deixa passar quem tem; zona segura continua segura quando zonas se somam | passou | U `PT.Gameplay.Creature.Starter` |
| Os avisos novos têm texto ("pegue seu parceiro primeiro", "você já tem a sua primeira criatura") | passou | U `PT.UI.Text.Answers` |
| Dados novos válidos: 12 espécies, 14 golpes, 6 itens, nomes na tabela de textos | passou | U `PT.Editor.*` (validação dos dados de criatura a cada bateria) |
| L_Starter: professor, guarda, vendedor e as 5 zonas com navegação | passou | `Tools/unreal/m7_starter_map.py` (falha se não) |
| Loja: preço de compra e de venda (metade, arredondado para baixo no pedido inteiro); faltando 1 moeda não compra; item que a loja não vende, quantidade 0 ou acima do limite, longe do balcão | passou | U `PT.Gameplay.Item.Shop` |
| Loja: vender mais do que tem é recusado; item preso ao personagem, item-chave, mochila e item sem valor nunca são vendidos; carteira cheia não recebe | passou | U `PT.Gameplay.Item.Shop` |
| Loja: só conta o que está na mochila e nas mochilas extras (o depósito não) | passou | U `PT.Gameplay.Item.Shop` |
| Loja e inicial: todo texto da conversa existe; a loja da vila existe na configuração e cabe na caixa | passou | U `PT.Gameplay.Item.Shop` |
| Drops das 12 espécies novas no catálogo (valor esperado de cada uma calculado) | passou | `Tools/unreal/m4_drop_data.py` (`RESULT: OK`) |

## Acrescentado em 12/10
| O que | Resultado | Evidência |
|---|---|---|
| Nome de personagem: 3 a 16 letras, espaços simples, sem números (no cliente, igual ao banco) | passou | U `PT.Online.Client` (12 casos) |
| O cliente lê certo as respostas do banco (sessão, mundos, personagens, ticket) e traduz cada erro num texto | passou | U `PT.Online.Client`; U `PT.UI.Login.Rows` (15 erros com texto) |
| As linhas de cada tela de conta (jogar e apagar só com um personagem escolhido; "novo" só com vaga; apagar pede confirmação) | passou | U `PT.UI.Login.Rows` |
| O fluxo de verdade no projeto de desenvolvimento: entrar, mundo, criar, nome com número recusado, listar, "Jogar" sem servidor, senha errada, leitura anônima vazia | passou | conferido por HTTP em 12/10 com um usuário de teste (apagado depois); devlog |
| A chave no `DefaultGame.ini` nunca é a chave mestra | passou | U `PT.Online.Client` |
| L_Starter: os pontos de nascimento, a frente dos NPCs e as 4 zonas têm navegação; o lago não | passou | `Tools/unreal/m7_starter_map.py` (falha se não) |

## Acrescentado em 11/10
| O que | Resultado | Evidência |
|---|---|---|
| M5: conta criada com o usuário; criar e listar personagem | passou | SQL `m5_accounts_test.sql` 1 e 2 |
| M5: nome duplicado sem diferenciar maiúscula; regra do nome (7 nomes ruins, 1 com acento) | passou | SQL 3 e 4 |
| M5: limite de 3 personagens; apagar libera a vaga e reserva o nome por 30 dias (e libera depois) | passou | SQL 5 e 6 |
| M5: RLS isola as contas; sem escrita direta; funções internas e tabelas do servidor fechadas | passou | SQL 7; advisor de segurança sem aviso de RLS |
| M5: ticket (segredo errado, certo, duas vezes, vencido), uma sessão por conta, log só de inserção | passou | SQL 8 e 9 |
| Barra com 8 golpes: o oitavo espaço vale, o nono não; uma ficha de 6 golpes ganha 2 espaços vazios | passou | U `Move.UpgradeChecks`; U `Move.Definitions` (8 tags de cooldown) |
| Golpes 7 e 8 e a troca de bola nos três dispositivos | passou | U `UI.Input.DeviceCoverage` |
| Tipo de bola: a escolhida enquanto houver, senão a primeira; a troca dá a volta | passou | U `Capture.Record` (`PickBallKind`, `NextBallKind`); U `UI.Text.Answers` ("Ball: {Name} x{Count}") |
| Cursor certo para cada coisa (espada, bloqueado, falar, bola, mão) | passou | U `SpawnTable` (`PickCursor`, 7 casos) |
| Anel de foco só no controle e no toque, e só quando o alvo ainda não está selecionado | passou | U `SpawnTable` (`PickFocusRingTarget`) |
| O anel do alvo pulsa enquanto o parceiro ataca sozinho | passou | B 4.11; U `SpawnTable` (`PulseScale`) |
| Mini-chefe e Capitão usam um golpe a mais da espécie | passou | U `Items.LootRoll` (`GetBossMoves`) |
| O site sem os modelos não tem bloco de modelo nem textura embutida | passou | `Tools/site/strip_site_models.py` (falha se sobrar) |

## Linha por linha
| Seção | # | Teste | Classificação | Resultado | Evidência |
|---|---|---|---|---|---|
| Retestes de 08/10 | 1 | Criatura 006 com o treinador abaixo do nível: aviso; no nível 36 ele sai | BATERIA | passou | U `Partner.ReleaseCheck`; U `PT.UI.Text.Answers` |
| Retestes de 08/10 | 2 | barra da equipe: trocar duas vezes seguidas e clicar numa desmaiada dão aviso | BATERIA | passou | U `Partner.SwapRule`; B 2.7 "F3 at once is ignored"; U `PT.UI.Text.Answers` |
| Retestes de 08/10 | 3 | Corpo desmaiado sem nome e sem barra | MANUAL | é com você | por que é manual: ver o corpo no chão |
| Retestes de 08/10 | 4 | `PTSpawnCreature 4 1 1` duas vezes: lado a lado; sumiço por distância (~60 m) | BATERIA | passou | (10/10) U `SpawnTable`: `PTSpawn::FindFreeSpot` (a segunda nasce ao lado, nunca em cima) e `PTSpawn::UpdateSleep` (a zona dorme sem jogador perto e acorda quando ele volta) |
| Retestes de 08/10 | 5 | `PTListTeam` diz de quem é a equipe | BATERIA | passou | (10/10) U `SpawnTable` "PTListTeam says whose team it is" (`DescribeTeamHeader`) |
| Decisões de 09/10 | 1 | Vida ao trocar de criatura com o treinador no nível 50 | BATERIA | passou | U `Partner.SwapKeepsHealth` |
| Decisões de 09/10 | 2 | Ficar / Voltar (G, LT + RT, botão "Stay") | BATERIA | passou | B 4.11 (os três avisos, fica parada, volta); U `Partner.Stay`; U `UI.Input.DeviceCoverage`; U `PT.UI.Text.Answers` |
| O que testar primeiro (08/10) | 2 | Ataque básico automático | BATERIA | passou | B 4.11 (um comando, a vida do alvo 900 -> 835 -> 573 sozinha; sem seleção, para); U `Partner.AutoAttack` |
| O que testar primeiro (08/10) | 3 | Vida e dano x10; Poção 400; luta de ~12 s | PARCIAL | passou | U `Combat.BigNumbers` (900 / 1050 / 1350 / 1500, Poção 400, Super 1000); U `Combat.FightTime.References`. **Falta olhar:** dizer se quer números ainda maiores |
| O que testar primeiro (08/10) | 4 | Controle novo (X/Y/A/B, LT+X, RT, D-pad, RB, LB) | PARCIAL | passou | U `UI.Input.DeviceCoverage` (toda ação nos três dispositivos); B 4.10 (painéis pelo controle). **Falta olhar:** apertar os botões no controle de verdade |
| O que testar primeiro (08/10) | 5 | Captura com luz verde ou vermelha | PARCIAL | passou | B 4.4 (captura e falha). **Falta olhar:** ver a cor da luz na câmera do jogo |
| O que testar primeiro (08/10) | 6 | Clima por bioma no L_Dev | PARCIAL | passou | U `World.Mood` (mistura e qual clima vale em cada lugar). **Falta olhar:** olhar cada faixa e dizer o que mudar |
| O que testar primeiro (08/10) | 7 | HUD menor e cursores | MANUAL | é com você | por que é manual: olhar |
| O que testar primeiro (08/10) | 8 | Mini-chefe (3 abates) e Capitão Shadow (6 abates) | PARCIAL | passou | U `SpawnTable` "Six in the zone: the Shadow captain, before the mini-boss"; U `World.Capabilities` "Not capturable: never". **Falta olhar:** ver nascer na zona de teste, o tamanho e o nome |
| O que testar primeiro (08/10) | 9 | Marca do golpe no chão (círculo, cone, linha) | PARCIAL | passou | U `Move.Shapes`; B 4.5 (a marca do círculo). **Falta olhar:** ver o cone e a linha |
| O que testar primeiro (08/10) | 12 | Decisões provisórias e dúvidas do README | MANUAL | é com você | por que é manual: decisão sua |
| Captura de desempenho | 1 | Captura do M4 de 06/10 (pendente) | BATERIA | passou | captura `20261006-071327`, com o trecho em combate: tudo dentro do orçamento (`docs/budgets.md`, devlog) |
| Noite 02→03/10 · bloco 10: o plano do mundo (só leitura) | 1 | Leia `docs/gdd/mundo.md` (o resumo do §0 e as decisões do §13). | MANUAL | é com você | por que é manual: leitura e decisão |
| Noite 02→03/10 · bloco 10: o plano do mundo (só leitura) | 2 | Veja a lista do §14 (o que modelar, em ordem). | MANUAL | é com você | por que é manual: leitura e decisão |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 1 | Com parceiro, selecione uma selvagem e ataque (1/2). Ande em volta durante a luta. | PARCIAL | passou | B 2.5 e 2.6: quem bate está de frente para o alvo na hora do golpe. **Falta olhar:** olhar a luta inteira, andando em volta |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 2 | Derrote a selvagem (ou tire a seleção). | PARCIAL | passou | B 2.4 (segue dentro da distância); U `Partner.FollowDecide`. **Falta olhar:** ver a parceira voltar a girar pelo movimento |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 3 | Deixe uma selvagem te perseguir e fuja até ela desistir. | PARCIAL | passou | B 2.6 (persegue, desiste no leash, volta e cura). **Falta olhar:** ver para onde a selvagem olha na ida e na volta |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 4 | Tome dano (`PTDamageSelf 30 Normal`) e use o `Npc_TestHealer`. | BATERIA | passou | U `Creature.HealTrainer`; B 2.4 "PTHealTeam heals the trainer too" |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 5 | Morra e, depois de renascer ferido ou não, confira. | BATERIA | passou | U `Creature.HealTrainer` "A dead trainer is not healed"; U `Interaction.ServerChecks` "A dead trainer is an honest drop" |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 6 | Selecione uma criatura, fuja até ela sair da tela (uns 17 m). | BATERIA | passou | U `Targeting.KeepSelection`; B 2.3 "the selection left the fainted body" |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 7 | Provoque uma selvagem e fuja até ela desistir (leash). | BATERIA | passou | B 2.6 "when it gives up and goes home, bot 1's selection is dropped" |
| 05/10 · três correções (virar para o alvo, cura do treinado… | 8 | Repita 1, 6 e 7 no controle. | MANUAL | é com você | por que é manual: controle de verdade na mão |
| 05/10 · M4: efeitos de status e tipos | 1 | Selecione uma selvagem e digite `PTStatusTarget Poison`. | PARCIAL | passou | B 4.3 (a tag chega ao cliente; a vida cai sem ataque); U `Combat.StatusEffects`. **Falta olhar:** ver o "[PSN]" no nome e os números flutuando |
| 05/10 · M4: efeitos de status e tipos | 2 | `PTStatusTarget Paralysis`. | PARCIAL | passou | B 4.3 (MoveSpeed menor); U `Combat.StatusEffects` "A paralyzed move fails under the chance". **Falta olhar:** ver o "[PAR]" no nome |
| 05/10 · M4: efeitos de status e tipos | 3 | `PTStatusTarget Burn` (as criaturas atuais são de fogo). | BATERIA | passou | B 4.3 "a Fire creature is immune to Burn"; U `Combat.StatusEffects` |
| 05/10 · M4: efeitos de status e tipos | 4 | Sem alvo selecionado e com o parceiro fora: `PTStatusTarget Poison`. | BATERIA | passou | B 4.3 (novo em 09/10): sem alvo, o comando cai no parceiro; a cura completa tira o status |
| 05/10 · M4: efeitos de status e tipos | 5 | Sem parceiro, deixe um Criatura 005 Líder (`PTSpawnCreature 5 1 1`) te atacar com golpes de fogo. | PARCIAL | passou | U `Combat.StatusEffects` "Burn applies on a body that is not Fire" (a chance é dado do golpe). **Falta olhar:** ver acontecer com o Líder (é sorteio) |
| 05/10 · M4: efeitos de status e tipos | 6 | Envenene uma selvagem com `PTStatusTarget Poison` e deixe ela morrer só disso. | BATERIA | passou | U `Combat.KillCredit` "World damage and zero damage claim nothing" |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 1 | Derrote uma selvagem com o parceiro e interaja com o corpo (E / D-pad baixo / toque no aviso). | BATERIA | passou | B 4.1 "the loot window listed the drops and gave nothing until asked" |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 2 | Clique ou toque numa linha; no controle, analógico direito para cima/baixo e depois para o lado. | PARCIAL | passou | U `UI.LootWindow.Lines`; B 4.12 (linha marcada). **Falta olhar:** ver o "[x]" e a linha mais clara no controle |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 3 | Com uma linha marcada, interaja de novo (ou o botão "Take the marked ones"). | BATERIA | passou | B 4.12 "the loot window's marked line came alone; the rest stayed listed"; U `Items.LootRoll` |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 4 | Sem nada marcado, interaja de novo (ou "Take all"). | BATERIA | passou | B 4.1 (pega tudo, a janela fecha) |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 5 | Abra a janela e ande para longe; abra de novo e espere o corpo sumir. | PARCIAL | passou | B 4.12 "the loot nobody took from the second body expired with it". **Falta olhar:** ver a janela fechar ao se afastar |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 6 | Mouse: com a janela aberta, botão direito num inimigo vivo. | MANUAL | é com você | por que é manual: mouse: botão direito num inimigo com a janela aberta |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 7 | Com 2 jogadores: A derrota; depois de ~25 s B abre a janela ao mesmo tempo que A e os dois pegam. | BATERIA | passou | B 4.12, com 2 robôs: "each unit to one of them (nothing twice, nothing lost)" |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 8 | `PTSetMove 1 1 2`, depois `PTSetMove 1 1 0`, depois `PTSetMove 1 3 1`. | BATERIA | passou | U `Move.UpgradeChecks` (o espaço 1 não troca nem esvazia); B 4.7; U `PT.UI.Text.Answers` |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 9 | `PTSetMove 1 3 2` e `PTSetMove 1 3 0`. | PARCIAL | passou | B 4.7 (o golpe vai para o espaço 3); U `Move.UpgradeChecks` "emptying a slot is always allowed". **Falta olhar:** ver o espaço 1 dourado e afastado |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 12 | Abra e feche o painel de golpes: **K**, **L3**, botão "Moves". | BATERIA | passou | B 4.7 e 4.10 (a ação abre e fecha o painel); U `UI.Moves.Rows` |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 13 | Use a linha de um golpe; depois "put in slot 4"; depois "take off the bar". | PARCIAL | passou | B 4.10 "put in slot"; U `UI.Moves.Rows`. **Falta olhar:** ver a criatura solta ser recolhida e sair com a barra nova |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 14 | No golpe do espaço 1 e num golpe com cadeado. | BATERIA | passou | U `UI.Moves.Rows` "Slot 1 is never offered", "A locked move is offered no slot" |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 15 | "upgrade" até o terceiro nível; escolha um caminho; "undo its upgrades" com dinheiro. | BATERIA | passou | B 4.7 (três níveis, caminho A, desfazer e o custo); U `Move.Upgrades` |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 16 | Com 2+ criaturas: "next creature >" (controle: analógico direito para os lados). | PARCIAL | passou | U `UI.Moves.Rows`. **Falta olhar:** trocar de criatura no painel (analógico para os lados) |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 17 | **Controle:** bag aberta (Menu); analógico direito cima/baixo; D-pad baixo numa poção, numa linha de correio… | PARCIAL | passou | B 4.10 (a poção pela lista, no controle); U `UI.Bag.CreatureDepotRows`. **Falta olhar:** linha de correio e de depósito pelo controle |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 18 | **Mouse e toque** com a bag ou o painel abertos: E / botão direito num inimigo, toque no aviso de um baú. | MANUAL | é com você | por que é manual: mouse e toque com o painel aberto |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 10 | Lute com o parceiro contra uma selvagem selecionada, olhando a câmera. | PARCIAL | passou | U `Camera.HitShake`. **Falta olhar:** sentir o tremor da câmera |
| 07/10 · M4: janela de saquear, espaço 1 da barra, painel de… | 11 | Com um Criatura 006 em primeiro na equipe: `PTEquipMove 6 3` (Flamethrower, cone) e `PTEquipMove 8 4` (DragonBre… | PARCIAL | passou | U `Move.Shapes` (cone, linha, tamanho da marca, quem está fora). **Falta olhar:** ver a marca do cone e da linha |
| 06/10 · M4: corpo desmaiado, saque e captura | 1 | Derrote uma selvagem com o parceiro. | BATERIA | passou | B 4.1 "the drops waited on the fainted body"; B 2.3 (o corpo é removido no prazo) |
| 06/10 · M4: corpo desmaiado, saque e captura | 2 | Chegue perto do corpo. | BATERIA | passou | B 4.1 (aviso, janela, saque, aviso some) |
| 06/10 · M4: corpo desmaiado, saque e captura | 3 | Com bolas na bag, perto de um corpo: **Q** (controle: LT; toque: "Ball"). | PARCIAL | passou | B 4.4 (captura, falha, uma bola a menos nos dois casos). **Falta olhar:** ver o arco, o corpo entrar na bola e o balanço |
| 06/10 · M4: corpo desmaiado, saque e captura | 4 | `PTForceCapture 2` e lance. Depois `PTForceCapture 1` e lance de novo no mesmo corpo. | BATERIA | passou | B 4.4 (forçada a falhar, depois a capturar); U `Capture.ForceResult` |
| 06/10 · M4: corpo desmaiado, saque e captura | 5 | Aperte Q sem bola na bag (`PTClearItems`), perto de um corpo. | BATERIA | passou | B 4.4 "no ball: nothing is thrown and the player is told"; U `PT.UI.Text.Answers` |
| 06/10 · M4: corpo desmaiado, saque e captura | 6 | Aperte Q longe de qualquer corpo, ou só com criaturas vivas por perto. | BATERIA | passou | U `Capture.Check` "The body is gone", "A standing creature or a partner"; U `PT.UI.Text.Answers` |
| 06/10 · M4: corpo desmaiado, saque e captura | 7 | Com 6 criaturas na equipe (`PTGiveCreature 4` até encher), capture mais uma. | BATERIA | passou | U `Capture.Record` "The team is full for the seventh ...the depot takes it"; U `PT.UI.Text.Answers` |
| 06/10 · M4: corpo desmaiado, saque e captura | 8 | Com 2 jogadores: o jogador A derrota uma selvagem; o jogador B tenta saquear e capturar logo em seguida, e de… | BATERIA | passou | B 4.12, com 2 robôs: sem aviso de Loot, a bola responde NotYours e não é gasta; depois do tempo do dono a lista abre |
| 06/10 · M4: corpo desmaiado, saque e captura | 9 | Com 2 jogadores e o corpo liberado: os dois lançam ao mesmo tempo. | BATERIA | passou | B 4.12, com 2 robôs: duas bolas no mesmo instante, uma captura, a outra é recusada (Busy) e guardada; U `Capture.Check` |
| 06/10 · M4: corpo desmaiado, saque e captura | 10 | Derrote um Criatura 006 e tente com Capture Orb várias vezes; depois com Ultra Orb. | BATERIA | passou | U `Capture.Chance`; U `Capture.Data` (multiplicadores das bolas); B 4.4 (o sorteio está no log) |
| 06/10 · M4: corpo desmaiado, saque e captura | 11 | Mate uma selvagem só com `PTDamageTarget` (sem parceiro). | BATERIA | passou | U `Combat.KillCredit`; U `Capture.Check` "A body nobody owns is open to all" |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 1 | `PTSpawnCreature 4 2`, selecione uma e use o golpe 3 (Fire Spin). | PARCIAL | passou | B 4.5 (a marca aparece antes; as duas tomam dano). **Falta olhar:** ver o círculo vermelho encher |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 2 | Fique com o treinador dentro do círculo. | BATERIA | passou | B 4.5 "the trainer took no damage from its partner's area" |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 3 | Com um Criatura 006: selecione um alvo e use o Flamethrower (slot 1 dele). | PARCIAL | passou | U `Move.Shapes` (cone: dentro, fora, alcance). **Falta olhar:** ver o triângulo |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 4 | Use o Dragon Breath (slot 4). | PARCIAL | passou | U `Move.Shapes` (linha: dentro, fora, fim). **Falta olhar:** ver a faixa |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 5 | Deixe um Criatura 006 Líder selvagem (`PTSpawnCreature 6 1 1`) usar o Flamethrower no seu parceiro e ande com o… | BATERIA | passou | U `Move.Shapes` (a área fica congelada no lançamento; quem está fora não é vítima) |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 6 | Com o parceiro ferido, sem nada selecionado, use o Rest (slot 5). | BATERIA | passou | B 4.5 "the move on itself healed the partner"; U `Move.ShapeData` |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 7 | Use um golpe várias vezes até aparecer "Miss". | BATERIA | passou | U `Move.Shapes` "Half of a 6 s cooldown"; U `Move.ShapeData` "the miss refund is a fraction" |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 8 | Bata numa criatura (qualquer golpe). | MANUAL | é com você | por que é manual: ver o piscar branco |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 9 | Capture um corpo desmaiado (Q). | MANUAL | é com você | por que é manual: ver o corpo se desfazer para dentro da bola |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 10 | Deixe um corpo desmaiado ficar os 60 s. | MANUAL | é com você | por que é manual: ver o corpo se desfazer no fim |
| 06/10 · M4: moldes de golpe, marcação no chão, piscar e sum… | 11 | Olhe as criaturas paradas, de perto e de longe, nos dois presets (Low e Epic). | MANUAL | é com você | por que é manual: ver que as criaturas paradas estão sólidas |
| 06/10 · M4: evolução por pedra | 1 | Com um Criatura 004 e treinador abaixo do nível 16 (`PTSetTrainerLevel 10`), clique em "> evolve your creature"… | BATERIA | passou | B 4.6 "one trainer level short: an honest no, the stone is kept"; U `PT.UI.Text.Answers` |
| 06/10 · M4: evolução por pedra | 2 | `PTSetTrainerLevel 16` e clique de novo, com o Criatura 004 **recolhido**. | BATERIA | passou | B 4.6 (a mesma ficha vira a espécie nova; uma pedra gasta); U `PT.UI.Text.Answers` |
| 06/10 · M4: evolução por pedra | 3 | Solte o Criatura 005 e olhe a barra de golpes. | BATERIA | passou | B 4.6 "it kept its moves in their slots and gained moves"; U `Evolution.SameInstance` |
| 06/10 · M4: evolução por pedra | 4 | Com o Criatura 005 **fora** e `PTSetTrainerLevel 30`, use outra pedra. | PARCIAL | passou | U `Evolution.SameInstance`. **Falta olhar:** ver o clarão e a criatura sair de novo evoluída |
| 06/10 · M4: evolução por pedra | 5 | Use a terceira pedra com só o Criatura 006 na equipe. | BATERIA | passou | U `Evolution.Rules` "A species with no evolution"; U `PT.UI.Text.Answers` |
| 06/10 · M4: evolução por pedra | 6 | No meio de uma luta, tente evoluir. | BATERIA | passou | U `Evolution.Rules` "Not during a fight"; U `PT.UI.Text.Answers` |
| 06/10 · M4: evolução por pedra | 7 | Capture uma criatura (potencial sorteado) e evolua. Compare antes e depois (por enquanto, pelo log do servido… | BATERIA | passou | B 4.6 "its potential, origin, ball, shiny and binding are untouched"; U `Evolution.SameInstance` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 1 | `PTUpgradeMove 1 1` duas vezes. | BATERIA | passou | B 4.7; U `Move.UpgradeChecks`; U `PT.UI.Text.Answers` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 2 | `PTUpgradeMove 1 1` (sem caminho, no 3º nível). | BATERIA | passou | U `Move.UpgradeChecks` "a level with a choice needs a path"; B 4.7 (terceiro nível no caminho A) |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 3 | `PTUpgradeMove 1 1`, depois `PTUpgradeMove 1 1 B`. | BATERIA | passou | U `Move.UpgradeChecks` "the move has every upgrade"; U `PT.UI.Text.Answers` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 4 | Lute usando o Scratch antes e depois de aprimorar (anote o dano). | BATERIA | passou | U `Move.Upgrades` (força 1,1 x 1,1 x caminho A; caminho B: cooldown e MP) |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 5 | Sem pontos: `PTUpgradeMove 1 2`. | BATERIA | passou | B 4.7 "a fourth upgrade with no point left is an honest no"; U `PT.UI.Text.Answers` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 6 | `PTGiveMovePoints 1 2` e `PTUpgradeMove 1 2`. | BATERIA | passou | B 4.7 (PTGiveMovePoints); U `Move.Upgrades` (pontos de bônus) |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 7 | `PTGiveMoney 2000`, `PTRefundMove 1 1`. | BATERIA | passou | B 4.7 "the refund undid the three levels, cost the money in the table and gave the points back" |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 8 | Sem dinheiro (`PTClearItems` não zera a carteira; gaste antes): `PTRefundMove 1 2`. | BATERIA | passou | U `Move.UpgradeChecks` "Refund: not enough money"; U `PT.UI.Text.Answers` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 9 | `PTSetMove 1 1 2` (Ember no slot 1). | BATERIA | desatualizada | **linha desatualizada:** desde 07/10 o espaço 1 é fixo e `PTSetMove 1 1 2` é recusado. Vale a linha 8 e 9 de 07/10 (cobertas) |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 10 | No meio de uma luta: `PTSetMove 1 1 1`, `PTUpgradeMove 1 2`, `PTRefundMove 1 2`. | BATERIA | passou | U `Move.UpgradeChecks` (os três "not in combat"); U `PT.UI.Text.Answers` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 11 | Com um Criatura 005 e treinador nível 16: `PTSetMove 1 5 4` (Dragon Rage pede nível 25). | BATERIA | passou | U `Move.UpgradeChecks` "a move above the trainer's level is locked"; U `PT.UI.Text.Answers` |
| 06/10 · M4: aprimorar golpes e escolher os 6 da barra (por… | 12 | Aprimore um golpe e evolua a criatura (Fire Stone). | BATERIA | passou | U `Evolution.SameInstance` "Move upgrades stay" |
| 06/10 · M4: shiny e Bestiário | 1 | Aperte **P** (controle: View/Select; toque: "Dex"). | BATERIA | passou | B 4.8 (IA_Dex abre e fecha); U `UI.Dex.Lines`; U `PT.UI.Text.Answers` |
| 06/10 · M4: shiny e Bestiário | 2 | Lute com uma espécie que você nunca enfrentou (ex.: `PTSpawnCreature 6`, bata nela com o parceiro). | BATERIA | passou | U `Dex.Index` "The first fight with a species: seen" |
| 06/10 · M4: shiny e Bestiário | 3 | Capture essa criatura. | BATERIA | passou | U `Dex.Index` "Owning one: caught"; B 4.8 |
| 06/10 · M4: shiny e Bestiário | 4 | Evolua um Criatura 004. | BATERIA | passou | B 4.8 (a espécie evoluída aparece como capturada) |
| 06/10 · M4: shiny e Bestiário | 5 | `PTForceShiny 1`, `PTSpawnCreature 4`, `PTForceShiny 0`. | PARCIAL | passou | B 4.8 (a criatura é shiny em todos os clientes). **Falta olhar:** ver o dourado e o "(Shiny)" no nome |
| 06/10 · M4: shiny e Bestiário | 6 | Derrote e capture a shiny com Capture Orb, sem forçar. | BATERIA | passou | U `Creature.Shiny` "A shiny is harder to catch"; U `Capture.Chance` |
| 06/10 · M4: shiny e Bestiário | 7 | `PTForceCapture 1` e capture a shiny; solte-a. | PARCIAL | passou | B 4.8 (a ficha capturada é shiny; o Bestiário registra). **Falta olhar:** ver que ela continua dourada ao soltar |
| 06/10 · M4: shiny e Bestiário | 8 | Com 2 jogadores: abra o Bestiário nos dois. | BATERIA | passou | B 4.8 (os robôs 2 e 3 não recebem nada do Bestiário do robô 1) |
| 06/10 · M4: shiny e Bestiário | 9 | Fique um tempo na zona de teste matando e deixando renascer. | BATERIA | passou | B 4.8 (os sorteios "Spawn.Shiny" estão no log do servidor); U `Creature.Shiny` |
| 06/10 · M4: shiny e Bestiário | 10 | Olhe as criaturas normais. | MANUAL | é com você | por que é manual: ver que as criaturas normais estão iguais |
| 06/10 · M4: depósito de criaturas | 1 | Longe do NPC: `PTStoreCreature 2`. | BATERIA | passou | B 4.9 "away from a depot point a store request is an honest no"; U `PT.UI.Text.Answers` |
| 06/10 · M4: depósito de criaturas | 2 | Use o `Npc_TestDepot` (E / D-pad baixo / toque). | BATERIA | passou | B 3.2 (o ponto abre o depósito); U `UI.Bag.CreatureDepotRows`; U `PT.UI.Text.Answers` |
| 06/10 · M4: depósito de criaturas | 3 | Clique em "> store ..." de uma criatura. | BATERIA | passou | B 4.9 (a mesma ficha vai inteira; a equipe fica um menor) |
| 06/10 · M4: depósito de criaturas | 4 | Guarde até sobrar uma. | BATERIA | passou | B 4.9 "the last creature of the team can't be stored"; U `PT.UI.Text.Answers` |
| 06/10 · M4: depósito de criaturas | 5 | Clique em "> withdraw ..." | BATERIA | passou | B 4.9 (tudo retirado, a equipe como antes); U `Creature.Depot` "...whole again" |
| 06/10 · M4: depósito de criaturas | 6 | Com 6 na equipe e uma guardada: `PTWithdrawCreature 1`. | BATERIA | passou | U `Creature.Depot` "Withdraw: the team already has six"; U `PT.UI.Text.Answers` |
| 06/10 · M4: depósito de criaturas | 7 | Com a criatura fora, guarde-a (com pelo menos 2 na equipe). | PARCIAL | passou | U `Creature.Depot` (a regra de guardar). **Falta olhar:** ver a criatura que está fora voltar para a bola antes de ir |
| 06/10 · M4: depósito de criaturas | 8 | Afaste-se do NPC e tente `PTWithdrawCreature 1`. | BATERIA | passou | U `Creature.Depot` "Withdraw: only at a depot point"; U `PT.UI.Text.Answers` |
| 06/10 · M4: depósito de criaturas | 9 | Com a equipe cheia, capture uma criatura em qualquer lugar; volte ao depósito. | BATERIA | passou | U `Capture.Record` (a sétima vai para o depósito) |
| 06/10 · F12: capacidades de espécie e de zona (só conferênc… | 1 | Com um Criatura 004 na equipe: `PTCheckCapability Cut`. | BATERIA | passou | U `World.Capabilities` (a espécie tem; as palavras da resposta) |
| 06/10 · F12: capacidades de espécie e de zona (só conferênc… | 2 | `PTCheckCapability Fly` só com Criatura 004. | BATERIA | passou | U `World.Capabilities` "Nobody in the team has it" |
| 06/10 · F12: capacidades de espécie e de zona (só conferênc… | 3 | `PTSetTrainerLevel 30`, `PTGiveCreature 6`, `PTCheckCapability Fly`. | BATERIA | passou | U `World.Capabilities` "A creature the trainer's level can't use lends nothing" |
| 06/10 · F12: capacidades de espécie e de zona (só conferênc… | 4 | `PTCheckCapability Voar`. | BATERIA | passou | U `World.Capabilities` "Not a capability" |
| 06/10 · F12: capacidades de espécie e de zona (só conferênc… | 5 | (Opcional, no editor) Arraste um `PTZoneRulesVolume` para o L_Dev, marque `Forbidden = Capability.Fly`, entre… | BATERIA | passou | U `World.ZoneRules` (zona que proíbe voar) |

