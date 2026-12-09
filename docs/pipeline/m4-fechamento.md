# Fechamento do M4 (combate e captura)

Escrito em 07/10/2026. Fonte: Vol. 2 cap. 16 ("Checkpoint M4"), `docs/roadmap.md`, `docs/status-geral.md`.
**Nenhuma tag foi criada: a tag `v0.4-m4` e o checkpoint são do Evando.** O M2 e o M3 também não estão certificados
(os testes manuais abaixo certificam os três de uma vez).

## 1. O roteiro do livro, item por item

| # | O livro pede | Estado | Onde está / o que falta |
|---|---|---|---|
| 1 | Três zonas de selvagens com temperamentos diferentes; zonas vazias dormem | ✅ | `APTSpawnZone`, três tabelas por bioma, temperamento por espécie, zonas que dormem (`criaturas.md`) |
| 2 | Parceiro segue, luta, seis golpes com MP e cooldown; área marcada no chão permite desviar; poção, revive e medicina com cooldown | ✅ no código | Moldes Cone / Line / Area / Self com a marca (`golpes.md`), itens de uso (`itens.md`). **A marca no chão ainda não foi vista na tela** (§3) |
| 3 | Efetividade de tipo visível nos números | ✅ | 18 tipos (`type_chart.csv`), números de dano |
| 4 | Desmaio vira corpo; loot com crédito de abate; captura só no corpo, com potencial sorteado; Bestiário registra; drops da planilha | ✅ | ADR-023, `captura.md`, `drops.csv`, `bestiario.md` |
| 5 | Sétima captura vai para o DP; shiny continua shiny | ✅ | `PTCapture` (`CapturedToDepot`), `PTCreatureDepot`; o depósito ainda é por comando e painel provisório |
| 6 | Evolução por pedra com nível mínimo do treinador, mantendo a instância; golpes com cadeado; troca dos 6 fora de batalha | ✅ | `PTEvolution`, `PTMoveUpgrades` (ADR-024), o painel de golpes (`IA_Moves`, lista simples). O espaço 1 é fixo (decisão de UI de 07/10), então a troca vale para os espaços 2 a 6 |
| 7 | Líder, mini-chefe e Capitão Shadow por contagem; um Gigante com ranking | 🟡 | Líder e Shiny feitos. **Faltam** mini-chefe, Capitão Shadow e o Gigante com ranking |
| 8 | Montaria e surf em área de teste | 🟡 | As capacidades (F12) e as regras de zona existem e são testadas. **Faltam** os modos de movimento (montar, surfar) |
| 9 | Captura do Insights: 60 jogadores simulados e 200 selvagens; tag `v0.4-m4` | ⏳ | Não rodou. Depende do PC livre e de bots em quantidade (hoje a bateria usa 3) |

## 2. O que falta, em ordem

**Não depende do Evando (uma sessão pode fazer):**
1. ~~As bases em C++ da barra de golpes (espaço 1 fixo) e da janela de saquear.~~ Feito em 07/10.
2. ~~Trocar e aprimorar golpes por input de verdade, nos três dispositivos.~~ Feito em 07/10 como uma lista simples
   (`IA_Moves`: K / L3 / "Moves"). Falta a tela desenhada (5.4 do canvas) e um passo de bateria que a use de ponta a ponta.
3. ~~O depósito de criaturas pelo controle.~~ Feito em 07/10 (listas pelo controle: analógico direito e D-pad baixo).
4. ~~Mini-chefe e Capitão Shadow por contagem.~~ Feito em 08/10 (regra e dado; o visual do Shadow espera a arte).
   Também de 08/10: o ataque básico automático do parceiro e o passo 4.10 da bateria. De 09/10: **Ficar/Voltar** e
   os passos 4.11 (ordens do parceiro) e 4.12 (dois jogadores no mesmo corpo).
5. ~~A banda por jogador em combate.~~ Medida em 09/10 (passo `PerfCombat`): 2.900 B/s em média, 4.565 no pico.
6. Grade espacial, Animation Budget Allocator e a medição com 200 selvagens: **adiado para o M10** (10/10): a captura
   de 09/10 está dentro do orçamento com o que existe, e a medição com 200 pede os modelos finais.
   De 11/10: barra com 8 golpes, troca do tipo de bola, golpe extra do mini-chefe, anel do alvo pulsando, cursores e
   anéis do pacote de UI. **Não sobra item de código do M4 que não dependa do Evando** (o visual do Shadow e a
   biblioteca de efeitos são de arte).
   De 10/10: a barra da equipe mostra "Staying" / "Attacking", ícones de tipo na barra de golpes, drop próprio do mini-chefe,
   nada é selecionado sozinho.
7. ~~A captura de desempenho da bateria.~~ Feita em 09/10 (`20261006-071327`): tudo dentro do orçamento.

**Depende de decisão do Evando (está em "❓ Dúvidas" no README):**
- Qual golpe é o ataque básico do espaço 1; o remapeamento do direcional; os 3 pontos e o "Escapou!" da captura.
- Montaria e surf: fazer agora em área de teste, como o livro, ou deixar com o M9 (sugestão em uso: **M9**, porque
  precisam de animação e de modelo que ainda não existem).
- Gigante com ranking: sugestão em uso: **M9**, com os eventos.

**Só o Evando faz:**
- Os testes manuais (§4), a decisão de certificar M2 e M3, o S9, o checkpoint e a tag.

## 3. O que os prints locais mostraram (07/10)

Passo novo da bateria, só sob pedido: `Run-Acceptance.ps1 -PerfOnly -Shots`. Grava 11 prints pela câmera do jogo em
`Saved/Screenshots/TamerOnline_Local/` (têm criatura provisória: **ficam só no PC, nunca no git**).

| O que | Resultado |
|---|---|
| Shiny ao lado do normal | ✅ Cor claramente diferente (bege dourado contra laranja) e "(Shiny)" no nome |
| Painel do Bestiário | ✅ Abre com o botão, mostra vistos, capturados e a linha da espécie |
| Sequência da bola | ✅ A bola aparece ao lado do corpo, o texto de falha e o de captura aparecem. A bola é pequena na câmera do jogo (uns 15 px): difícil de notar |
| Piscar branco ao acertar | ✅ A criatura fica branca no acerto, com os números de dano |
| Marca vermelha do golpe em área | ✅ Confirmada no segundo print (o primeiro foi tirado tarde demais): um círculo vermelho no chão que enche, com o treinador dentro sem tomar dano |
| Marca de golpe em **cone e em linha** | 🐞 Tinha um bug: o alcance chegava **zerado** nos clientes (um campo de 5 bits do GameplayCue), então a marca saía sem comprimento. Corrigido em 07/10 com teste. **Ainda não vista com os olhos**: teste manual 1 |
| Outros | Depois de trocar o preset de qualidade, o treinador e um quadrado de chão ficam pontilhados por alguns segundos (some nos prints seguintes). Num print aparecem cápsulas de depuração de correção de rede em volta do treinador (só em build de desenvolvimento) |

## 4. Testes manuais, em ordem

**Desde 09/10 a lista é curta:** o topo de `docs/testes-pendentes.md` tem só o que precisa de olho ou de controle (18
linhas); 72 linhas passaram na bateria (`docs/testes-automaticos.md`). A ordem antiga, para referência:

1. Moldes de golpe e a marca no chão (o item não confirmado acima).
2. Captura no corpo: falha, nova tentativa, sucesso, sétima criatura no depósito.
3. Saque do corpo com crédito de abate (dois jogadores).
4. Status (queimadura, veneno, paralisia) e itens de uso.
5. Evolução por pedra; cadeado, aprimoramento e troca dos golpes.
6. Shiny e Bestiário.
7. Depósito de criaturas.
8. Capacidades e regras de zona; comandos de GM.
9. Os testes do M2 e do M3 que ainda estão abertos (seções antigas do arquivo).

Cada um com **teclado+mouse e com o controle**; bola e Bestiário também no **toque**. Padrão: PIE, "Play As Client",
2 a 3 jogadores, ~150 ms de latência.

## 5. Para criar a tag (quando o Evando decidir)
1. Testes manuais marcados por ele.
2. Bateria completa (duas rodadas) e a captura de desempenho com o PC livre, com a tabela contra `budgets.md`.
3. Os itens 🟡 e ⏳ do §1 feitos ou adiados com registro no roadmap.
4. Devlog, `status-geral.md` e README atualizados; só então `git tag v0.4-m4` e o push da tag.
