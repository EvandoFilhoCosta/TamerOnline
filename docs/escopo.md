# Escopo: o catálogo completo

Cópia do catálogo do Vol. 0, cap. 3 (`docs/serie/Tamer Online_Definitiva_Vol0_Escopo_Mestre.pdf`), como o cap. 1 pede.
**Este documento vive:** toda ideia nova entra aqui primeiro, com uma pergunta: ela depende de alguma fundação que
ainda não existe (Vol. 0 cap. 2, `roadmap.md`)? Se sim, a fundação sobe na fila. Se não, a ideia vai para a fase certa
e espera a vez dela. Ideias soltas e ainda não decididas ficam em `gdd/ideias-backlog.md`.

**Fases:** F = fundação (dia 1) · VS = Vertical Slice · E1 = Expansão 1 · E2 = Expansão 2 · LP = longo prazo.
**Onde:** V = volume, C = capítulo da série. **Status (02/10/2026):** ✅ pronto · 🔄 em andamento · ⏳ falta · ➡️ adiado
(marco). O detalhe capítulo por capítulo está em `status-geral.md`.

## 1. Treinador

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Corpos base menino e menina | Corpos sem roupa no esqueleto padrão; roupas por slot por cima | F | V1 C12 | ✅ (graybox) |
| Customização | Cabelo, pele, chapéu, camisa, calça, calçado, acessório, cores. Modesta: de cima, a silhueta pesa mais | VS | V1 C12 | 🔄 slots e tingimento; peças reais ➡️ M10 |
| Outfits de transformação | Trocam aparência e escala, nunca a cápsula | E1 | V1 C12 | 🔄 a camada existe |
| Roupa de mergulho | Item preso ao personagem, vestida ao entrar em zona subaquática | E1 | V3 C14 | 🔄 a camada de zona existe |
| Bike | Item; velocidade fixa; proibida em interiores e masmorras | VS | V2 C14 | ➡️ M9 |
| Montaria | Velocidade vinda da espécie | E1 | V2 C14 | ➡️ M9 |
| Modo loja | Banca parada no Trade Center; VIP fica enquanto você joga | VS | V3 C8 | ➡️ M8 |
| Nível do treinador | O único nível do jogo: poder dos criaturas, espécies, golpes, viagens | F | V2 C12 | ✅ curva e camadas |
| Morte do treinador | Renasce no último Centro de Criaturas; pequena perda de XP; sem perda de itens | VS | V1 C11 | 🔄 morte e respawn; Centro de Criaturas ➡️ M6 |

## 2. criaturas

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| HP e MP | Golpes custam MP e têm cooldown; MP regenera | F | V1 C11 | ✅ |
| Sem nível próprio | O poder vem do treinador, espécie, potencial, aprimoramento, itens, shiny | F | V2 C7/C12 | ✅ |
| Nível mínimo por espécie | Cada espécie exige um nível do treinador para ser solta | F | V2 C12 | ✅ |
| Golpes | Lista por espécie (evoluir traz golpes novos), nível mínimo por golpe, 6 equipados, TMs depois | F | V2 C12 | 🔄 listas por estágio; cadeado ➡️ M4 |
| barra da equipe de habilidades | Os 6 golpes no centro inferior, estilo Diablo | F/VS | V3 C13 | ✅ barra provisória |
| Evolução | Pedra + nível mínimo do treinador | VS | V2 C12 | ➡️ M4 |
| Mega evolução | Temporária ou definitiva: em aberto | E1 | V2 C15 | ➡️ E1 |
| Addons (skins) | Só visuais, por item, só espécies escolhidas | E1 | V2 C15 | ➡️ E1 (campo na ficha ✅) |
| Aprimoramento | Por status, com chance, item básico e perfeito, teto | E1 | V2 C15 | ➡️ E1 (camada ✅) |
| Potencial | Regular/Bom/Ótimo/Perfeito; sorteado na captura | F/VS | V2 C11 | 🔄 camada ✅; sorteio ➡️ M4 |
| Shiny | Pequena chance por área; mais forte e mais difícil de capturar | VS | V2 C9 | ➡️ M4 |
| Itens T1–T5 | Equipáveis: regeneração, defesa, MP | VS | V2 C12 | ➡️ M4 (campo ✅) |

## 3. Combate

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Tipos | Tabela completa de 18 tipos | F | V2 C7 | 🔄 tags ✅; tabela parcial ➡️ M4 |
| Status | Envenenado, queimado, paralisado, dormindo, confuso, congelado, lentidão, cegueira, dreno, altera-status | VS | V2 C7 | ➡️ M4 |
| Poções, revive, medicinas | Grupos de cooldown; revive com cooldown próprio, bloqueado em ranqueada | VS | V2 C7 | ➡️ M4 |
| Esquiva e precisão | Esquiva sempre contra a precisão do atacante | F | V1 C11 | ✅ |
| Restrições em batalha | Sem teleporte, loja premium, modo loja, logout ou montar "em batalha" | F | V1 C11 | 🔄 o estado existe; as regras entram com cada sistema |

## 4. Mundo e exploração

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Mapa próprio estilo Tibia | Grade, andares, hunts abertas, cavernas | VS | V3 C1–2 | ➡️ M7 (`gdd/mundo.md`) |
| 9 regiões, 1.025 espécies | Região Um primeiro; outras como expansões | LP | V0 C6 | ➡️ LP |
| Viagem entre regiões | Aeroporto ou trem; liberado por nível | E1 | V4 C5 | ➡️ E1 |
| Biomas | Gelo, fogo, floresta, água... cada um com sua tabela de spawn | VS | V2 C8 | 🔄 biomas de teste no L_Dev |
| Surf e Fly | Ligados à licença de história; VIP pronta e desligada | VS/E1 | V2 C14 | ➡️ M9 |
| Teleporte (linha do Criatura 063) | Para Centro de Criaturas visitados; bloqueado em batalha | E1 | V3 C14 | ➡️ E1 |
| Cut, Rock Smash, Headbutt, Dig | Capacidades de campo; obstáculos no mapa | VS/E1 | V3 C14 | ➡️ M7 |
| Pesca | Varas com níveis; pontos com tabelas | E1 | V3 C14 | ➡️ E1 |
| Áreas subaquáticas | Andando no fundo, com a roupa de mergulho | E1 | V3 C14 | ➡️ E1 |
| Portais | Entre setores, masmorras, Trade Center, área VIP | VS | V3 C14 | ➡️ M7 |
| Trade Center | Hub comercial com modo loja e portal da arena | VS | V3 C8 | ➡️ M8 |
| Canais | Cópias da região que só abrem quando ela lota | F/VS | V4 C5 | ➡️ M10 |
| Pisos e ilha VIP | criaturas de todas as regiões, quests e masmorras próprias | E2 | V4 C8 | ➡️ E2 |

## 5. Coleção, ovos e aprimoramento

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Bestiário | Visto/capturado por personagem; "dar dex" dá XP | VS | V2 C11 | ➡️ M4 |
| Ovos e incubadora | Níveis 1–6 com Essence; choca a partir do 3; nível 6 garante Perfeito | E1 | V2 C15 | ➡️ E1 |
| Essences e escaneamento | Ovinhos de tipo escaneados viram Essences | E1 | V2 C15 | ➡️ E1 |
| Box com criaturas aleatório | Recompensa de baú de quest; preso à conta | VS | V3 C9 | ➡️ M6 |
| Cartas de chefe (1–7 e Master) | Invocam um mini-chefe com drop melhor | E2 | V2 C9 | ➡️ E2 |
| Coleção de cartas com bônus | A camada "coleção" da F6 | E2 | V2 C15 | ➡️ E2 (camada ✅) |

## 6. Conteúdo PvE

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Quests e baús | Baú ao concluir; bag ou correio | VS | V3 C9 | 🔄 baú de teste uma vez por personagem |
| Tutorial | Cap. 1 com o Professor Arruda | VS | V3 C9 | ➡️ M6 |
| Hunts e masmorras | Hunt aberta e compartilhada; masmorra instanciada | VS | V3 C10 | ➡️ M7 |
| Masmorras de lendário | Lendários como chefes, não capturáveis | E1 | V3 C10 | ➡️ E1 |
| Ginásios, Liga, Mestre | Endgame de cada região; batalha contra treinador NPC | E1 | V3 C16 | ➡️ E1 |
| Chefe de área com tempo | O Gigante | VS | V2 C9 | ➡️ M9 |
| Mini-chefe por contagem | Após X abates; o Capitão Shadow é um deles | VS | V2 C9 | ➡️ M9 |
| Raid de Giant | Com ranking de dano | E1 | V2 C9 | ➡️ E1 |
| Hordas | Ondas com bênçãos | VS | V3 C10 | ➡️ M9 |
| Eventos | Agenda de eventos e spawns temporários | E1 | V3 C16 | ➡️ E1 |
| Conquistas | Escutam o barramento de eventos (F11) | E1 | V3 C16 | ➡️ E1 (barramento ✅) |

## 7. PvP

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Sem PvP em mundo aberto | Só duelo aceito, arena livre e ranqueada | F | V3 C15 | ✅ (hostilidade F9) |
| Duelo | Pedido e aceite; perde quem ficar sem criaturas de pé | E1 | V3 C15 | ➡️ E1 |
| Arena livre | Portal no Trade Center | E1 | V3 C15 | ➡️ E1 |
| Ranqueada com elos e temporadas | Fila, elos, reset por temporada | E2 | V3 C15 | ➡️ E2 |

## 8. Social e guilda

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Amigos | Lista estilo VIP do Tibia, entre mundos | VS | V3 C12 | ➡️ M8 |
| Grupo com dois modos | XP dividida e loot compartilhado | VS | V3 C12 | ➡️ M8 |
| Canais de chat | Local, sistema, vendas, global, todos os mundos, privado, grupo, guilda | VS | V3 C12 | ➡️ M8 |
| Ignorar e denúncia | Denúncia vai para a fila da staff | VS | V3 C12 · V4 C13 | ➡️ M8/M10 |
| Emotes e danças | Equipáveis | VS | V3 C12 | 🔄 emotes do treinador; das criaturas no S8 |
| Housing | Casa, móveis na grade, teto que some | VS | V3 C11 | ➡️ M8 |
| Notificação de drop | No chat de sistema, raros em destaque | VS | V3 C12 | ➡️ M4/M8 |
| Correio | Mensagens e itens entre jogadores; recompensas do sistema | VS | V3 C15 | ➡️ M3/M8 |
| Guilda | Cargos, baú, boss diário, ranking semanal | E1/E2 | V3 C15 | ➡️ E1/E2 |
| Ranking geral | Nível, Bestiário, riqueza, PvP | E1 | V3 C15 | ➡️ E1 |

## 9. Economia, itens e NPCs

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Carteira | Saldo em notas (só formatação de um número `int64`) | F | V3 C8 | ➡️ M3 |
| Itens trocáveis e presos | Vínculo ao personagem ou à conta | F | V3 C7 | ➡️ M3 |
| Inventário | Slots base + mochilas de 7 ou 20 | F/VS | V3 C7 | ➡️ M3 |
| Venda de drops | No Mark e no modo loja | VS | V3 C8 | ➡️ M6/M8 |
| Itens dropáveis e tabelas de drop | Planilha por espécie, logo depois do loop de combate | VS | V2 C10 | ➡️ M4 |
| Raridade de itens | Cinco faixas com cor | VS | V3 C7 | ➡️ M3 |
| Filtro de loot e auto-loot | Destacar e pegar sozinho | VS | V3 C12 | ➡️ M4/M8 |
| NPCs | Clara, Mark, comprador de criaturas, máquina do DP | VS | V3 C4–5 | 🔄 NPC de teste; ➡️ M6 |

## 10. Monetização e retenção (construída e desligada)

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| Diamantes | Moeda paga, por conta, em livro-razão | F (desl.) | V4 C8 | ➡️ M5 |
| VIP | XP extra, surf, fly, teleporte, pisos exclusivos | F (desl.) | V4 C8 | ➡️ M5 |
| Passe padrão e premium | Temporada de 30 dias | E1 (desl.) | V4 C8 | ➡️ E1 |
| Recompensa de 7 dias | Login diário | E1 | V4 C8 | ➡️ E1 |
| Loja premium | Abre em qualquer lugar, menos em batalha | F (desl.) | V4 C8 | ➡️ M5 |

**Aviso de design (Vol. 0 cap. 7):** aleatoriedade se conquista jogando; o que se compra é certeza (VIP, cosméticos,
conveniência). Nada de caixa aleatória paga.

## 11. Interface e técnico

| Sistema | Decisão | Fase | Onde | Status |
|---|---|---|---|---|
| HUD estilo Diablo | barra da equipe central, HP/MP do ativo, retratos da party, perfil | VS | V3 C13 | 🔄 barras e barra da equipe provisórias |
| Launcher | Verifica e baixa atualizações, notícias | VS | V4 C12 | ➡️ M10 |
| Login → mundo → personagem | Login automático opcional, 5 slots por mundo | F | V4 C2 | ➡️ M5 |
| Uma instância do jogo por vez | Trava no cliente + uma sessão por conta | F | V4 C12 | ➡️ M10 |
| Anti-cheat e anti-bot | Servidor que não confia, limites, padrões, denúncia | F | V4 C7 | 🔄 servidor autoritativo e rate limit |
| Staff: GOD, GM, Tutor, Help | Papéis na conta, comandos com log | F/VS | V4 C13 | 🔄 papéis e log; personagens de staff ➡️ M10 |
| Ferramentas de GM e de conteúdo | Comandos no jogo, painel web, editor de spawn, importação em massa | VS | V4 C13 | 🔄 comandos e importação por CSV |
| Regras de nome | Único por mundo, filtro, reserva após exclusão | VS | V4 C2 | ➡️ M5 |
| Importação em massa | Planilha → CSV → Data Assets, com validação | VS | V2 C4 | ✅ |
| Teclado/mouse e controle | Mais toque no celular | F | V1 C9 | ✅ |
