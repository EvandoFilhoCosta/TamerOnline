# TamerOnline — resultado dos testes de Evando e próxima rodada

Relato recebido em 18/10/2026. Fontes: relato de Evando, `testes-pendentes(3).md` e `testes-pendentes-arquivo.md`.

## Como interpretar

- **OK no cenário relatado:** Evando observou esse comportamento funcionando. Não aprova automaticamente os outros passos da mesma linha.
- **PARCIAL:** parte funcionou; faltam verificações específicas.
- **FALHA:** comportamento incorreto observado. A causa técnica não foi diagnosticada.
- **PENDENTE:** não há confirmação no relato.
- **BLOQUEADO:** não foi possível terminar a verificação.
- **MUDANÇA SOLICITADA:** comportamento desejado por Evando; não significa que já estava implementado.

Tudo foi testado com teclado e mouse. Houve duas contas e dois executáveis para os testes entre jogadores. Controle e toque não foram testados. O personagem principal chegou ao nível 10. Versão exata do executável e tempo de sessão não foram informados.

Os documentos originais não foram alterados nem tiveram caixas marcadas. Este relatório registra a avaliação do próprio Evando. O arquivo histórico contém regras substituídas e rótulos de datas diferentes; não deve ser interpretado como a versão atual do jogo nem somado integralmente à fila atual.

## 1. Respostas dos testes: o que funcionou

| Teste | Resposta e limite da confirmação |
|---|---|
| Criar conta, entrar e jogar | OK no fluxo básico. A criação de personagem tem falhas em outro cenário, descritas abaixo. |
| Personagem existente | OK para continuar jogando com o personagem que já estava aproximadamente no nível 3. |
| Inicial e missão inicial | OK conforme relato: escolha do Criatura 004 e progressão inicial funcionaram. A missão foi descrita como a dos três criaturas iniciais; isso não comprova que os três foram recebidos nem que todas as opções foram testadas. |
| Missão da mãe envolvendo poção | OK conforme relato de conclusão anterior. Não comprova recompensas exatas, todas as respostas ou uma execução completa nesta sessão. |
| Enfermeira Clara | OK: curou a vida do criaturas e do treinador em várias interações. Não comprova retorno ao ponto de cura após desmaio. |
| Progressão | OK: combate e progressão permitiram chegar ao nível 10. O nível do criaturas não foi validado separadamente do nível do treinador. |
| Terceira habilidade do Criatura 004 | OK para desbloquear, equipar e usar antes de fechar o jogo. Há falha após reabrir. |
| Recompensa dos três baús | OK: recebeu a escolha e não conseguiu obter outra recompensa ao voltar. Há falha visual. |
| Captura até completar seis | OK no cenário relatado. A sétima captura não foi localizada; destino não confirmado. |
| Loja | OK para vender, comprar e usar os itens comprados. Preços exatos, falta de dinheiro e limite de distância não foram conferidos. |
| Depósito de itens | OK para guardar um item, abrir novamente e retirar. Persistência após reiniciar e todos os métodos de transferência não foram comprovados. |
| Troca entre jogadores | OK para troca básica e bloqueio de movimento/cliques no mundo enquanto a janela está aberta. Moedas, cancelamento e alteração de oferta ainda não detalhados. Chat acessível, mas escurecido atrás da janela. |
| Grupo | OK para convite/formação e ganho de XP compartilhado ao derrotar criaturas. Não comprova percentual exato, distância máxima ou todas as ações sociais. “Convidar amigo” neste relato não basta para aprovar a lista persistente de amigos. |
| Chat | OK: mensagem enviada apareceu no outro cliente. Separação entre canais falhou. |
| Dungeon: entrada individual e etapas iniciais | OK: personagem que interagiu foi transportado, conseguiu jogar como criaturas e concluir etapas 1 e 2. Não houve conclusão completa. |
| Dungeon: jogador de fora | OK: segundo personagem, mesmo indo fisicamente até a área, não conseguiu atacar as criaturas e não foi alvo delas. Não comprova todos os outros casos de isolamento. |
| Nome duplicado | OK: não criou dois personagens com o mesmo nome, inclusive tentando em contas distintas. A recuperação da tela após erro tem falha. |
| Aparência na criação | PARCIAL: foi possível mudar corpo, cores e roupa e criar personagem em cenário funcional. Há travamento em outro cenário; persistência completa da aparência não foi confirmada. |
| Missões e conquistas | PARCIAL: várias avançaram/concluíram durante o jogo. Objetivos longos, como derrotar 200 criaturas, ficaram sem conclusão. |

## 2. Falhas observadas para correção

| ID | Resposta do teste | Reprodução e observação |
|---|---|---|
| F01 | FALHA — baús reaparecem fechados | Escolher um dos três baús, obter o item e voltar depois. Os três reaparecem; interagir mostra o escolhido e afastar faz os três voltarem. Não houve nova recompensa. Falha visual, sem duplicação observada. |
| F02 | FALHA — terceira habilidade se desequipa após reabrir | Criatura 004 com três habilidades; fechar e reabrir. A terceira aparece na barra, mas ao tentar usá-la ela se desequipa. O relato não identifica se a causa é salvamento, carregamento, validação ou entrada do botão. |
| F03 | FALHA — rival recupera toda a vida durante troca | Reduzir aproximadamente metade da vida inimiga, deixar o parceiro desmaiar e soltar o próximo. A vida do criaturas do rival volta ao máximo. Aconteceu repetidamente com o rival. Houve um episódio semelhante com treinador comum; a hipótese de demora para soltar o próximo ainda precisa de teste. |
| F04 | FALHA em relação à regra desejada — recolher remove estados | Queimadura/veneno deixam de afetar o criaturas ao recolher e soltar novamente. O histórico já documentava essa limitação; agora Evando solicita persistência e pausa do tempo dentro da bola. |
| F05 | FALHA — primeira abertura da mochila pequena | Em mais de um personagem, só aparece um item gigante. Mudar para a categoria de todos os itens faz a grade aparecer com ícones menores. |
| F06 | FALHA — Great Orb não entra no atalho por arraste | Tentou arrastar a Great Orb da missão para a barra rápida, sem sucesso. Não comprova que todos os tipos de item falham. |
| F07 | FALHA/ação ausente — usar Great Orb pela mochila | Botão direito mostra descartar/jogar fora, sem opção de usar. A intenção era ativar a bola e escolher a criatura para captura. |
| F08 | FALHA — poções sem intervalo perceptível | Vários cliques rápidos consumiram/usaram poções em sequência, permitindo sustentar combate contra inimigos mais fortes. O histórico menciona `ItemUseCooldown` de 1 s; é necessário verificar se a regra continua válida e se todos os caminhos de uso a respeitam. |
| F09 | FALHA — filtros do chat | Mensagem do chat geral continuou aparecendo ao mudar para Mundo e Grupo. Isso demonstra problema de exibição/filtragem; não comprova, sozinho, entrega indevida de mensagens privadas a terceiros. |
| F10 | FALHA — chefe da dungeon foge | Em duas dungeons, após as etapas iniciais, o chefe correu para muito longe e não foi encontrado. A dungeon terminou sem conclusão. Não há diagnóstico confirmado da causa. |
| F11 | FALHA visual — atacar em movimento | criaturas fica rígido/sem animação das pernas ao atacar andando. Evando aceita avaliar mistura de animações ou travar movimento durante a animação do ataque; alternativa final ainda não escolhida. |
| F12 | FALHA — editar golpes de criaturas recolhido | Com Criatura 016 fora, tentativa de trocar golpe do Criatura 004 não funciona corretamente. A tela parece trabalhar apenas com o criaturas em campo. |
| F13 | FALHA de UI — criação de personagem fica sem resposta | Em conta que tinha três personagens, após apagar personagens, houve travamento ao digitar nome e tentar mudar aparência: botões, cores e texto não respondiam. Nova conta conseguiu criar normalmente. O vínculo causal com exclusão é suspeita, não diagnóstico. |
| F14 | FALHA de UI — nome duplicado/Voltar deixam tela inconsistente | Num caso, após tentar criar com nome existente, não conseguiu corrigir o texto. Ao voltar, apareceu o cenário do jogo com personagem padrão e seleção Masculino/Feminino sem interação. Não está confirmado se é a mesma causa de F13. |
| F15 | FALHA em relação ao fluxo de grupo desejado — dungeon leva só um membro | Com grupo formado, apenas quem interagiu com o NPC foi transportado. Não houve convite/entrada conjunta do outro membro. Evando solicita dungeon cooperativa com aviso e confirmação. |
| F16 | BLOQUEADO — sétimo criaturas sem destino visível | Depois dos seis primeiros, o sétimo não apareceu na equipe. Isso pode corresponder ao envio previsto ao depósito, mas não foi comprovado porque Evando não encontrou a interface de depósito de criaturas. Não registrar como perda confirmada. |

## 3. Mudanças solicitadas por Evando

Estas são orientações de produto, não novos testes aprovados:

1. **Estados dentro da Esfera de Captura:** preservar queimadura, veneno e demais estados ao recolher/soltar. A proposta inicial foi pausar o tempo recolhido; no complemento Evando também considera duração longa ou persistência até cura na Clara. A duração e a regra final de expiração ficam em aberto. Os 20 s foram exemplo, não duração aprovada. Não confundir duração do estado com recarga de poções.
2. **Mochila com capacidade visível:** mostrar posições ocupadas, vazias e bloqueadas; bloqueadas com X/cadeado para futura expansão por item. Quantidades citadas foram exemplos, não definição final de capacidade.
3. **Mochila pequena redimensionável:** arrastar bordas para mudar largura/altura, reorganizando colunas e mantendo as células legíveis, com tamanho consistente. Voltada ao uso no PC.
4. **Atalhos escolhidos pelo jogador:** permitir arrastar o consumível desejado para a barra, incluindo diferentes bolas, e preservar a seleção. Evitar equipar automaticamente poção e bola no lugar da escolha do jogador.
5. **Ação Usar na mochila:** itens utilizáveis devem oferecer essa ação; bolas devem permitir selecionar o alvo de captura.
6. **Recarga das poções:** impor intervalo real entre usos. Conferir a regra em todas as interfaces e entre poções diferentes para evitar alternância como forma de contornar o intervalo. Duração final ainda não definida neste relato.
7. **Depósito:** duas janelas claras, depósito e mochila, cada uma mostrando sua capacidade. Transferir por arraste e por clique. A função básica de guardar/retirar já funcionou.
8. **Troca:** melhorar identificação visual com ícones, selecionar itens pela mochila ao abrir a negociação e incluir seleção/oferta de criaturas. A troca testada de itens foi considerada funcional.
9. **Chat:** separar canais; mostrar balões com o texto sobre o personagem. Mensagens de Grupo e respectivos balões só para integrantes autorizados. Permitir adicionar/remover canais, incluindo vendas e ajuda. Receber/manter mensagens a partir da adesão ao canal, com leitura do que foi recebido enquanto a aba está adicionada; sem recuperar histórico anterior à adesão. Persistência entre sessões e regra ao remover/reabrir não foram definidas.
10. **Dungeon cooperativa:** avisar o grupo que alguém está iniciando a dungeon e permitir entrada conjunta. Regras de distância, energia, aceitação e membro indisponível ainda não foram definidas. Preservar o isolamento que impediu interferência do jogador externo.
11. **Dungeon definitiva:** futuramente, área própria com caminho e três etapas. O formato atual foi avaliado como teste; isso não aprova o chefe fugindo.
12. **Edição de golpes:** permitir editar o criaturas escolhido na equipe mesmo recolhido. Evitar recolher/soltar automaticamente o criaturas em campo apenas para atualizar os golpes. O histórico descrevia esse recolhimento como comportamento implementado; a solicitação agora é melhorá-lo.
13. **Ataque em movimento:** avaliar animação simultânea das pernas ou interrupção temporária do movimento. Sem decisão definitiva entre as duas soluções.

## 4. Próxima rodada — só o que falta comprovar

Não precisa repetir agora a cura básica, compra/venda básica, captura até seis, troca simples e XP compartilhado básico. Retestes das falhas vêm depois das correções. O roteiro abaixo agrupa as partes ainda abertas.

### A. Primeiro: salvamento e depósito de criaturas

- **BLOQUEADO no fluxo normal da build:** Evando confirmou que o guarda só oferece abrir depósito de itens e despedir-se. A orientação anterior de procurar criaturas nesse guarda está substituída: o depósito de criaturas deve ser um computador no Centro de Criaturas, separado do depósito de itens. Acessibilidade/implementação desse computador não foi confirmada. Não insistir no guarda para este teste.
- Localizar o sétimo capturado. Anotar espécie antes de capturar e comparar o depósito; não concluir que se perdeu apenas porque não entrou na equipe cheia.
- Guardar um dos seis, retirar outro e guardar o que estiver em campo; conferir vida e equipe antes/depois. Reabrir o jogo e conferir novamente.
- Salvamento de itens, dinheiro e aparência: OK após fechar e voltar em outro dia. O terceiro golpe tem falha específica registrada; não precisa repetir o salvamento básico já confirmado. Persistência exata de posição/Bestiário e queda do servidor não foram detalhadas, sem transformar isso em reprovação do que funcionou.
- O teste histórico de queda/reinício do servidor continua pendente. Fazer somente no ambiente de desenvolvimento.

### B. Combate, crescimento e evolução

- **BLOQUEADO pelo acesso normal a cubos/recompensas:** crescimento e evolução não foram testados porque o chefe foge e impede concluir a dungeon. Depois da correção, conferir custos, consumo, vida e bloqueio/liberação da evolução. Chegar ao nível 10 e liberar golpe não comprova crescimento por cubos. Um fornecimento de itens por ferramenta de teste pode permitir verificação isolada, mas não foi realizado.
- Evoluir com criatura fora e a partir do depósito; verificar sequência visual e resultado salvo. Testar carga do SolarBeam separadamente.
- Sing/sono, Growl/redução de dano, congelamento e descongelar com fogo, confusão e paralisia. Queimadura e veneno já ocorreram, mas faltam chips, segundos, expiração e cura por item.
- Bônus, escudo e efeitos de cada golpe de Criatura 004, Criatura 007, Criatura 001 e Criatura 016; não basta o golpe causar dano para aprovar o Niagara.
- Conferir números/cores de dano eficaz, pouco eficaz e neutro; formas de área e possibilidade de sair delas antes do impacto.
- Shiny: textura própria, manutenção após capturar/soltar e força em combate.
- Perder uma luta sem criaturas em condições e conferir que os inimigos dos treinadores não atacam o treinador; verificar vitória, recompensa, conversa pós-luta e proteção contra interferência de outro jogador.
- Desmaio do treinador: OK no complemento da seção 10 — contagem, aviso, perda real de XP e retorno ao ponto atual, repetidos. Troca entre pontos/cidades ainda indisponível.
- Reteste histórico de vida após trocar criaturas curados, especialmente com treinador acima do nível 1.

### C. Grupo, troca e chat com dois jogadores

- Compartilhamento de XP por região (regra atual da seção 11): membros na mesma rota recebem mesmo em alturas distintas; rotas diferentes não compartilham. Não exigir teste antigo de distância como critério final. Frações, remoção/saída e liderança ainda sem confirmação detalhada.
- Amigos: envio, recebimento e aceitação confirmados; amigo aparece na lista. Recusa ainda não testada. Falha de presença online/ausente após desconexão registrada na seção 10.
- Saque compartilhado entre membros próximos e restrição para quem está fora do grupo.
- Troca: moedas, alterar oferta após Pronto, confirmação final e cancelar; conferir que itens não duplicam nem desaparecem e que movimento/interação retornam ao terminar. O movimento local já foi testado e fica bloqueado durante a troca, comportamento aprovado. Afastamento só deve ser testado se houver caminho aplicável, como deslocamento do outro participante.
- Chat: enviar em cada canal, verificar recebimento nas duas telas e usar um personagem fora do grupo para confirmar privacidade. Testar comandos de mensagem/convite/saída descritos na lista.
- Estado fechado do chat: Enter abre/foca, Enter vazio/Esc fecha e mensagem recebida gera indicador.
- Entrada coletiva, conclusão e energia da dungeon ficam para reteste após corrigir o chefe e o fluxo de grupo. Ainda falta conferir custos por dificuldade, cobrança na vitória, não cobrança na derrota, prêmio e proibição de captura.

### D. Itens e interfaces

- Dividir pilhas e descartar: executados e funcionaram no complemento da seção 11; confirmação de descarte não foi detalhada. Juntar pilhas ainda não relatado. Há novo bug de aparência de múltipla seleção de itens. Transferência por arraste e ambas as mochilas continuam com verificações específicas.
- Usar poção pela mochila com mira e seleção correta; conferir item equipado e persistência dos atalhos depois de reiniciar. Great Orb e intervalo de poções já têm falha registrada.
- Captura com mira: escolher entre corpos próximos, cancelar com Q e clique no chão; conferir consumo, quebra/sucesso, corpo e relação com o saque.
- Tela de saque: seleção, Pegar tudo, fechamento por distância e ao desaparecer o corpo; atacar outro inimigo com a janela aberta.
- Bestiário: uso, consulta das informações de escaneamento e bloqueio de segundo resgate confirmados nos complementos. Filtros/campos específicos e valor exato de XP não detalhados. Exigir captura para recompensa continua sendo mudança solicitada; janela foi considerada vazia para futura melhoria.
- Concluir as conquistas longas quando for oportuno; conferir a tela de Missões/Conquistas, progresso e recompensas. Ter concluído algumas não aprova todos os detalhes do diário.
- Renomear criaturas; girar o modelo na criação; opções de escala, qualidade, idioma e câmera; espelho com salvar/cancelar/fechar por distância.
- Menu Start bloqueando movimento/cliques no mundo; uma janela por vez, X e Esc; diálogos fechando ao afastar. Conversar e comprar não confirmam fechamento correto.

### E. Visual, mundo e dispositivos

- Animações específicas: Criatura 016, Criatura 129, Criatura 001 e um quadrúpede. Conferir asas, cauda, vinhas e corpo, além do bug de pernas ao atacar.
- Emotes, gestos/rotação dos NPCs, nomes e avisos de interação, balões de NPCs, bonés/óculos/roupas andando e versões masculina/feminina.
- Mapa/minimapa, marcas e movimento do chão; dicas iniciais e desaparecimento a partir do nível indicado na lista.
- Comparação de HUD, diálogo, login, criação e carregamento com as referências, incluindo 16:9, 21:9, 4:3 e 20:9.
- Portas/telhados de casa e laboratório, placas, descanso da mãe e baú da casa; o baú da casa não é o mesmo teste dos três baús de escolha.
- Espécies novas por região; mini-chefe/Shadow e drops; ficar/voltar, perseguição e orientação no combate; cursores, anéis, impacto, tremor e desaparecimento de corpos.
- Controle: todos os fluxos ainda pendentes, incluindo navegação, golpes, rodas, chat, convites, saque e criação. Toque: pendente onde aplicável.
- Não houve medição de desempenho neste relato. Os resultados antigos do histórico não certificam o build usado agora.

## 5. Correspondência com cada linha da lista atual

Os números abaixo são identificadores deste relatório, na mesma ordem das linhas do arquivo atual; não são a coluna “Ordem”, que repete muitos zeros. “Pendente” significa ausência de confirmação, não falha.

| Ref. | Linha da lista atual | Avaliação pelo relato / o que resta |
|---|---|---|
| 01 | Build de teste | PARCIAL: login/jogo usados; versão, comparação visual, modelos e desempenho não confirmados; criação travou em cenário específico. |
| 02 | Efeitos em Niagara | PENDENTE: usar ataques não confirma aparência de todos os efeitos, bônus/escudo/estados. |
| 03 | Animações das criaturas | PARCIAL COM FALHA: rigidez ao atacar andando; verificações de espécies específicas pendentes. |
| 04 | Masmorra | PARCIAL COM FALHA: etapas 1/2 e entrada funcionam; chefe foge; aura, captura proibida e conclusão não comprovadas. |
| 05 | Mochila com mouse | PARCIAL COM FALHA: poção rápida usada; Great Orb não arrasta ao atalho; dividir, juntar, confirmações e poção com mira pendentes. |
| 06 | Mochila no controle | PENDENTE: controle não testado. |
| 07 | Telas | PENDENTE para renomear, giro por arraste, ícones da loja e escala de UI. |
| 08 | Carga e evolução | PENDENTE para SolarBeam, evolução fora e no depósito. |
| 09 | Escanear e balões | PENDENTE; balão de NPC é distinto do balão de chat solicitado. |
| 10 | Emotes do personagem novo | PARCIAL COM FALHAS: Pose e Relaxar executam a mesma animação; Rir, Celular e Mochila não executam no teste. Acesso aos emotes de criaturas não encontrado. |
| 11 | Diário de missões | PARCIAL: progressão/conquistas observadas; layout, detalhes, ordenação e controle não comprovados. |
| 12 | Baú de escolha | PARCIAL COM FALHA: prêmio único OK; reaparecimento visual incorreto; confirmações da caixa não detalhadas. |
| 13 | Dicas dos primeiros minutos | OK para aparecimento/desaparecimento no teclado e mouse conforme complemento; nível exato e troca por controle/toque não medidos. |
| 14 | Mapa e minimapa | PARCIAL COM FALHA DE ACESSO: M abre mapa grande com Vila Inicial e legenda; botão inferior mostra Em breve em vez de abrir o mapa existente. Solicita retirar marcas de criaturas e manter posição própria/grupo. |
| 15 | Rodas | PENDENTE: controle não testado. |
| 16 | Bonés, óculos e roupas novas | PARCIAL COM FALHAS: cor de óculos muda jaqueta; cabelo atravessa/sobrepõe gorro e chapéu; gravata acompanha cor da roupa. Demais peças consideradas OK no teste; arte final em standby. |
| 17 | Espelho | PENDENTE. |
| 18 | Troca entre jogadores | OK nos cenários relatados: troca básica, moedas, quantidades antes/depois, fechamento nos dois clientes, bloqueio de movimento e de novas ofertas após ambos Pronto. Desfazer Pronto não testado. |
| 19 | HUD e conversa nas proporções | PENDENTE. |
| 20 | Teclas, gestos e toque | PARCIAL: jogou no teclado/mouse; ações específicas, foco e outros dispositivos não validados. |
| 21 | Comandos de cabelo/cor/corpo | PENDENTE: alterar aparência pela tela não comprova estes comandos. |
| 22 | Login/criação/carregamento contra referência | PARCIAL COM FALHA: telas usadas, travas observadas; comparação visual pendente. |
| 23 | Jogar como a criatura | PARCIAL: movimentação/ataques na dungeon usados; comando, pulo/recarga, retorno e outros dispositivos pendentes. |
| 24 | Shiny com textura própria | PENDENTE. |
| 25 | Entrar com personagem criado | PARCIAL COM FALHA: há criação/entrada funcionais; seleção de sexo reapareceu num fluxo com erro. |
| 26 | Menu Start | PENDENTE para bloqueio do mundo e comportamento dos itens rápidos. |
| 27 | Bestiário com mais informação | PARCIAL: informações de escaneamento consultadas; janela considerada vazia para futura ampliação. Cada campo da linha original não foi discriminado. |
| 28 | Convite no controle e saque dividido | PENDENTE: convite básico em teclado não cobre controle nem saque. |
| 29 | Tela da criatura e depósito de criaturas | PARCIAL COM FALHA/BLOQUEIO: equipe/golpes usados; edição de recolhido falha; guarda é só para itens por decisão de produto. Computador de criaturas no Centro de Criaturas ainda sem acesso confirmado na build. |
| 30 | Estados e números | PARCIAL: queimadura/veneno observados; chips, segundos e textos flutuantes não confirmados. |
| 31 | Ícones dos itens | PARCIAL COM FALHA: ícones menores após mudar categoria; primeiro item gigante; todos os desenhos pendentes. |
| 32 | Painel Social com três abas | PARCIAL COM FALHAS: pedido recebido e aceito, amigo aparece na lista. Faltam ações sociais e sinalização de pedidos. Presença online/ausente desatualizada após fechar o outro cliente. Ver seções 8 e 10. |
| 33 | Cubos e crescimento | BLOQUEADO no fluxo normal: chefe foge e impede obter/conferir recompensa da dungeon. Nível 10 e liberação de golpe não comprovam crescimento por cubos. |
| 34 | Energia da masmorra | PENDENTE para valores, cobrança na vitória e não cobrança na derrota. |
| 35 | Depósito só de itens | PARCIAL: guardar/retirar item OK; ausência de linhas de criaturas não confirmada. |
| 36 | Chat fechado e mira da bola | PARCIAL: Enter abre/fecha digitação; escolheu corpo entre dois e cancelou mira por Q e clique no chão. Indicador de mensagem com chat fechado não confirmado; canais têm falha. |
| 37 | Luta com treinador sem levar dano | PARCIAL: lutou/perdeu criaturas; imunidade do treinador, derrota total e recuperação pendentes. |
| 38 | Perto de você no controle | PENDENTE: controle e transferência de liderança não testados. |
| 39 | Painel Social e XP dividida | PARCIAL: convite, sair manualmente e divisão observada nos valores de XP OK; não informou números/fração. Remover/liderança pendentes. Mesma região e opções independentes de XP/saque/captura são regras futuras. |
| 40 | Chat e grupo | PARCIAL COM FALHA: entrega entre clientes OK; canais não filtram; alcance/privacidade/comandos pendentes. |
| 41 | Economia nova | PARCIAL: compra/venda OK; origem dos drops, ausência de dinheiro direto, preços e ritmo não avaliados. |
| 42 | Registrar no Bestiário | OK para impedir segundo resgate: tentou novamente e não conseguiu. Valor exato de XP não informado. MUDANÇA SOLICITADA: exigir captura, em vez de apenas espécie vista. |
| 43 | Treinadores da rota | PARCIAL: alguns combatidos; um reset semelhante ao rival; todos os NPCs, vitória/fala/XP e legibilidade pendentes. |
| 44 | Golpes novos | PENDENTE para Sing e Growl. |
| 45 | Rota com espécies novas | PENDENTE para lista completa e localização no Bestiário. |
| 46 | Luta com rival | FALHA: cura total inimiga na troca após desmaio; sequência de vitória e exclusividade pendentes. |
| 47 | Shiny forte | PENDENTE. |
| 48 | Estados novos | PENDENTE para sono, congelamento e confusão. |
| 49 | Voltar no ponto de cura | OK no cenário atual: após morrer retorna ao ponto de cura disponível. Só existe um ponto no teste; mudança entre cidades não testada. |
| 50 | Aviso de interação | PARCIAL: interação com placas/baús confirmada no teclado e mouse; avaliação exata do aviso e outros dispositivos não detalhados. |
| 51 | NPCs diferentes e com vida | PRECISA REFINAR: NPCs considerados travados/artificialmente animados. Movimentos naturais, respiração e giro suave ainda sem aprovação. |
| 52 | Itens rápidos | PARCIAL COM FALHA/MUDANÇA: uso de poções OK, intervalo falha; seleção automática indesejada; ciclar e persistir pendentes. |
| 53 | Personagem novo no mundo | PARCIAL: jogou com personagens; ambos os corpos, correr, encaixe e invisibilidade inicial não conferidos. |
| 54 | Barra e mouse | PARCIAL COM FALHA: golpes/itens usados, terceiro golpe some após retorno; clique sem andar, ocultação e aviso de nível pendentes. |
| 55 | Tela de criação | PARCIAL COM FALHAS: giro, cores e acessórios testados; há falhas de cores/encaixe e trava no cenário já registrado. Comparação com referência e controle pendentes; arte final em standby. |
| 56 | Criar de verdade | PARCIAL COM FALHA: criou e jogou; falha em conta após exclusões; persistência exata da aparência pendente. |
| 57 | Desmaio | OK: repetiu mortes, viu contagem de respawn e aviso de perda de XP e conferiu redução real de XP e retorno. Valores exatos/limites não foram medidos. |
| 58 | Janela de saque | PENDENTE para seleção, layout, sobreposição e controle. |
| 59 | Números de dano | PARCIAL: lutou com tipos diferentes; números/cores/efetividade não foram descritos. |

## 6. Complementos do arquivo histórico que não devem se perder

- **Recolher ao editar golpes** e **limpar estados ao recolher** estavam documentados como comportamentos antigos. Isso explica a existência no histórico, mas não os aprova diante das solicitações atuais.
- **Itens gigantes** já tinham uma linha histórica de reteste: o defeito continua observado no executável usado.
- **Recarga de poção de 1 s** aparece no histórico. A observação atual é ausência de intervalo perceptível; conferir implementação/versão e não assumir que a documentação garante funcionamento.
- **Salvar e voltar**, **vida após troca**, **fechar diálogo por distância**, **captura com mira/cancelamento** e **janela de saque fechando por distância** seguem incompletos neste relato.
- **Baú da casa**, **três baús de escolha** e **depósito** são testes distintos.
- **Portas/telhados**, **missões/recompensas**, **idioma**, **mini-chefe/Shadow**, **marcas de área**, **ficar/voltar**, **perseguição**, **cursores/anéis**, **sumiço de corpos** e **shiny** não ficam aprovados apenas por ter explorado o mundo.
- A linha histórica de **site** e as **decisões de desenho do mundo** são revisões separadas da sessão de jogo. Não foram avaliadas.
- As regras antigas de shiny dourado, número de golpes e teclas têm versões substituídas; não usar como critério adicional sem conferir a lista e o build atuais.

## 7. Ordem sugerida de correção e reteste

1. Criação travando e recuperação de erro/Voltar; conferir que personagens existentes continuam acessíveis.
2. Terceiro golpe após reconectar e acesso ao sétimo criaturas/depósito, para verificar os dados salvos.
3. Rival recuperando vida e poções sem intervalo, porque afetam a validade do balanceamento.
4. Chefe fugindo e entrada da party na dungeon; depois conclusão, recompensa e energia.
5. Estados preservados, edição de golpes de recolhidos e animação durante ataque.
6. Mochila, atalhos, canais do chat e melhorias visuais; depois completar a rodada no controle e toque.

Nenhuma correção de código foi executada nesta tarefa. Causas sugeridas pelo jogador permanecem hipóteses até investigação.

## 8. Complemento — Social e mochila de tela inteira

Relato adicional recebido em 18/10/2026, ainda com teclado e mouse. Este complemento atualiza a avaliação dos itens anteriores; não representa testes executados pelo assistente.

### 8.1. Respostas dos novos testes

| ID | Teste | Resultado |
|---|---|---|
| F17 | Adicionar integrante do grupo como amigo | FALHA DE ACESSO: não aparece a ação na aba Grupo. Evando precisou sair do grupo e procurar a pessoa em Perto de você para enviar o pedido. Não há evidência de que a regra do servidor proíba amizade em grupo; o problema observado é a ausência da ação na interface. |
| F18 | Convidar amigo para grupo pela aba Amigos | AÇÃO AUSENTE no cenário observado: a lista de amigos não oferece convite para grupo. |
| F19 | Iniciar troca com amigo próximo pela aba Amigos | AÇÃO AUSENTE no cenário observado: falta atalho de troca para o amigo que está perto. Isso não reprova a troca básica já realizada por outro caminho. |
| F20 | Descobrir pedidos de amizade recebidos | PARCIAL: pedido foi enviado e apareceu na aba Amigos, mas não houve notificação/indicação clara. O pedido existe; o problema é descobrir que chegou e onde responder. Aceitação, recusa e amizade persistente não foram detalhadas. |
| F21 | Abrir conversa privada por ações sociais | AÇÃO AUSENTE: Evando não encontrou opção para mandar mensagem privada na lista de amigos. Não comprova que mensagens privadas por comando de chat estejam quebradas. |
| F22 | Alternar categorias vazias da mochila de tela inteira | FALHA VISUAL/DE SELEÇÃO: Consumíveis, Bolas, Pedras, TMs e Equipamentos, com contagem zero, aparentaram ficar selecionados simultaneamente. Ao selecionar Materiais, que tinha um item, mostrou o item e desmarcou as demais categorias. Falta conferir se foi só destaque visual ou também estado interno; não há diagnóstico técnico. |
| F23 | Mostrar capacidade da mochila de tela inteira | NÃO ATENDE À APRESENTAÇÃO DESEJADA: Evando reforça que a grade deve mostrar posições disponíveis vazias e posições bloqueadas para expansão, além dos itens. O pedido vale também para a mochila de tela inteira. |

### 8.2. Comportamento solicitado para o Social

- **Grupo:** cada integrante deve oferecer Adicionar amigo, quando ainda não for amigo. Entrar em grupo não deve exigir sair dele para encontrar a ação de amizade.
- **Amigos:** permitir Convidar para grupo, Mensagem privada e, se estiver perto, Iniciar troca. O amigo deve poder ser encontrado diretamente sem percorrer dezenas de jogadores próximos.
- **Menu contextual no mundo:** Ctrl + botão direito sobre um jogador abre um menu dentro do jogo com Adicionar amigo, Convidar para grupo, Iniciar troca e Mensagem privada, conforme disponibilidade. A referência a “janelinha Windows” descreve um menu contextual, não uma janela externa do sistema operacional.
- **Pedidos:** criar uma quarta aba, exibida quando houver pedidos, com contador (por exemplo, Pedidos 1, Pedidos 2). Deve ficar perceptível que chegou pedido novo; a forma exata do aviso não foi definida.
- **Limite de amigos:** Evando solicita um limite e cita 50 como referência usada em jogos. Registrar 50 como proposta a confirmar, sem considerar a quantidade definitiva aprovada. Limite de pedidos pendentes não foi definido.
- **Mensagem privada:** a ação no menu contextual e na lista Amigos deve abrir a conversa privada com a pessoa escolhida no chat.
- **Troca em proximidade:** manter também a ação em Perto de você e oferecer o mesmo acesso em Amigos/menu contextual quando o alvo estiver no alcance permitido. O relato não solicita troca remota.

### 8.3. Comportamento solicitado para a mochila

- **Aba de todos os itens:** mostrar a capacidade total, com posições ocupadas, vazias disponíveis e bloqueadas para aquisição futura. “20 espaços” continua sendo exemplo, não configuração final.
- **Categorias:** apenas uma categoria deve ficar selecionada por vez, inclusive quando vazia; seleção anterior deve perder o destaque imediatamente.
- **Grade filtrada:** ao selecionar Equipamentos, Materiais ou outra categoria, mostrar apenas os itens correspondentes, sem repetir toda a grade geral de espaços vazios/bloqueados em cada categoria. Esta é a interpretação adotada de “só os que a gente tem”; não cria capacidade separada por categoria.
- **Categoria vazia:** nenhum item exibido, com a categoria atual claramente selecionada; não manter destaques das anteriores. Uma indicação de categoria vazia é recomendação de apresentação, não teste já aprovado.

### 8.4. O que ainda falta testar após este complemento

1. Aceitar e recusar pedido nas duas contas; verificar amizade nas duas listas e após sair/entrar. Não repetir apenas o envio, que já foi observado.
2. Verificar remover amigo, pedido repetido e situação de quem já é amigo ou já tem pedido pendente, quando essas ações estiverem disponíveis.
3. Após implementar as ações sociais, adicionar amigo sem sair do grupo, convidar pela lista Amigos, trocar com amigo perto e abrir conversa privada pelos dois acessos.
4. Confirmar que troca com amigo distante continua respeitando a proximidade; testar mensagem privada apenas entre os envolvidos.
5. Após corrigir categorias, alternar entre todas as categorias vazias e com itens e abrir/reabrir a mochila de tela inteira; só uma deve permanecer marcada. A mochila pequena mantém seu bug separado de item gigante.
6. Após definir/implementar o limite de amigos e a aba Pedidos, conferir contador, aparição/desaparição da aba e resposta ao atingir o limite. Não registrar aprovação de limite ainda indefinido.

Os exemplos de 50 ou 100 jogadores próximos explicam a necessidade de acesso direto; não foram testes de lotação executados nesta sessão.

## 9. Complemento — troca, computador de criaturas, bloqueios e Bestiário

Relato recebido em 18/10/2026 às 23h, com teclado e mouse.

### Resultados e correções de interpretação

| Item | Resultado atualizado |
|---|---|
| Movimento durante a troca | OK: tentou andar e clicar em locais do mundo, mas a janela bloqueou essas ações. Evando aprovou o comportamento. Não precisa repetir a tentativa de andar para concluir que ela está bloqueada. |
| Chat durante a troca | PARCIAL: continua acessível, mas fica atrás do escurecimento da janela. Solicitação de melhorar apresentação e criar conversa da negociação. |
| Guarda do depósito | CONFIRMADO: oferece abrir o depósito e despedir-se. Destina-se só a itens. Isso está de acordo com a separação desejada; não exigir botão de criaturas nesse NPC. |
| Depósito de criaturas | BLOQUEADO: deve ser acessado por computador dentro do Centro de Criaturas. Não foi confirmado se esse computador está implementado/acessível nesta build. Localizar o sétimo e guardar/retirar continuam sem teste, sem perda de criaturas comprovada. |
| Crescimento e evolução | BLOQUEADO no fluxo normal: não concluiu dungeon porque o chefe foge; a sessão acaba e retorna ao treinador. A hipótese de limite de tempo causando o encerramento não foi comprovada. |
| Nível 10 e golpe liberado | OK para progressão e liberação de habilidade. Não substitui os testes de cubos/crescimento/evolução. |
| Estados | FALHA reafirmada: veneno desaparece ao recolher e soltar. Duração longa, prazo específico por estado ou cura na Clara foram alternativas citadas; regra definitiva de expiração ainda não fechada. Preservar ao recolher permanece solicitado. |
| Poções | FALHA reafirmada: uso em sequência sem intervalo perceptível. “Infinita” descreve a sequência de uso; não comprova estoque infinito ou item sem consumo. |
| Bestiário | USO CONFIRMADO, com alteração de regra solicitada: recompensa de registro deve exigir captura da espécie. Não foram detalhados valor de XP recebido, resgate duplicado, filtros ou todos os campos. |
| Loja/economia | OK reafirmado para vender materiais obtidos em drops, comprar outros itens e usá-los. Ainda não comprova que nenhum selvagem dá dinheiro direto nem os preços exatos. |

### Novas solicitações

1. **Conversa da troca:** ao iniciar a negociação, abrir um canal/aba temporário de troca ao lado dos canais existentes. Conversa somente entre os dois participantes, visualmente acima do fundo escuro e abaixo da janela de troca. Deve permitir negociar valores sem liberar cliques/movimento no mundo.
2. **Fechar conversa da troca:** permitir fechá-la ao terminar a negociação e apagar seu conteúdo ao fechar. Não presumir que a conclusão da troca apaga automaticamente a conversa; essa automação não foi solicitada claramente. Trata-se de apresentação/retenção no chat, sem definição de política técnica de logs.
3. **Registro do Bestiário:** exigir captura para resgatar a recompensa. A regra antiga da lista, baseada em espécie vista, fica como critério a alterar; o relato não demonstra sozinho qual regra o servidor aplica hoje.
4. **Conquistas por espécie:** ideia para discussão futura — contar abates, exibir próximo marco e dar XP e eventualmente outro bônus. “100 Criatura 004” e valores de XP são exemplos; localização no Bestiário ou tela de conquistas, metas, recompensas e início/retroatividade da contagem ainda não definidos.
5. **Separação dos depósitos:** guarda e depósito atual ficam para itens; criaturas são geridos no computador do Centro de Criaturas.

### Fila prática restante nesta build

- **Salvamento:** comparar itens, dinheiro, equipe, posição e aparência após sair/entrar; terceiro golpe já tem falha registrada.
- **Amizade:** aceitar/recusar pedido e conferir as duas contas e após reconexão.
- **Grupo:** integrante longe, números de XP, remover/sair/transferir liderança e saque compartilhado.
- **Troca:** cancelar, modificar oferta após Pronto, moedas e retorno dos controles depois de fechar; não insistir em andar durante a janela, pois já foi conferido.
- **Mochila:** dividir/juntar pilhas e confirmação para descartar. Evitar gastar tempo repetindo Great Orb e categorias, que já têm falhas registradas.
- **Captura:** mira entre corpos próximos, cancelamento, consumo e falha/sucesso; não confundir com acesso ao sétimo no computador.
- **Bestiário:** testar se a recompensa pode ser obtida uma segunda vez; conferir informações e escaneamento. Após mudar a regra de captura, retestar espécie só vista versus capturada.
- **Desmaio do treinador:** aviso, contagem, efeito no XP e retorno ao ponto de cura.
- **Telas/mundo:** mapa, minimapa, espelho, renomear, emotes, fechamento de diálogo ao afastar, menu bloqueando o mundo, animações e efeitos ainda não descritos.
- **Outros estados e golpes específicos:** sono, congelamento, paralisia, confusão, bônus e escudo, se houver acesso aos criaturas/golpes necessários.
- **Controle/toque:** tudo permanece pendente nesses dispositivos; Evando pode deixar para a fase em que os ajustes de controle estiverem prontos.

**Aguardar correção ou acesso:** conclusão/recompensas/energia de vitória da dungeon, entrada conjunta do grupo, crescimento/evolução pelo fluxo normal e gestão do sétimo criaturas no computador. Se houver ferramentas de teste para fornecer cubos/criaturas, o teste isolado pode ser feito depois, sem aprovar a obtenção normal das recompensas.

## 10. Complemento — salvamento confirmado, presença social, captura e respawn

Relato recebido em 18/10/2026 às 23h10. Esta seção atualiza as pendências das seções anteriores: não voltar a pedir os testes já confirmados aqui.

### 10.1. Respostas dos testes

| Item | Resultado consolidado |
|---|---|
| Salvamento de itens e dinheiro | OK conforme observação: jogou no dia da build, fechou e voltou em outro dia; materiais obtidos, itens da mochila e quantidade de dinheiro se mantiveram. Não foi um teste de queda abrupta do servidor. |
| Salvamento da aparência | OK: aparência permaneceu igual. A falha do terceiro golpe continua separada, sem reprovar todo o salvamento. |
| Logout/troca de personagem e sair do jogo | AÇÕES AUSENTES: não encontrou botão para voltar à seleção/gestão de personagens nem botão para sair para a área de trabalho. Fechamento do cliente foi usado nos testes. |
| Aceitar pedido de amizade | OK: aceitou e amigo apareceu na lista como online. Recusa não testada. |
| Presença de amigos | FALHA: ao fechar o outro cliente, o personagem sumiu do mundo, mas a lista ainda indicava online. Depois de mudar de personagem, viu ausente. Atualização de presença está inconsistente; atraso exato e causa não medidos. “Ausente” não deve ser automaticamente interpretado como offline sem definir os estados. |
| Grupo após desconexão | OBSERVADO: com grupo formado, fechou o outro cliente e o grupo se desfez. Não foi definido se dissolução é a regra desejada nem testada recomposição ao reconectar. Não classificar como falha só por se desfazer. |
| Consumo de Esfera de Captura | OK conforme relato: consumo está correto. Não exigir repetir a contagem básica; cancelamento, alcance e altura são verificações distintas. |
| Recompensa do Bestiário | OK: tentou resgatar a mesma recompensa novamente e o jogo não permitiu. Resgate único funciona no cenário relatado. |
| Informações de escaneamento | CONSULTADAS: conferiu informações; considera a janela um pouco vazia e quer pensar em conteúdo adicional no futuro. Não especificou novos campos. |
| Morte do treinador | OK em várias repetições: contagem de respawn, aviso de XP perdido, redução real de XP e retorno ao ponto de cura atual. Só existe um ponto disponível; não comprova seleção entre múltiplos destinos. |
| Visual/mapa | Avaliação geral positiva. Posições mostradas foram observadas; deseja retirar marcas de criaturas e manter própria posição e membros do grupo. Isso não aprova automaticamente todas as resoluções e campos do mapa. |
| Paralisia | OCORRÊNCIA OBSERVADA no relato; não detalhou lentidão, chance de falha de golpe, duração ou indicador. Não marcar todos esses efeitos específicos como aprovados. |
| Sono, congelamento e confusão | NÃO TESTADOS: ainda não encontrou/aplicou esses estados durante o jogo. |
| Grupo em profundidade, troca em profundidade e dividir/juntar pilhas | AINDA PENDENTES: Evando informou que vai realizar; intenção de testar não é execução. |

### 10.2. Falhas e ações solicitadas

- **F24 — presença desatualizada:** ao desconectar, atualizar estado visível ao amigo. Investigar online/ausente/offline e atualização ao mudar personagem. Não assumir a causa ou cronometrar atraso inexistente no relato.
- **F25 — ações de saída ausentes:** incluir Voltar à seleção de personagens e Sair do jogo para a área de trabalho. Separar troca de personagem de sair da conta, caso ambas sejam implementadas; rótulos/fluxo definitivo não foram definidos.
- **Captura por distância e visibilidade:** exigir raio permitido e campo de visão do personagem. Distância numérica ainda não definida.
- **Captura por andar/plano:** impedir capturar de cima de uma montanha um corpo no nível inferior; precisa descer ao plano do alvo. “Mesmo plano” descreve a regra de andares/terreno, sem definição de tolerância de altura nem exigência matemática de Z idêntico. Campo de visão e detecção de andar devem ser detalhados na implementação.
- **Cidadania para definir respawn, futura:** começa em Aurora; em outra cidade, um NPC vende a definição daquela cidade como destino de respawn. Só uma cidadania/destino ativo: comprar outra substitui a anterior; voltar à cidade anterior exige pagar novamente. Não é desbloqueio permanente de vários destinos. Nome do NPC, preços e localização ainda não definidos.
- **Regra futura de respawn:** a cidadania deve definir o destino; esclarecer na implementação como ela se relacionará com o ponto de cura. O teste atual de retorno à Clara foi aprovado no sistema atual e não comprova cidadania.
- **Minimapa/mapa:** retirar indicação de posições dos criaturas; manter posição do próprio jogador e dos integrantes do grupo. Outros marcadores não foram decididos neste relato.
- **Escaneamento:** conteúdo adicional da janela será discutido depois; nenhum campo novo definido agora.

### 10.3. Fila curta atual — o que ainda cabe testar agora

1. **Grupo:** XP com integrante distante e valores perto; remover, sair, transferir liderança e saque compartilhado. Desconexão já observada; falta saber como fica ao reconectar e qual deve ser a regra definitiva.
2. **Troca:** cancelar, alterar oferta após Pronto, moedas, confirmação dos dois lados e retorno dos controles ao fechar. Bloqueio de movimento e troca básica já estão OK.
3. **Mochila:** dividir/juntar pilhas e confirmação ao descartar. Não repetir só os defeitos já registrados de filtros/ícone gigante/atalho da Great Orb.
4. **Captura:** cancelar mira com Q/clique no chão e escolher um corpo entre vários próximos. Consumo já está OK. Distância/visibilidade/andares precisam de regra implementada antes de aprovação.
5. **Amizade/chat:** recusar pedido; privacidade/alcance dos canais e comandos ainda não confirmados. Aceitar pedido já está OK; presença já tem falha.
6. **Outros estados:** sono, congelamento e confusão quando houver acesso; paralisia detalhada se necessário. Veneno/queimadura recolhidos já têm falha.
7. **Interfaces/visual não detalhados:** espelho, apelidos, emotes, diálogos fechando por distância, menu impedindo interação com mundo, efeitos/animações específicos e comparação de proporções de tela. Visão geral positiva não substitui cada um desses testes.
8. **Controle e toque:** continuam pendentes, para a etapa planejada por Evando.

**Continuam bloqueados:** computador/gestão do sétimo criaturas; conclusão da dungeon/chefe e suas recompensas; crescimento/evolução pelo caminho normal e entrada coletiva da party. Novas ideias (cidadania, chat de negociação, marcos de abates, limites e menus sociais) não entram como testes falhos de algo já implementado.

## 11. Fechamento da rodada — pilhas, sessão única, troca, emotes e mapa

Complemento recebido em 18/10/2026 às 23h21. Esta seção consolida o encerramento da rodada de teclado e mouse. Rodada encerrada não significa aprovação de todos os testes do arquivo original nem de controle/toque. As pendências históricas anteriores devem ser interpretadas com estas atualizações.

### 11.1. Últimos resultados

| Item | Resultado |
|---|---|
| Dividir pilha | OK: executou e dividiu. Quantidades exatas antes/depois não informadas. |
| Descartar item | OK: executou e jogou fora normalmente. Presença de confirmação não explicitada. |
| Juntar pilhas | NÃO RELATADO: não inferir que dividir comprova juntar. |
| Seleção de itens na mochila | FALHA F26: às vezes parece haver mais de um item selecionado sem que Evando tenha selecionado vários. Distinguir do defeito anterior de múltiplas categorias marcadas. Não foi confirmado se ações atingem itens indevidos ou se é só destaque visual. |
| Segunda sessão da mesma conta/personagem | OK: ao entrar no outro cliente, a sessão anterior foi desconectada; não manteve o mesmo personagem conectado duas vezes. Tempo exato não medido. |
| Dois personagens distintos da mesma conta | REGRA DEFINIDA, teste específico não relatado: uma conta só pode ter um personagem conectado por vez. Não aprovar o caso de personagens distintos apenas pelo teste do mesmo personagem. |
| Alterar oferta com ambos Pronto | OK segundo avaliação de Evando: depois de adicionar ofertas e ambos marcarem Pronto, não conseguiu acrescentar mais itens. Confirmar permaneceu como etapa seguinte. A conclusão básica da troca já havia funcionado em relato anterior; não afirmar que esta tentativa específica foi concluída se não explicitado. |
| Emotes do treinador | PARCIAL: Pose e Relaxar funcionam, mas repetem a mesma animação. Rir, Celular e Mochila não executaram. A hipótese de falta de animações não foi verificada. Abertura/escolha de emote funciona; catálogo completo não está aprovado. |
| Emotes dos criaturas | BLOQUEADO POR ACESSO: não encontrou botão/atalho para acioná-los. Não concluir que as animações não existem. |
| Mapa grande pela tecla M | OK para abrir: mostrou Vila Inicial, mapa ampliado e legenda. |
| Botão inferior de mapa | FALHA F27: mostra aviso de tela Em breve, enquanto M já abre mapa existente. Deve encaminhar ao mesmo mapa. Não confundir com o radar/minimapa da HUD. |

### 11.2. Regra de XP por região — substitui critério antigo de distância

- Compartilhamento é entre integrantes elegíveis do grupo na **mesma região/rota**, não apenas no mesmo mapa técnico do mundo aberto.
- Dois membros na Rota 1 compartilham. Um na Rota 1 e outro na Rota 2 não compartilham.
- Dentro da mesma região, diferença de altura não impede: um no alto da montanha e outro embaixo podem receber XP.
- Evando chamou a ideia inicialmente de raio, mas esclareceu que o limite desejado é a região. Não definir distância métrica nem exigir linha de visão sem nova decisão.
- Percentual/divisão exata, tratamento do integrante fora da região, bordas, morto/ausente e zonas internas/dungeons não foram definidos neste complemento.
- O teste antigo perto versus longe, com expectativa de quem está longe não receber, deixa de ser critério final. Após implementação, testar mesma região com distância/altura distintas e regiões diferentes.
- A restrição de altura da captura continua independente: XP pode compartilhar entre alturas da mesma região, enquanto lançamento de bola entre andares/plano foi proibido.

### 11.3. Troca: critério atualizado

O arquivo original esperava que mudar a oferta removesse o estado Pronto. Evando observou bloqueio de mudanças após ambos Pronto e aprovou esse comportamento. Registrar o bloqueio como aceito neste cenário, sem marcar como aprovado o critério antigo de edição/desmarcação. Caso seja necessário revisar a oferta, o caminho de desfazer Pronto/cancelar e os estados intermediários ainda precisam ser definidos ou conferidos. Não permitir mudanças invisíveis após a confirmação.

### 11.4. Encerramento e pendências reais

**Pode encerrar esta rodada.** Já há informação suficiente para encaminhar correções e mudanças. Nenhum código foi alterado nesta tarefa.

**Não comprovados, sem urgência de repetir toda a lista agora:** juntar pilhas; cancelar troca e retorno dos controles; moedas na troca; ações manuais de sair/remover/transferir liderança; recusar amizade; cancelamento da mira; sono/congelamento/confusão; detalhes não relatados de opções, espelho, renomear, efeitos específicos e proporções de tela. Esses itens permanecem abertos, não reprovados.

**Bloqueados ou para depois da correção:** computador de criaturas/sétimo capturado; chefe e conclusão/recompensa da dungeon; crescimento/evolução pelo fluxo normal; entrada conjunta do grupo; acesso aos emotes de criaturas. Retestar os bugs registrados depois das correções.

**Novas regras exigem validação futura:** XP por região, captura por alcance/visibilidade/andar, cidadania, chat de negociação e demais melhorias sociais. Não registrar como existentes ou aprovadas em execução.

**Controle e toque:** continuam não testados. Não classificar a rodada como aprovação completa da lista atual, que também exige esses dispositivos.

## 12. Complemento — verificação detalhada de itens, troca, captura e aparência

Recebido em 18/10/2026 às 23h33. Esta seção substitui os itens pendentes anteriores quando houver confirmação explícita. A mensagem terminou em “A parte de conta e salvamento”; não presumir resultados adicionais dessa continuação.

### 12.1. Itens e janelas

- **Juntar pilhas: falha de acesso/uso F28.** Na mochila grande, dividiu uma pilha de dois itens e não conseguiu reunir os dois: ao clicar só encontrou dividir/jogar fora. Não foi confirmado que arrastar sobre a outra pilha tenha sido tentado. A mochila pequena não foi testada nesse caso; sem extrapolar o defeito para ela.
- **Dividir: OK.** A interface de divisão apareceu e executou a separação.
- **Descartar com confirmação: OK.** Confirmou explicitamente que pede confirmação antes de jogar fora.
- **Depósito por clique: OK reafirmado.** Clicar envia diretamente. Transferência por arraste não comprovada nem necessária para repetir o teste básico por clique.
- **Usar pela mochila: falha F29 ampliada.** Tentou Esfera de Captura e cura e não conseguiu usar nenhum dos dois pela mochila. Uso de poção no atalho já funciona; são caminhos distintos.
- **Equipar atalho por arraste: falha reafirmada.** Não encontrou alternativa de equipamento manual. Persistência de uma seleção manual fica bloqueada até existir um caminho utilizável para escolhê-la.
- **Fechar janelas por afastamento: OK conforme relato.** Conferiu as janelas acessadas, incluindo depósito, e elas fecharam ao afastar. Não voltar a exigir esse mesmo teste básico; tipos de janelas não acessadas continuam sem confirmação.
- **HUD sobre janelas: falha intermitente F30.** Em sessões anteriores, o elemento azul ao redor do minimapa piscava sobre mochila de tela inteira/equipe. Não aconteceu na última sessão; registrar como intermitente, sem afirmar resolução.
- **Botão X: refinamento visual solicitado.** Foi considerado grande/grosseiro; ajustar aparência depois. Não foi relatada falha funcional de fechar por X.

### 12.2. Troca e grupo

- **Fechar/cancelar troca: OK.** Ao fechar a janela durante o teste, fechou nos dois clientes.
- **Trocar moedas: OK.**
- **Quantidades antes/depois: OK.** Conferiu transferência sem perdas indevidas no cenário testado. Não ampliar para toda possibilidade de duplicação.
- **Desfazer Pronto: não testado.** Significa voltar da fase pronta para revisar a oferta antes de confirmar; fica para depois. Não exigir como falha uma opção cujo fluxo ainda não foi definido.
- **Sair manualmente do grupo: OK.**
- **Remover integrante e transferir liderança: não testados.**
- **Divisão de XP: OK no cenário observado.** Evando conferiu valores dos integrantes e viu divisão; números/fração exatos não foram transcritos. Regra futura por região continua precisando implementação/verificação própria.
- **Saque de outro integrante: não testado e adiado.** Evando relata que essa opção não está disponível no formato atual. Validar depois das configurações de party, em vez de exigir agora.

**Configurações de party solicitadas, ainda inexistentes:** controles independentes para compartilhar XP, permitir saque entre membros e permitir capturar criaturas derrotado por outro membro. Deve ser possível grupo sem nenhum desses efeitos, inclusive para jogar dungeon junto. Exemplo: habilitar só XP sem liberar saque/captura. Não inferir método de distribuição de loot, valor padrão, permissão para mudar configurações ou tratamento de recompensa de dungeon; esses detalhes não foram definidos.

### 12.3. Chat e captura

- **Chat por canais: aguardar correção dos filtros.** Mensagem em Todos continuava visível em Grupo e demais abas. Testes completos de cada canal e privacidade não foram executados; não confundir exibição indevida com comprovação de entrega indevida. Retomar a rodada detalhada após corrigir o bug.
- **Enter: OK para abrir/fechar a digitação.** Foco exato, distinção de Enter vazio e notificação recebida com chat fechado não foram detalhados.
- **Escolha do corpo: OK.** Derrotou dois criaturas e a bola foi no que escolheu.
- **Cancelar mira com Q: OK.**
- **Cancelar clicando no chão: OK.** Consumo básico já tinha sido aprovado; não informou contagem específica no cancelamento.
- **Resultado de captura: aceito para teste.** Conferiu confirmação/sucesso e considerou a apresentação atual suficiente; refinamento visual futuro não reprova esse fluxo.
- **Depósito de criaturas, crescimento/evolução e dungeon:** bloqueios anteriores mantidos.

### 12.4. Missões, criação e interação

- **Missões: OK de modo geral.** No personagem nível 10 concluiu quase tudo que encontrou; ficaram duas conquistas sem obter. Nomes/objetivos dessas duas não informados; não afirmar que ambas são de 200 abates.
- **Girar o modelo na criação: OK.**
- **Alterar cores: testado com falhas específicas.** Não considerar todo o sistema de cores aprovado.
- **Óculos: falha F31.** Alterar a cor dos óculos muda a jaqueta, em vez dos óculos.
- **Gorro/chapéu: falha de encaixe F32.** Cabelo se sobrepõe ao acessório, deixando só parte inferior visível; precisa ajuste de cabelo sob o acessório.
- **Roupa social: problema visual F33.** Gravata ficou da mesma cor da roupa; separação de cores não atendeu ao esperado. Não há diagnóstico de material/máscara.
- **Outras peças:** consideradas OK no cenário testado. Corpo/roupas finais em standby porque podem ser substituídos por roupas novas ou personagens prontos.
- **Placas, baús e interação geral: OK no teclado/mouse**, ressalvados os defeitos de baús já registrados.
- **Dicas iniciais: OK para desaparecerem conforme a progressão.** Nível exato de desaparecimento não foi indicado; controle e toque continuam sem teste.

### 12.5. Animações e VFX em standby

- VFX ainda incompletos: Evando não conseguiu validar toda a biblioteca e pretende refazê-la. Não solicitar aprovação de todos os efeitos antes dessa etapa.
- **NPCs travados:** precisa refinar naturalidade das animações.
- Algumas animações/efeitos distintos de golpes foram vistos, mas isso não aprova a lista completa por espécie/golpe.
- **Bigode rígido:** relatou bigode que deveria ficar mais caído. Espécie/modelo exato não ficou claro; registrar sem inventar identificação.
- **Criatura 016 com asas abertas:** deseja asas fechadas nos momentos apropriados; precisa refinar pose/animação.
- Emotes que não executam e acesso aos emotes de criaturas continuam com avaliação anterior.

### 12.6. Pendências atuais após este complemento

**Testes pontuais ainda não feitos:** remover membro e transferir liderança; recusar amizade; desfazer Pronto se o fluxo existir; sono, congelamento e confusão. Menu Start bloqueando o mundo, opções, espelho, renomear e proporções de tela não tiveram confirmação específica. Não exigir novamente divisão/descarte, fechamento por distância, cancelamento de troca, moedas, quantidades, saída manual do grupo, escolha/cancelamento da captura ou giro do modelo.

**Aguardar correção ou implementação:** juntar pilhas/usar itens pela mochila/equipar atalhos; presença de amigos; filtros de chat e testes completos de canais; depósito de criaturas; dungeon/crescimento/evolução; configurações de party e permissões de saque/captura; mapa pelo botão; falhas de personagem e demais bugs já registrados.

**Em standby por decisão de Evando:** arte final de personagem/roupas, refinamento de animações e VFX. Duas conquistas restantes ainda sem conclusão. Controle e toque continuam para outra rodada.
