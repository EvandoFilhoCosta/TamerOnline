# Passe de temporada

Design de 2026-10-20. Trilha grátis implementada em 2026-10-21 pelo briefing do passe;
premium permanece em standby. Os números abaixo são provisórios.
Relacionados: [progressão](progressao.md), [itens](itens.md), [aparência](aparencia.md) e [persistência](contas.md).

### Implementação da trilha grátis (2026-10-21)

- `UPTSeasonPassSettings`: uma linha `+Seasons=` por temporada em `DefaultGame.ini`. A primeira,
  `Embers2026`, vai de 01/10/2026 00:00 UTC até 01/12/2026 00:00 UTC (fim exclusivo), com 16 níveis
  e limiares cumulativos de 100 em 100 XP. Esses valores e os prêmios são **PROVISÓRIOS**.
- `UPTSeasonPassComponent::Notify(Source, EventId)` é a única entrada de XP. Quest paga: 100 XP,
  até 100 eventos; derrota selvagem: 10, até 500; masmorra vencida: 100, até 100; primeiro registro
  explícito na dex de uma espécie capturada: 50, até 200. Limites são por personagem e temporada.
  Não há retroatividade de quests ou registros já concluídos, nem missões semanais adicionais.
- Quests usam seu id estável; registros usam espécie; derrotas usam sessão e identidade do corpo;
  masmorras usam o id único da run. Eventos e contagens ficam somente no servidor e persistem nos
  contadores, impedindo reaplicação após carregar. A conclusão remove a run antes de conceder XP.
- Chaves: `Pass.<SeasonId>.Xp`, `.Claimed.<Level>`, `.Source.<Source>` e `.Event.<Source>.<EventId>`.
  O nível é o id estável do único prêmio grátis desse nível. O histórico das outras temporadas permanece.
  Só XP e resgates são replicados, ao dono, por FastArray; o relógio UTC do servidor orienta a tela.
- Resgate apenas por `Net.Action.PassClaim`: janela ativa, nível atingido, prêmio existente e ainda
  não entregue. `GrantItem` entrega na bolsa ou no correio de recompensas. Entrega e marcação ocorrem
  no mesmo trecho síncrono do servidor e no mesmo snapshot de personagem, salvo pela transação e
  versão otimista já existentes. Falha de entrega mantém pendente. Não há nova chamada de backend.
- Tela 12.2 provisória acessível pelo tile Passe do Start: oito níveis por grupo, itens do catálogo,
  estados de resgate, nível, XP, prazo e linha premium bloqueada com o texto de standby. Analógico
  direito seleciona, LB/RB troca grupo, Interagir resgata e Voltar fecha; mouse usa os botões.
  Segue o gerenciamento comum de painéis cheios. Não oferece ativação premium nem compra de níveis.
- Não existe caminho de concessão premium. Contadores `.Premium` de entrada são ignorados.
  Regras puras: `PT.Gameplay.SeasonPass.*`; save: `PT.Gameplay.Persistence.Snapshot`;
  rede/entrega/repetição: passo `SeasonPass` da bateria; imagem: `passe_temporada.png` em `-Shots`.

As seções seguintes preservam a proposta original; nas escolhas abertas, vale a implementação acima.

## 1. Duas trilhas, uma progressão

O passe acompanha o personagem durante uma temporada. A trilha **grátis** está disponível para todos; a trilha
**premium** usa os mesmos níveis e a mesma experiência, mas possui recompensas próprias. Não há experiência
separada por trilha nem multiplicador premium definido.

Premium: **a definir com a loja de diamantes, standby**. Esta versão não envolve dinheiro real, cobrança,
checkout ou compra de níveis. A forma de habilitar o premium depende dessa definição futura; o cliente nunca
concede acesso por conta própria. A trilha grátis não depende dessa decisão para funcionar.

## 2. Experiência ao jogar

A experiência do passe é própria: não altera a experiência do treinador, os pontos dos golpes ou o crescimento
das criaturas. O servidor concede XP ao confirmar eventos de jogo elegíveis:

| Fonte | Momento da concessão |
|---|---|
| Quests | Conclusão validada e recompensa concedida pelo servidor |
| Derrotas | Crédito de derrota atribuído pelas regras de combate |
| Masmorras | Conclusão validada da instância, sem contar novamente o mesmo evento |
| Registro na dex | Primeiro registro elegível de uma espécie pelo personagem |

Os valores por fonte, limites de repetição e limiares cumulativos de XP de cada nível são dados da temporada.
Uma concessão pode atravessar vários níveis; o nível exibido é derivado da XP acumulada até o limite da temporada.
Não se toma o nível do treinador como nível do passe. Não há perda de XP do passe ao desmaiar nesta proposta.
O cliente só recebe o estado necessário para exibição; não informa quanto ganhou ou qual nível alcançou.

## 3. Temporada e recompensas como dados

Uma temporada é **uma linha de uma classe de settings** proposta, `UPTSeasonPassSettings`, com uma coleção de
temporadas. O nome é uma proposta para implementação futura, não uma classe existente exigida pela tela.

| Campo proposto | Conteúdo |
|---|---|
| SeasonId | Id estável, nunca reutilizado |
| NameKey | Chave localizável do nome |
| StartsAtUtc / EndsAtUtc | Janela de atividade, pelo relógio do servidor |
| LevelXpThresholds | Limiares cumulativos e quantidade de níveis |
| XpRules | Fontes elegíveis, valores e limites de repetição |
| Rewards | Linhas de recompensa por nível e trilha |
| PremiumPolicy | Política de acesso; standby até definição da loja de diamantes |

Cada recompensa tem `RewardId` estável dentro da temporada, nível, trilha, tipo, id de catálogo e quantidade.
Itens usam `ItemId` do catálogo existente: consumíveis, balls e cubos de crescimento são recompensas de item;
o cubo é definido pelo id que já representa seu elemento e tier. Cosméticos usam **appearance ids** estáveis
do catálogo de aparência, nunca caminhos de assets. Outras categorias cosméticas precisam de um catálogo
próprio aprovado antes de serem oferecidas. Ícone e nome vêm dos catálogos e de textos localizáveis.

Distribuição proposta: balls, itens e cubos na trilha grátis; cosméticos de temporada como foco da premium.
Quantidades, tiers e eventual presença de consumíveis na premium ficam para aprovação de balanceamento.
Não se promete ausência de efeito na progressão: cubos e consumíveis têm utilidade no jogo.
Nenhum prêmio ou número do protótipo visual constitui uma tabela aprovada.

## 4. Estado e resgate no servidor

O progresso é escrito **somente pelo servidor** e salvo como contadores do personagem no mecanismo existente
de persistência. A proposta de chaves inclui o id da temporada para preservar o histórico:

| Contador proposto | Valor |
|---|---|
| `Pass.<SeasonId>.Xp` | XP acumulada |
| `Pass.<SeasonId>.Premium` | Acesso validado pelo servidor, 0 ou 1; concessão em standby |
| `Pass.<SeasonId>.Claim.<RewardId>` | Recompensa já entregue, 0 ou 1 |
| `Pass.<SeasonId>.Source.<SourceId>` | Contagem de concessões quando a regra limitar repetições |

Os nomes são um contrato proposto, a compatibilizar com os limites das chaves de contadores antes de implementar.
Não é necessário salvar também o nível: ele deriva da XP e da configuração da temporada.
Uma nova temporada usa outras chaves; não apaga nem reaproveita as anteriores.

O servidor processa os eventos confirmados uma única vez, inclusive ao repetir uma resposta ou reconectar.
O pedido de resgate identifica temporada e recompensa, passa pela validação e pelo rate limit comuns e verifica
janela de resgate, nível, trilha, acesso premium quando necessário e ausência de resgate anterior.
Entrega e marcação de resgate devem ser uma operação persistente indivisível: repetir o pedido não duplica itens
nem cosméticos. Falha de entrega, inclusive falta de espaço, deixa o prêmio pendente e não marca o contador.
Itens passam pelas regras de inventário e cosméticos pela concessão de propriedade do catálogo de aparência.
Somente o dono recebe o estado privado necessário para a tela; nenhum contador do cliente é aceito como prova.

## 5. Tela do canvas: a rever

[Pass.dc.html](../UI/telas/Pass.dc.html) está **a rever**. O canvas apresenta um cabeçalho de temporada com tema,
tempo restante, nível e barra de XP; duas fileiras de recompensas (grátis e premium), navegação por grupos de
níveis, estados de bloqueio e resgate, cartões de missões e um botão de resgate. Também exibe oferta premium
e compra de nível por diamantes.

O tema “Brasa e Maré”, os 50 níveis, o prazo, a XP, as missões, os preços e os prêmios mostrados são exemplos.
Compra de nível e oferta de ativação precisam ser revistas conforme o standby da loja. A frase do canvas de que
nada dá força em combate precisa ser revista diante da proposta de itens e cubos. Missões semanais ilustradas
não definem ainda uma cadência obrigatória ou uma segunda fonte de XP por cima dos mesmos eventos.

O briefing de 21/10 autoriza a implementação provisória da tela. O comportamento usa o mesmo estado do
servidor com mouse/teclado e controle, textos localizáveis e as regras comuns de painel cheio.
O canvas original fica preservado; arte temática, missões semanais e ofertas de compra não foram implementadas.

## 6. Questões em aberto

- Qual a duração, o calendário UTC, o número de níveis e a curva de XP da primeira temporada?
- Quanto cada fonte concede? Quais derrotas contam, como tratar grupos e quais limites evitam repetição abusiva?
- O registro na dex considera visto ou capturado? Como tratar registros anteriores ao início da temporada?
- Haverá missões diárias ou semanais próprias? Como impedir dupla concessão pelo mesmo objetivo?
- Quais ids, quantidades, tiers de cubos e cosméticos compõem cada trilha? Como tratar cosméticos já possuídos?
- Como o premium será habilitado pela loja de diamantes? Haverá resgate retroativo dos níveis já alcançados?
- Qual a janela de resgate após o fim da temporada e o destino de recompensas não resgatadas?
- Como definir a deduplicação persistente dos eventos e garantir entrega e contador atômicos no backend atual?
- Qual revisão do canvas o dono aprova, incluindo navegação, estados de erro e retirada das ofertas em standby?
