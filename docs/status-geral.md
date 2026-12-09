> Atualização de 12/10/2026: revisão dos cinco commits após e3e7a74, até 192ea17.
> Estado atual consolidado no README e em (relatório apagado em 12/10/2026, no histórico do git) (relatório apagado em 12/10/2026, no histórico do git).
> Os capítulos abaixo são históricos; datas futuras em commits de 08/10 não foram reconciliadas.
> Correções de aparência preparadas em PR, sem build Unreal executado nesta sessão.

# Status geral: a série × o roadmap × o código

Auditoria de 02/10/2026, depois do M2 S7 e da calibração das lutas (commit `ee37473`). Os blocos 2–8 do mesmo dia
(listados como "de hoje" abaixo) foram feitos em seguida: veja o devlog. Compara cada capítulo da série
(`docs/serie/*.pdf`) e o `roadmap.md` com o que existe no código e nos docs.

**Legenda:**
- ✅ **feito**;
- 🟡 **parcial** (o que falta está dito);
- ⏭ **adiado** (para onde);
- ❌ **faltando** (devia existir neste ponto e não existe, ou não tinha registro).

Itens sem registro antes desta auditoria estão marcados com **(novo registro)**. Todos estão juntos na seção 6.

---

## 1. Volume 0: o escopo mestre

| Cap. | Assunto | Status |
|---|---|---|
| 1 | Para que serve; "copie o catálogo para `docs/escopo.md`" | ✅ `docs/escopo.md` criado em 02/10 (o catálogo do cap. 3 com fase, onde e status) |
| 2 | As 17 fundações | 🟡 Veja a tabela abaixo |
| 3 | O catálogo completo | ✅ copiado em `docs/escopo.md`, com o status de cada sistema; cada um tem o seu marco no roadmap |
| 4 | Decisões pendentes, com recomendação | 🟡 Viraram ADR as que já pesaram: tipos de dano e hostilidade (ADR-006), camadas (ADR-005), sem nível de criatura (ADR-012). Ainda abertas: mega temporária × definitiva, modo loja, moeda por personagem × conta (só o ouro em `int64` está decidido, F2). Não bloqueiam nada antes do M3 |
| 5 | O que faltava | ⏭ Cada peça tem o seu marco no roadmap |
| 6 | 1.025 espécies: a conta honesta | ⏭ Depende da medição de tempo por criatura (M2 S9: `pipeline/criatura.md`) |
| 7 | Aviso de aleatoriedade paga | ✅ Regra registrada (F15/F16); nada pago existe |
| 8 | A nova ordem | ✅ É a tabela do `roadmap.md` |

**As 17 fundações:**

| # | Fundação | Marco | Status |
|---|---|---|---|
| F1 | Conta → mundo → personagem | M5 | ⏭ M5 (`PTOnline` é só o módulo vazio) |
| F2 | Dinheiro `int64` em carteira | M3 | ⏭ M3 (nenhuma carteira ainda) |
| F3 | Modelo único de item e contêiner | M3 | ⏭ M3 |
| F4 | Recompensa pelo correio | M3 | ⏭ M3 |
| F5 | A ficha completa da criatura | M1–M4 | ✅ Ficha completa no M2 S2 (ADR-012). 🟡 Falta o **gênero** (macho/fêmea/sem gênero), pedido para o bloco 4 de hoje |
| F6 | Ordem das camadas de atributo | M1 | ✅ ADR-005 (a camada Variante existe, sem uso até o bloco 3) |
| F7 | HP, MP, esquiva, precisão, velocidade | M1 | ✅ |
| F8 | Estado "em batalha" | M1 | ✅ |
| F9 | Hostilidade | M1 | ✅ `CanDamage`/`CanTarget` (ADR-006, `combate.md` §8) |
| F10 | Crédito de abate | M4 | ⏭ M4 |
| F11 | Barramento de eventos | M1 | ✅ |
| F12 | Capacidades de espécie e de zona | M4 | ⏭ M4 (os campos `CanRide`, `CanSurf`... ainda não estão no `UPTSpeciesData`) |
| F13 | Camadas de aparência do treinador | M1 | ✅ (a camada de transporte espera o M9) |
| F14 | Relógio, temporadas, resets | M5 | ⏭ M5 |
| F15 | Aleatoriedade no servidor com log | M4 | 🟡 O padrão já existe (dano, spawn com semente no log); captura, potencial e drop vêm no M4 |
| F16 | Direitos e chaves | M5 | ⏭ M5 |
| F17 | Papéis de staff | M1 | ✅ (os papéis ainda vêm de config, não do backend: M5) |

## 2. Volume 1: plano mestre e fundação (M0–M1)

| Cap. | Assunto | Status |
|---|---|---|
| 1–3 | Método, ferramentas, respostas | ✅ (`CLAUDE.md`, `colaboracao.md`) |
| 4 | Ordem de criação | ✅ Substituída pelo Vol. 0 cap. 8 (`roadmap.md`) |
| 5 | As 8 regras de ouro | ✅ No `CLAUDE.md` |
| 6 | Orçamentos | ✅ `budgets.md`; medidos no M1 e no M2 S5. 🟡 A captura do S7 está pendente (PC ocioso) |
| 7 | A oficina | ✅ M0 |
| 8 | Projeto em C++ | ✅ |
| 9 | Framework, câmera, controles | ✅ (toque com controles na tela) |
| 10 | Rede | ✅ RPC guard, rate limit, relevância pelo corpo (ADR-010) |
| 11 | GAS | ✅ (regen de HP e hit react ficaram para o M4, registrados) |
| 12 | O treinador | ✅ C12a. ⏭ C12b (merge da malha no celular) no M10 |
| 13 | Interação universal | ✅ |
| 14 | Checkpoint M1 | ✅ Tag `v0.1-m1`; as pendências estão em `m1-resumo.md` §4 |

## 3. Volume 2: criaturas e combate (M2 em andamento, M4)

| Cap. | Assunto | Status |
|---|---|---|
| 1 | Pipeline de criatura no Blender (scripts de export e validação, bípede de teste) | ⏭ Adiado para a primeira criatura nossa (decisão 2 do M2, roadmap) |
| 2 | Material-mestre: shiny por máscara, emissivo, rim, shadow, piscar ao levar dano, fade | 🟡 `M_PT_Creature` tem cor, normal, emissivo e a chama ligada ao HP (CPD). **Faltam sem registro:** `RimStrength`, `HitFlash` (piscar branco) e `DitherFade` (sumir ao desmaiar/recolher) **(novo registro)**. Shiny e shadow ficam com as variantes (M4). O vinil fosco do `arte.md` entra no bloco 6 de hoje |
| 3 | VFX: biblioteca Niagara, Effect Types, `NS_Body_TailFlame` | ⏭ A chama hoje é a malha do modelo provisório (anotado no devlog do S4). **Sem registro no roadmap:** a biblioteca de moldes Niagara, os Effect Types por preset e o `UPTBodyVFXComponent` **(novo registro → M4, com os moldes de golpe)**. A bola do Ember é um ator cosmético local, não Niagara |
| 4 | Modelo de dados (espécie, golpe, instância, Asset Manager, validador, importação por CSV) | ✅ ADR-012. ⏭ Taxa de captura, chances de variante e capacidades por espécie no M4 |
| 5 | Criatura 004 de ponta a ponta | 🟡 No jogo com modelo provisório, dois golpes, três clientes. ⏭ M2 S9: 20 na tela no preset mobile, `pipeline/criatura.md`, tag `v0.2-m2`. O vídeo "do Blender ao jogo" espera a primeira criatura nossa |
| 6 | Parceiro: soltar, recolher, seguir | ✅ S5 (ADR-015). Ficar/Voltar e ataque básico automático feitos no M4 (09/10). **Sem registro:** os GameplayCues de arremesso da Esfera de Captura, raio vermelho e materialização ao soltar/recolher **(novo registro → M4, com a captura)** |
| 7 | Combate com GAS | 🟡 S6: Melee e Projectile, MP, cooldown, a barra, números de dano. ⏭ M4: Cone/Beam/Area/Self, marcação no chão, tabela de 18 tipos, status, poções/revive. **Sem registro:** (a) "golpe que erra não gasta o cooldown inteiro (ajustável no dado)"; (b) medir a banda por jogador em combate (Network Insights); (c) piscar branco e tremor de câmera ao acertar **(novos registros → M4)** |
| 8 | Selvagens: spawn e IA | 🟡 S7: StateTree, temperamento, leash, zonas que dormem, URO. ⏭ M4: grade espacial e significância. **Sem registro:** Animation Budget Allocator (o S7 ligou só o URO) e a meta de 200 selvagens com o tick abaixo de 20 ms **(novo registro → M4/M10)**. "Três zonas com espécies diferentes" vem no bloco 8 de hoje. Hoje o bloco 3 troca o temperamento por espécie pelo Líder |
| 9 | Variantes (Shiny, Shadow, Líder, Gigante) | 🟡 Líder (02/10) e **Shiny** (06/10: sorteado no spawn com registro, parâmetro de material, mantido na captura; `bestiario.md`). ⏭ Capitão Shadow, mini-chefe e Gigante no M4/M9; shiny com as 4 cores por região quando os modelos finais tiverem a máscara |
| 10 | Desmaio, corpo, loot com dono | ✅ 05–06/10: crédito de abate, drops como dado, **corpo que fica 60 s, 25 s só do dono, saque pela interação "Loot"** (`captura.md`, ADR-023). ⏭ Janela de loot listando os itens, auto-loot, brilho dourado do dono (HUD); divisão em grupo (M8) |
| 11 | Captura | ✅ 06/10: bola como item (Esfera/Great/Ultra), só no corpo desmaiado, chance do livro como dado, sorteio e potencial registrados, a sétima vai para o depósito; **Bestiário** visto/capturado (`bestiario.md`). ⏭ Potencial em estrelas e página da espécie (HUD), XP ao registrar, bolas temáticas, VFX em Niagara |
| 12 | Party, treinador, evolução, golpes | ✅ 06/10: **evolução por pedra e nível** na mesma instância (`evolucao.md`), **escolha dos 6 golpes fora de combate com cadeado por nível** e **pontos de aprimoramento** (`golpes.md`, ADR-024), **depósito de criaturas** (`equipe.md` §5). ⏭ O painel da criatura (hoje por console), o resumo público da equipe, bloquear soltar espécie acima do nível (já existia) |
| 13 | Laboratório do Professor Arruda | ⏭ M6 |
| 14 | Montaria, surf, voo | ⏭ M9. **A base (F12) foi feita em 06/10:** capacidades por espécie e regras de zona como dado, com uma consulta única (`capacidades.md`); nenhum modo de movimento ainda |
| 15 | Formas, aprimoramento, ovos | ⏭ E1 (os campos já estão na ficha F5) |
| 16 | Checkpoint M4 | ⏭ M4 |

## 4. Volume 3: mundo, cidade e vida (M6–M8, E1)

| Cap. | Assunto | Status |
|---|---|---|
| 1 | Kit modular e montagem | ⏭ M7 (o L_Dev é graybox) |
| 2 | Andares, escadas, tetos que somem | ⏭ M7. A IA selvagem já ignora alvos a mais de um andar (250 uu) |
| 3 | Iluminação fixa e atmosfera | 🟡 A luz do L_Dev é a padrão. A calibração entra no bloco 6 de hoje; o resto no M7 |
| 4 | A primeira cidade | ⏭ M6 |
| 5 | NPCs e diálogo | 🟡 Um NPC de teste com uma frase (S4c). ⏭ Diálogo de verdade no M6 |
| 6 | Vozes e idiomas | 🟡 Todo texto já é `FText`/String Table. ⏭ Vozes e outros idiomas no M6 |
| 7 | Itens | ⏭ M3 |
| 8 | Economia, lojas, depósitos | ⏭ M3 / M8 |
| 9 | Quests e cutscenes | 🟡 O baú "uma vez por personagem" (registro em memória). ⏭ M5/M6 |
| 10 | Masmorras e hordas | ⏭ M7 / M9 |
| 11 | Housing | ⏭ M8 |
| 12 | Social | ⏭ M8 (os emotes do treinador e os das criaturas, com a roda de emotes, já existem: M2 S8) |
| 13 | A interface completa | 🟡 Barras de HP, barra de golpes, aviso de interação, controles de toque, tela de corpo. ⏭ HUD Diablo completo; retratos da party no bloco 7 de hoje (provisório). Opções, ícones por plataforma e remapeamento esperam o menu de opções |
| 14 | Habilidades de campo, pesca, subaquático | ⏭ M7 / E1 |
| 15 | Correio, guilda, rankings, PvP | ⏭ M8 / E1 / E2 |
| 16 | Ginásios, Liga, conquistas, eventos | ⏭ E1 |
| 17 | Checkpoint M6–M8 | ⏭ |

## 5. Volume 4: servidor, escala e lançamento (M5, M10, M11)

| Cap. | Assunto | Status |
|---|---|---|
| 1–3 | Backend, contas, persistência | ⏭ M5 (`PTOnline` vazio; nada se salva entre sessões) |
| 4 | Servidor dedicado de verdade | ⏭ M10 (precisa de engine compilada do código-fonte) |
| 5 | Regiões, canais, fila | ⏭ M10 |
| 6 | Teste de carga com bots | 🟡 A bateria de aceitação roda 3 bots com servidor dedicado. ⏭ A carga de verdade (60 jogadores, 200 selvagens) no M10 |
| 7 | Segurança e anti-cheat | 🟡 Servidor autoritativo, RPC guard e rate limit. ⏭ Detecção de padrões e expulsão no M10 |
| 8 | VIP, premium, aviso de PI | 🟡 A regra de PI está seguida (modelos provisórios só locais, nada pago). ⏭ M5/M10 |
| 9 | Mobile | 🟡 Controles de toque, perfis Android, prévia mobile. ⏭ Aparelho de verdade no M10 |
| 10 | Checklist de otimização | 🟡 Capturas por estágio. ⏭ Build cozido no M10/M11 |
| 11 | Telemetria e operação | ⏭ M11 |
| 12 | Launcher | ⏭ M10 |
| 13 | Staff | 🟡 Papéis e log de comandos (F17). ⏭ Ferramentas e painel no M10 |
| 14 | Portfólio | ⏭ M11. Lembrete: nada com os modelos provisórios vai para o portfólio |
| 15 | Vertical Slice 1.0 | ⏭ M11 |

## 6. Itens pequenos sem registro (achados nesta auditoria)

| # | Item | Fonte | Proposta |
|---|---|---|---|
| 1 | `docs/escopo.md` com o catálogo do Vol. 0 | V0 C1 | ✅ feito em 02/10 (noite) |
| 2 | `RimStrength`, `HitFlash` e `DitherFade` no `M_PT_Creature` | V2 C2 | M4, junto com shiny e shadow (o mesmo material) |
| 3 | Biblioteca de moldes Niagara, Effect Types por preset e `UPTBodyVFXComponent` (a chama em Niagara) | V2 C3 | M4, com os moldes de golpe (Cone/Beam/Area) |
| 4 | Cues de soltar/recolher (arremesso, raio vermelho, materialização) | V2 C6.1 | M4, com a captura (a mesma Esfera de Captura) |
| 5 | Golpe que erra não gasta o cooldown inteiro (ajustável no dado) | V2 C7.3 | M4 (um campo no `UPTMoveData`) |
| 6 | Banda por jogador em combate (Network Insights) | V2 C7 "pronto quando" | ✅ Medida em 09/10 (`20261006-071327`): 2,9 KB/s de média e 4,6 KB/s de pico por cliente em combate, contra 10 KB/s de orçamento |
| 7 | Piscar branco e tremor de câmera ao acertar | V2 C7.3 | ✅ Feito: piscar branco em 06/10, tremor de câmera em 07/10 (`PTHitShake`, `combate.md` §14) |
| 8 | Animation Budget Allocator; meta de 200 selvagens com o tick abaixo de 20 ms | V2 C8 | M4 (com a grade espacial) e a medição no M10 |
| 9 | Gênero na ficha (F5) | pedido de hoje (a série não cita) | Bloco 4 de hoje |

Esses itens entram no roadmap ("Stays in M4") no commit desta auditoria.

## 7. Atualização de 06/10/2026 (dia autônomo: M4 em andamento)

- **Linhas mexidas na seção 3:** capítulos 9, 10, 11, 12 e 14 (acima). Os capítulos 7 (moldes de golpe) e 2 (piscar
  branco e sumiço em dither) **continuam como estavam na `main`**: o trabalho existe, mas está na branch local
  `wip/m4-move-shapes`, porque a bateria falhou duas vezes no passo novo (ver o devlog de 06/10, bloco 2).
- **Itens da seção 6:** o 2 (`HitFlash`, `DitherFade`), o 5 (golpe que erra devolve cooldown) e parte do 7 (piscar
  branco) estão nessa mesma branch; `RimStrength` (item 2) e os cues de soltar/recolher (item 4) já estavam feitos
  desde 02–03/10; o 9 (gênero na ficha) também. Seguem abertos: 3 (biblioteca Niagara), 6 (banda em combate), 7
  (tremor de câmera), 8 (Animation Budget Allocator e a meta de 200 selvagens).
- **Novos registros de hoje** (tudo com destino na tabela de pendências do `README.md`): painel da criatura, janela
  de loot, página do Bestiário e potencial em estrelas (HUD); XP ao registrar no Bestiário; sequência de evolução na tela;
  shiny por máscara de 4 regiões; depósito com caixas; modos de movimento e obstáculos que vão usar o F12 (M9/M10).
- **Capítulo 16 (checkpoint do M4):** não rodou e não tem tag. É do Evando.

## 8. Atualização de 07/10/2026 (tarde autônoma)

- **Capítulo 7 (combate) e capítulo 2 (material):** os moldes de golpe, a marca no chão, o reembolso do erro, o
  piscar branco e o sumiço em dither **entraram na `main`** (a branch `wip/m4-move-shapes` não existe mais). O
  tremor de câmera ao acertar entrou também. Um bug da marca em cone e linha (o alcance chegava zerado nos clientes)
  foi achado no log e corrigido.
- **Capítulos 10 a 12:** a janela de saquear ("Pegar tudo" / "Pegar os marcados") e o espaço 1 fixo da barra estão
  na `main`, com o **painel de golpes por tecla** (`IA_Moves`: K / L3 / "Moves") e a **mochila e o depósito de
  criaturas pelo controle**. Esse último bloco ficou estacionado numa branch local por duas falhas seguidas da
  bateria; as falhas eram do roteiro, foram corrigidas e o bloco voltou no mesmo dia.
- **Itens da seção 6:** fechados o 2, o 5 e o 7. Seguem abertos: 3 (biblioteca Niagara: arte), 6 (banda em combate:
  precisa da captura com o PC livre), 8 (Animation Budget Allocator e 200 selvagens: medição própria, M10).
- **Capítulo 16 (checkpoint do M4):** a lista está em `docs/pipeline/m4-fechamento.md`. Não rodou e não tem tag.
- **UI:** as decisões dos grupos 1 a 5 do canvas estão em `docs/gdd/ui.md`; o pacote de marca e ícones está em
  `docs/UI/`, sem importar nada no Unreal. Os grupos 6 a 14 esperam revisão.
- **M5:** só o rascunho do modelo (`docs/gdd/contas.md`). Nenhuma ferramenta do Supabase foi usada.
- **Bateria completa do fim do dia:** `20261005-180758`: build sem warnings, 116/116 testes unitários, 2 rodadas com 429/429 cada. Captura de desempenho: **não rodou** (o PC esteve em uso a tarde toda: navegador, Steam e Discord abertos). Está pendente desde 06/10 e é a primeira coisa a fazer com o PC livre.

## 9. Atualização de 08/10/2026 (testes manuais do Evando e sessão autônoma)

- **Testes manuais:** o Evando testou o M2 (S1 a S8 e os blocos) e o M3: quase tudo aprovado. As falhas (avisos
  que faltavam ao soltar e trocar criatura, corpo com barra de vida, `PTSpawnCreature` empilhando) foram corrigidas e
  esperam reteste. O S9 e as tags continuam com ele.
- **Respostas às 13 dúvidas:** ADR-025 (nome "Tamer Online", ataque básico por espécie, mapeamento do controle,
  captura com luz verde ou vermelha, evolução em 16 e 36, login por e-mail e senha, montaria/surf/Gigante no M9,
  direção de arte por bioma, vida e dano altos).
- **Capítulo 6 (parceiro):** ataque básico automático e Ficar/Voltar feitos (09/10), os dois com passo na bateria
  (4.11). Falta a marca na HUD de "parado" e do alvo engajado.
- **Capítulo 9 (variantes):** mini-chefe e Capitão Shadow por contagem de abates feitos (regra e dado); falta o
  visual do Shadow, o golpe extra e a tabela própria do mini-chefe, a contagem por mundo. Gigante: M9.
- **Capítulo 14 (montaria, surf):** M9, por decisão dele.
- **Arte:** o mapa estilizado de teste foi reprovado; a ADR-022 voltou para revisão. Feito: clima por bioma como
  dado (`arte.md` §12). Falta o conteúdo.
- **UI:** primeiro import do pacote (cursores, anéis, marcador, ícones de tipo); HUD provisória menor.
- **Itens da seção 6 ainda abertos:** 3 (biblioteca Niagara: arte), 6 (banda em combate: precisa da captura), 8
  (Animation Budget Allocator e 200 selvagens: M10).
- **Bateria completa do fim do dia:** `20261005-235239`: build sem warnings, 118/118 testes unitários, 2 rodadas com 440/440 cada. Captura de desempenho: **não rodou** (o PC continuou em uso: navegador, Steam e Discord abertos). Pendente desde 06/10; é a primeira coisa a fazer com o PC livre.

## 10. Atualização de 09/10/2026 (respostas, desempenho, arte, Ficar/Voltar, M5 no papel, verificação automática)
- **Respostas do Evando às 7 dúvidas** (ADR-025 §13): nível máximo 99, Wing Attack como Ataque do Criatura 006, cursor
  35 % menor, View segurado abre o mapa (quando existir), vida e dano em ×10, mega evolução desenhada no papel.
- **Corrigido:** a criatura trocada saía com uma fração da vida quando o treinador estava acima do nível 1.
- **Captura de desempenho** `20261006-071327`, com um trecho em combate: tudo dentro do orçamento; banda por jogador
  em combate 2.900 B/s em média e 4.565 no pico (orçamento 10.240). Fecha o item 6 da seção 6.
- **Arte:** segundo mapa de teste, cheio, com três lugares e os climas (só no PC do Evando, esperando aprovação). O
  pacote e os prints ficam fora do git até a licença ser confirmada.
- **Capítulo 6 do Vol. 2 (parceiro): completo.** Ficar/Voltar feito; os dois comandos têm passo na bateria (4.11).
- **M5 (Vol. 4 cap. 1 a 3): no papel.** `docs/gdd/contas.md` completo e ADR-026 com as tabelas. Nada criado.
- **Verificação automática dos testes manuais** (`docs/testes-automaticos.md`): de 116 linhas, 72 passaram na bateria,
  0 falharam, 28 têm a lógica coberta e só falta olhar, 13 são manuais, 2 ainda não têm teste. Passo novo 4.12, com
  dois robôs no mesmo corpo.
- **Bateria completa do fim do dia:** `20261006-084615`: build sem avisos, 122/122 testes de unidade, 2 rodadas com 469/469.

## 11. Atualização de 10/10/2026 (respostas do Evando, seleção, arte composta, M5 em arquivos)
- **Respostas** (ADR-025 §14): LT + RT mantido; seleção fica até a criatura desmaiar; pedra da mega na mochila;
  números da mega só com testes de jogadores; tabelas do M5 aprovadas; pacote de arte licenciado.
- **Seleção:** nada é selecionado sozinho (era o "bug" visto no teste); "voltar" mantém a seleção.
- **Parceiro na HUD:** a barra da equipe mostra "Staying" e "Attacking". **Ícones de tipo** na barra de golpes.
- **Mini-chefe:** tabela de drop própria (condição MINIBOSS). Faltam o golpe extra e a contagem por mundo.
- **Arte:** terceiro teste, composto (chão com textura, grama, bosques, contraste), com prints no README.
- **M5:** as 4 migrations da ADR-026 escritas em `Backend/supabase/migrations/`, **não aplicadas nem executadas**.
- **Testes:** o que a máquina confere saiu da lista do Evando; sobraram 20 linhas de olho e de controle.
- **Bateria completa do fim do dia:** `20261006-104855`: build sem avisos, 123/123 testes de unidade, 2 rodadas com 471/471.

## 12. Atualização de 11/10/2026 (M5 aplicado, site, 8 golpes, bola, cursores e anéis)
- **M5 (Vol. 4 cap. 2 e 3, lado do banco):** 6 migrations aplicadas no projeto de desenvolvimento; 14 tabelas, todas
  com RLS e política; as quatro portas (listar, criar, jogar, resgatar ticket) como funções do banco; 35 testes SQL.
  Falta o lado do jogo (`PTOnline`, telas, ticket no `PreLogin`, salvar e carregar).
- **Site:** cópia sem os modelos provisórios em `docs/site/index.html`.
- **Vol. 2:** barra com **8 golpes** (LT + A / B), troca do tipo de bola, golpe extra do mini-chefe, anel do alvo
  pulsando enquanto o parceiro ataca sozinho.
- **UI:** ícones de tipo no painel de golpes; cursores de falar, capturar e bloqueado em uso; anéis de foco e de aliado.
- **Bateria completa do fim do dia:** `20261006-121646`: build sem avisos, 123/123 testes de unidade, 2 rodadas com 471/471.

## 13. Atualização de 12/10/2026 (login de verdade, L_Starter, painel de progresso)
- **Vol. 4 cap. 2:** telas de conta no jogo (login, mundo, personagens, criar, apagar) falando com o banco de
  desenvolvimento; falta entrar no mundo com o ticket.
- **Vol. 3 cap. 1 a 4:** primeiro mapa jogável, `L_Starter` (vila, rota, lago, floresta), de blocos.
- **Painel honesto:** `docs/progresso.md` (76 de 148 itens, 51 %).
- O anel de aliado saiu. Blocos 3 a 7, 9 a 11 e 13 a 26 do pedido de 12/10 não começaram (devlog).
- **Bateria completa do fim do dia:** `20261006-135953`: build sem avisos, 125/125 testes de unidade, 2 rodadas com 471/471.

## 14. Atualização de 13/10/2026 (entrar no mundo, salvar, abrir no login)
- **M5:** o caminho inteiro funciona contra o banco de desenvolvimento: login na abertura do jogo, "Jogar" com ticket,
  o servidor resgata no `PreLogin`, carrega, salva (criatura na hora; o resto a cada 60 s e ao sair) e encerra a sessão.
  Servidor de desenvolvimento se registra sozinho. Sessão lembrada no PC. Testes: 23 SQL novos, 11 verificações com
  servidor e cliente de verdade (`Tools/test/Run-OnlineSave.ps1`).
- **Falta no M5:** Edge Functions (as portas são funções do banco), correio e registros de baú salvos, digitar pelo
  controle, o servidor de produção (M10).
- **Defeito da sessão anterior corrigido:** o endereço do backend no `.ini` era lido cortado; o jogo nunca chegava ao
  banco (só as chamadas de fora chegavam).
- **Travado:** HUD e menus do canvas (a pasta `docs/UI/telas/` não está no PC).

- **Bloco 4 (13/10):** personagem novo sem criatura; escolha do inicial no professor (`Net.Action.ChooseStarter`),
  caixa de escolha, portão que pede criatura, vila como área segura, 12 espécies e 14 golpes novos nos dados.

- **Bloco 7, primeira parte (13/10):** loja de NPC (`Net.Action.ShopBuy` / `ShopSell`), o Mart do L_Starter.
- **Fim da sessão de 13/10:** 128 testes de unidade, bateria 471/471 duas vezes (`20261007-081636`), 58 testes SQL,
  11 verificações online. Não começados: blocos 5, 6 (falta `docs/UI/telas/`), 8 a 24.

## 15. Atualização de 14/10/2026 (login e salvar completos, portas e salas, conversas por dado)
- **Blocos 1 a 4 do pedido de 14/10:** A = golpe 1; formato de salvamento com versão; correio e baús salvos; uma sessão
  por conta no mesmo servidor; corpo que fica em combate; esqueci a senha; teclado na tela; portais (`APTPortal`);
  laboratório e casa com interior; rival como personagem; conversas geradas de CSV; loja em páginas.
- Testes: 129 de unidade, bateria 471/471 (`20261007-091401`), 64 SQL, 19 verificações online.

- **Bloco 5, primeira parte (14/10):** a barra de golpes com o orbe e a barra da equipe seguem a tela 2.1 do canvas
  (`PTUIStyle`, `TypeColors`). Fim da sessão: 130 de unidade, bateria 471/471 duas vezes (`20261007-093656`).

## 16. Atualização de 15/10/2026 (idioma e fontes)
- O jogo fala português (padrão) e inglês: 292 textos traduzidos em CSV por idioma, entregues ao motor em tempo de
  execução (`PTLocalization`); fontes do canvas importadas do Google Fonts (OFL). Testes: 131 de unidade, bateria
  471/471 (`20261007-105744`).

- **Bloco 3 (15/10):** XP e níveis (`PTProgression`, `trainer_xp.csv`, `GrantKillXp`, pílula e barra de XP).
  132 de unidade, bateria 471/471 (`20261007-111928`).

- **17/10:** HUD do canvas (minimapa, nome do lugar, botões de sistema, avisos, faixa de anúncio), missões e conquistas (primeira parte, com rastreador e salvamento), caixa de conversa no visual do canvas. Fim da sessão: 133 de unidade, bateria 492/492 duas vezes (`20261007-151326`). Não começados: 5 a 47.
  Fim da sessão: 132 de unidade, bateria 471/471 duas vezes (`20261007-113823`). Não começados: 5 a 30.

- **18/10:** correções dos testes do Evando (conversa fecha ao andar, barra da equipe recolhe), captura de uma chance só com mira no mouse, prédios de entrar a pé no L_Starter sem teleporte (ADR-028). Fim da sessão: 133 de unidade, bateria 492/492 duas vezes (`20261007-181616`). Não começados: 5 a 28 e 30 a 47.

- **19/10:** pacote de personagens medido e ligado ao treinador (masculino no corpo 1, feminina alta no corpo 2), só local; o saque fica como está. Fim da sessão: 133 de unidade, bateria 492/492 duas vezes (`20261007-194401`).

- **20/10:** HUD igual à tela 2.1 (6 golpes em arco, orbe com retrato e anel de vida e MP, XP ao lado do orbe, itens rápidos), barra da equipe com ícones, sprites locais das 15 espécies, treinador antigo como padrão (ADR-029). Fim da sessão: 133 de unidade, bateria 492/492 duas vezes (`20261007-210902`).

- **21/10 (fechamento da semana):** acabamento da HUD 2.1 (materiais de interface, ícones de traço, itens rápidos que funcionam, Baga Oran), guia de corpo base, resumo da semana em `docs/resumo-semana-2026-10-08.md`. 133 de unidade, bateria 492/492 duas vezes (`20261007-230642`).
