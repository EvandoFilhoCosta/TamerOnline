<div align="center">

<img src="docs/media/ui/01_login.jpg" alt="Tamer Online" width="820" />

# Tamer Online

**Protótipo de MMORPG 3D de criaturas na Unreal Engine 5 (C++): o mundo e a vida de servidor do Tibia, com câmera e combate no estilo Diablo 4.**

![Unreal Engine 5.8](https://img.shields.io/badge/Unreal_Engine-5.8-313131?logo=unrealengine&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-110k_linhas-00599C?logo=cplusplus&logoColor=white)
![Supabase](https://img.shields.io/badge/backend-Supabase-3ECF8E?logo=supabase&logoColor=white)
![Testes](https://img.shields.io/badge/testes_automatizados-210-2EA043)
![Status](https://img.shields.io/badge/status-portf%C3%B3lio_%C2%B7_n%C3%A3o_mantido-6E7681)
![Licença](https://img.shields.io/badge/licen%C3%A7a-MIT-blue)

</div>

> **English summary.** Tamer Online is an unfinished 3D creature-collecting MMORPG prototype built in Unreal Engine 5.8
> with C++ (about 110k lines across 7 modules), a dedicated server, the Gameplay Ability System, CommonUI and a
> Supabase backend (19 SQL migrations). It was vibe-coded as a learning project and is now open as a portfolio piece:
> code, design docs, 38 architecture decision records and a full UI pack (57 HTML screens, 124 icons) are free to
> use. **No third-party or franchise art is included**: the creatures seen in the test video were local placeholders
> and are not in this repository. The project was **not recompiled after the rename** (Unreal isn't installed on the
> author's machine right now), so expect small fixes before it builds.

---

## ⚠️ Antes de tudo (leia)

- **A Unreal Engine não está instalada no meu PC hoje.** Abri o código depois de renomear o projeto (o nome antigo era
  outro) e **não consegui compilar de novo**. Os 210 testes passavam na última versão, mas, depois da troca de nome,
  pode ser que algum `#include`, módulo ou `.ini` precise de ajuste. Se você compilar e achar algo, abra uma *issue*.
- **Os assets da Unreal (`Content/`) não estão aqui.** Mapas, Blueprints, Data Assets e materiais ficaram de fora:
  eles misturavam pacotes comprados, modelos provisórios e nomes de terceiros, e eu não tenho a Unreal para limpar
  arquivo por arquivo. Grande parte deles era **gerada por script** (pasta `Tools/unreal/`), então dá para recriar
  muita coisa rodando os scripts no editor (veja [Como rodar](#-como-rodar-localmente)).
- **Sobre as criaturas do vídeo:** alguns testes foram feitos com criaturas e, neles, usamos modelos de **Pokémon**
  como marcadores provisórios. **Não existe nenhum modelo, textura, som ou nome de Pokémon nos arquivos deste
  repositório**: todos os direitos dessas criaturas são da **Nintendo / The Pokémon Company / Game Freak**. O vídeo é
  **apenas demonstrativo** do sistema funcionando. No código e nos dados, as espécies viraram `Creature001`,
  `Creature004` etc. (e "Criatura 004" nos textos).
- **No vídeo, o nome do jogador aparece desfocado:** nos testes o jogo usava o nome do computador como nome do
  treinador, então ele foi borrado nas etiquetas e nos diálogos. A barra de tarefas do Windows também foi cortada.

---

## 🎥 Vídeo do teste

<div align="center">

<img src="docs/media/video/tamer-online-preview.gif" alt="Trecho do teste" width="720" />

**[▶ Assistir ao vídeo completo (1080p, 1min27)](docs/media/video/tamer-online-teste.mp4)** ·
[versão leve 720p](docs/media/video/tamer-online-teste-720p.mp4)

</div>

O vídeo mostra, em ordem: o laboratório com o diálogo do professor e o XP da primeira missão, a escolha de
dificuldade de uma masmorra, a Rota 1 de blocos com criaturas selvagens, combate com golpes e números de dano, a tela
de desmaio, a câmera em terceira pessoa (tecla **V**), e o teste da ilha (praia, mar até o quadril e **surf** montado
na criatura). Gravado em 28/10/2026, jogando no editor como cliente de um servidor dedicado.

---

## 🖼️ Imagens

### No jogo (quadros do vídeo, 28/10/2026)

| Laboratório e diálogo | Rota 1: missão e XP | Combate com golpe |
|---|---|---|
| ![](docs/media/screenshots/2026-10-28/01_laboratorio_dialogo.jpg) | ![](docs/media/screenshots/2026-10-28/03_rota1_xp.jpg) | ![](docs/media/screenshots/2026-10-28/04_combate_golpe.jpg) |
| **Masmorra: escolher dificuldade** | **Você desmaiou** | **Golpe de fogo na floresta** |
| ![](docs/media/screenshots/2026-10-28/02_masmorra_dificuldade.jpg) | ![](docs/media/screenshots/2026-10-28/05_desmaio.jpg) | ![](docs/media/screenshots/2026-10-28/06_golpe_de_fogo.jpg) |
| **Câmera em terceira pessoa** | **Ilha: o mar** | **Surf** |
| ![](docs/media/screenshots/2026-10-28/07_camera_terceira_pessoa.jpg) | ![](docs/media/screenshots/2026-10-28/10_ilha_mar.jpg) | ![](docs/media/screenshots/2026-10-28/11_surf.jpg) |

### Mapa de blocos `L_Starter` (só formas simples e materiais do projeto)

| De cima | A vila | O lago |
|---|---|---|
| ![](docs/media/screenshots/2026-10-12/starter_7_de_cima.png) | ![](docs/media/screenshots/2026-10-12/starter_1_vila.png) | ![](docs/media/screenshots/2026-10-12/starter_4_lago.png) |

### Testes de arte e iluminação (sem Lumen, Nanite ou Virtual Shadow Maps)

| Floresta | Neve nublada | Ilha escura |
|---|---|---|
| ![](docs/media/screenshots/2026-10-10/floresta_3_de_longe.png) | ![](docs/media/screenshots/2026-10-10/neve_3_de_longe.png) | ![](docs/media/screenshots/2026-10-10/fantasma_3_de_longe.png) |
| **Manhã** | **Meio-dia** | **Fim de tarde** |
| ![](docs/media/screenshots/2026-10-07/iluminacao/manha_floresta_epic.png) | ![](docs/media/screenshots/2026-10-07/iluminacao/meio_dia_floresta_epic.png) | ![](docs/media/screenshots/2026-10-07/iluminacao/fim_de_tarde_floresta_epic.png) |

> Os cenários dos testes de arte usam pacotes de terceiros que eu comprei e que **não** estão no repositório; os
> prints ficam só como registro do estudo de direção de arte.

---

## 🎨 Interface (UI)

Toda a interface foi desenhada antes de ser programada: são **57 telas em HTML/CSS** (`docs/UI/telas/`), feitas com
IA e revisadas uma por uma, que servem de especificação para os widgets em C++ (CommonUI). Cada tela abre direto no
navegador. O estilo aprovado foi o **"Modelo A"**: fundo azul-noite `#0b0f1a`, ciano `#4ee3ff`, dourado `#ffcf4a`,
painéis de vidro e as fontes **Teko**, **Barlow** e **JetBrains Mono** (licença OFL, em `Art/UI/Fonts/`).

| Login | Criar personagem | HUD em jogo |
|---|---|---|
| ![](docs/media/ui/01_login.jpg) | ![](docs/media/ui/02_charcreate.jpg) | ![](docs/media/ui/03_main.jpg) |
| **Interação, cursores e anéis** | **Dano, estados e drops** | **Captura** |
| ![](docs/media/ui/04_interact.jpg) | ![](docs/media/ui/05_combatfx.jpg) | ![](docs/media/ui/06_capture.jpg) |
| **Equipe e criatura** | **Golpes e melhorias** | **Mochila completa** |
| ![](docs/media/ui/07_team.jpg) | ![](docs/media/ui/08_skills.jpg) | ![](docs/media/ui/09_bagfull.jpg) |
| **Bestiário** | **Mapa** | **Missões** |
| ![](docs/media/ui/10_bestiary.jpg) | ![](docs/media/ui/11_map.jpg) | ![](docs/media/ui/12_quests.jpg) |
| **Loja (Mart)** | **Diálogo com NPC** | **Entrada de masmorra** |
| ![](docs/media/ui/13_mart.jpg) | ![](docs/media/ui/14_dialogue.jpg) | ![](docs/media/ui/15_dungeonentry.jpg) |
| **Guilda** | **Rankings** | **Passe de temporada** |
| ![](docs/media/ui/16_guild.jpg) | ![](docs/media/ui/17_rankings.jpg) | ![](docs/media/ui/18_pass.jpg) |
| **Conquistas** | **Brasões e facções** | **Ícones dos 18 tipos** |
| ![](docs/media/ui/19_achievements.jpg) | ![](docs/media/ui/20_crests.jpg) | ![](docs/media/ui/21_typeicons.jpg) |
| **Rodas (itens e emotes)** | **Perfil** | **Configurações** |
| ![](docs/media/ui/22_wheels.jpg) | ![](docs/media/ui/23_profile.jpg) | ![](docs/media/ui/24_settings.jpg) |

**O pacote de UI inclui:**

- `docs/UI/telas/`: as 57 telas (mais as versões descartadas em `descartadas/`), com o índice e o estado de cada
  uma em [`docs/UI/INDEX.md`](docs/UI/INDEX.md). As telas usam um leitor de template mínimo (`support.js`).
  Onde havia o desenho de uma criatura, agora aparece uma silhueta com "?".
- `docs/UI/icones/`: **124 ícones** em PNG e SVG: os 18 tipos, brasões de facção e patentes, peças do editor de brasão
  de guilda, moedas, 8 conjuntos de equipamento e cursores/anéis de chão.
- `docs/UI/buttons/` e `Art/UI/`: botões, ícones de linha e os "cubos" de crescimento gerados por script
  (`Tools/ui/make_*.py`, sem nenhuma biblioteca: o PNG é escrito à mão).
- Especificação: [`docs/gdd/ui.md`](docs/gdd/ui.md).

Na Unreal, a HUD é montada **em C++** (`Source/PTUI`, 134 arquivos): barra de golpes com anel de vida/energia,
minimapa, missões, avisos, chat, mochila em grade, tela de equipe, golpes, Bestiário, loja, login, criação de
personagem, rodas de emote e de itens rápidos, e controles de toque. Tudo com texto localizável (pt-BR e inglês).

---

## 💡 Como nasceu

Meu primeiro contato com programação foi aos 13 anos, montando servidor privado de Tibia. Sempre tive vontade de ver
aquele mundo de servidor (cidades, depósito, guildas, caçar com os amigos) num 3D moderno, e juntei isso com o que eu
mais curtia: colecionar e treinar criaturas, com uma câmera de cima e um combate mais rápido, no estilo Diablo 4.

Fiz tudo no estilo **vibe coding**, aprendendo na prática com o Claude Code: eu decidia o que queria, testava
jogando e o agente implementava seguindo regras bem rígidas (servidor como única verdade, tudo testado, uma decisão
por ADR). Foram cerca de um mês de trabalho (do fim de setembro ao fim de outubro de 2026) e mais de 400 commits. Como não vou levar o projeto adiante, preferi abrir
o código para quem quiser estudar ou continuar.

---

## ✅ O que funciona

Jogando no editor como cliente de um servidor dedicado (até 3 jogadores, com atraso de rede simulado):

- **Movimento e câmera:** teclado+mouse, controle e toque; câmera de cima e câmera em terceira pessoa (V); clicar
  para andar.
- **A criatura parceira:** soltar, recolher, mandar ficar, voltar e atacar; ela segue o treinador e repete o ataque
  básico sozinha. **O treinador nunca ataca**: quem luta é a criatura.
- **Combate:** 6 golpes na barra (alvo único, área, cone, linha e em si mesmo), tipos e tabela de efetividade,
  estados (queimadura, veneno, sono...), erro/esquiva, números de dano e efeitos de golpe em Niagara.
- **Selvagens com IA:** vagam, perseguem e desistem; variantes Líder, mini-chefe e Capitão Sombra; zonas seguras
  nas vilas.
- **Saque e captura:** janela de saque no corpo derrotado; captura com mira e três tipos de esfera, chance
  calculada no servidor e registrada.
- **Progressão:** XP e nível do treinador, pontos de melhoria de golpes, evolução por pedra, crescimento por cubos.
- **Itens:** mochila em grade com mochilas extras, depósito, itens rápidos, correio do sistema, loja de NPC
  (comprar e vender), carteira em `int64`.
- **Começo do jogo:** personagem novo sem criatura, o professor oferece três iniciais e só então o portão da vila abre.
- **Mundo:** casas com porta e interior (o telhado some ao entrar), NPCs que conversam, placas, baús de escolha,
  masmorra com dificuldades e controle direto da criatura, surf, montaria, voo e pesca.
- **Contas e save (Supabase):** login, mundos, personagens, criação com aparência, e tudo salvo (criaturas, itens,
  dinheiro, Bestiário e posição). O servidor do jogo fala com o banco por "portas" (funções SQL) e tickets de uso
  único; a chave mestra nunca fica no jogo.
- **Social:** chat (geral, mundo, grupo, guilda, privado), grupo com XP dividido, amigos, guildas, ranking e mercado
  (por comando no chat).
- **Idiomas:** português (padrão) e inglês, por String Tables.
- **Bateria de aceitação:** compila, roda os testes, sobe um servidor com bots jogando o cenário multiplayer duas
  vezes e mede desempenho (CSV + Unreal Insights).

O progresso detalhado, capítulo por capítulo, está em [`docs/progresso.md`](docs/progresso.md) e
[`docs/status-geral.md`](docs/status-geral.md) (cerca de **74 %** do plano da vertical slice).

## 🧩 O que ficou pela metade

- **Arte final:** o mundo era de blocos e cores; os testes de ilha usavam pacotes comprados (fora do repositório).
  As criaturas nunca ganharam modelos próprios.
- **Telas que existem no desenho, mas não no jogo:** guilda, correio, ranking e mercado têm banco e lógica, mas não
  têm tela (o mercado é por comando).
- **Remapear teclas**, ícones de botão por plataforma e vibração do controle (esperavam o menu de opções).
- **Relógio do servidor, temporadas e resets** (fundação F14) e **direitos/VIP** (F16).
- **Servidor Linux de verdade:** o alvo `TamerOnlineServer` só compila com a Unreal compilada do código-fonte; há
  scripts e um guia em [`docs/pipeline/server-linux.md`](docs/pipeline/server-linux.md), mas nunca rodou em produção.
- **Android/iOS:** o projeto nasceu pensando no celular e depois virou só PC (ADR-035).

## 🗺️ Roadmap (onde o projeto parou)

O plano era chegar a uma *vertical slice* com qualidade de portfólio, dividida em milestones. Detalhes em
[`docs/roadmap.md`](docs/roadmap.md).

| Milestone | O que existiria ao final | Onde parou |
|---|---|---|
| **M0** Oficina | Ferramentas, repositório, regras do agente, Claude Code no Unreal e no Blender | ✅ concluída |
| **M1** Fundação jogável | Projeto C++, câmera, controles nos 3 dispositivos, rede, GAS, combate base, staff, aparência, interação | ✅ concluída |
| **M2** A primeira criatura | Uma criatura de ponta a ponta: dados, parceira, golpes, selvagem | ✅ implementada (faltou a validação manual final) |
| **M3** Itens e contêineres | Modelo único de item, mochila, depósito, carteira de 64 bits, correio | ✅ implementada (faltou a validação manual final) |
| **M4** Combate e captura | Golpes com formas, estados, saque, captura, equipe, Bestiário, evolução | 🔄 quase toda |
| **M5** Contas e persistência | Conta → mundo → personagem, login, save no Supabase | 🔄 login e save prontos |
| **M6** A cidade inicial | Centro, loja, laboratório, iniciais, diálogos, primeira missão | 🔄 base pronta, sem acabamento |
| **M7** O mundo | Kit modular, região 1, masmorra, habilidades de campo | 🔄 mapa de blocos e ilhas de teste |
| **M8** Social e economia | Amigos, chat, grupo, correio, trocas, mercado, guildas | 🔄 lógica e banco; faltam telas |
| **M9** Fim da slice | Formas gigantes, mini-chefes, hordas, montaria, surf, voo | 🔄 montaria, surf e voo |
| **M10** Escala e plataformas | Servidor Linux, canais, fila, teste de carga, moderação | ⏳ só scripts e guia |

## 🔢 O projeto em números

| | |
|---|---|
| Código C++ | ≈110 mil linhas em 545 arquivos, 7 módulos |
| Testes automáticos | 210 testes de unidade + bateria multiplayer com bots |
| Scripts Python | ≈120 (editor da Unreal, Blender, geradores de ícones, testes) |
| Dados do jogo | 187 espécies, 41 golpes, 96 itens, tabelas de spawn e drops (CSV) |
| Banco de dados | 19 migrations SQL + 10 arquivos de teste do banco |
| Documentação | 40 documentos de design, 38 ADRs, devlog diário |
| Interface | 57 telas em HTML, 124 ícones (PNG + SVG), 3 fontes livres |
| Histórico | ≈1 mês, mais de 400 commits no repositório original (privado) |

## 🐞 Bugs conhecidos

Do último teste manual completo (18/10/2026, relatório em
[`docs/relato-testes-tameronline-2026-10-18.md`](docs/relato-testes-tameronline-2026-10-18.md)). Alguns podem ter
sido corrigidos nos dias seguintes; o [`devlog`](docs/devlog.md) conta o que mudou.

| # | Bug |
|---|---|
| F01 | Baús de escolha reaparecem fechados ao voltar (o prêmio é único, mas o visual volta). |
| F02 | O terceiro golpe se desequipa depois de fechar e reabrir o jogo. |
| F03 | A criatura do rival recupera a vida toda quando ele troca de criatura. |
| F04 | Recolher a criatura apaga queimadura e veneno. |
| F05 | Na primeira abertura da mochila pequena aparece um item gigante. |
| F06/F07 | Esferas especiais não vão para o atalho arrastando e não têm "usar" pela mochila. |
| F08 | Poções sem intervalo: cliques rápidos usam várias seguidas. |
| F09 | O chat não filtra os canais (o geral aparece em Mundo e Grupo). |
| F10 | O chefe da masmorra às vezes foge para longe e a masmorra não termina. |
| F11 | A criatura fica rígida (sem animar as pernas) quando ataca andando. |
| F12 | Editar os golpes de uma criatura recolhida não funciona direito. |
| F13/F14 | A criação de personagem pode travar depois de apagar personagens ou tentar um nome repetido. |
| F15 | A masmorra leva só quem falou com o NPC, não o grupo inteiro. |
| — | Emotes: "Pose" e "Relaxar" tocam a mesma animação; "Rir", "Celular" e "Mochila" não tocam. |
| — | Roupas: a cor dos óculos muda a jaqueta; o cabelo atravessa gorro e chapéu. |

A lista do que ainda precisava de teste manual está em [`docs/testes-pendentes.md`](docs/testes-pendentes.md).

---

## 🏗️ Stack e arquitetura

**Unreal Engine 5.8** · **C++** (≈110 mil linhas, 545 arquivos) · servidor dedicado · Gameplay Ability System ·
CommonUI · Enhanced Input · StateTree · Niagara · Gauntlet · **Supabase** (Postgres, RLS, Edge Functions) ·
Python (≈120 scripts de editor, Blender e ferramentas) · Blender.

```mermaid
graph TD
    subgraph Cliente e servidor Unreal
        TO["TamerOnline<br/><i>módulo primário, fino</i>"]
        Core["PTCore<br/><i>tipos, tags, regras de RPC, renderização</i>"]
        Gameplay["PTGameplay<br/><i>framework, GAS, criaturas, combate,<br/>itens, missões, masmorras, social</i>"]
        UI["PTUI<br/><i>HUD e telas em C++ (CommonUI)</i>"]
        Online["PTOnline<br/><i>contas, login, save</i>"]
        Editor["PTEditor<br/><i>validadores e testes de conteúdo</i>"]
        Test["PTTest<br/><i>bots da bateria (Gauntlet)</i>"]
    end
    DB[("Supabase<br/>Postgres + RLS<br/>19 migrations")]
    Data["Tools/unreal/data/*.csv<br/><i>espécies, golpes, itens, drops, spawns</i>"]

    Gameplay --> Core
    UI --> Gameplay
    Online --> Core
    Editor --> Gameplay
    Test --> Gameplay
    Online -- "REST + tickets" --> DB
    Data -- "scripts Python geram os Data Assets" --> Gameplay
```

| Sistema | Como funciona |
|---|---|
| **Servidor é a única verdade** | Toda ação do jogador é um `Server, Reliable` RPC no `APTPlayerController`, com uma tag `Net.Action.*`, validação (distância, estado, recarga, dono) e limite por jogador configurado em `DefaultGame.ini` ([ADR-003](docs/decisions/ADR-003-rpc-validation-rate-limit.md)). |
| **GAS** | O ASC do treinador fica no `APTPlayerState` (Mixed); cada criatura tem o seu. Todo efeito deriva de `UPTGameplayEffect` e escolhe uma camada numa ordem fixa ([ADR-004](docs/decisions/ADR-004-gas-placement.md), [ADR-005](docs/decisions/ADR-005-attribute-layer-order.md)). |
| **Combate** | Dano só por `UPTGE_Damage`; quem fere quem só por `UPTHostility`; consequências só em `PTCombat::ResolveAttack` ([ADR-006](docs/decisions/ADR-006-combat-pipeline.md)). |
| **Dados, não código** | Espécies, golpes, itens, drops, diálogos e spawns são CSVs que scripts transformam em Data Assets. O C++ é genérico (`Creature`, `Species`, `Move`) e nunca cita uma espécie. |
| **Rede** | Jogadores a 30 Hz, criaturas a 10 Hz; arrays com `FFastArraySerializer`; mochila e depósito `COND_OwnerOnly`; relevância medida pelo corpo, não pela câmera ([ADR-010](docs/decisions/ADR-010-relevancy-from-body.md)). |
| **Renderização** | Sem Nanite, Lumen, VSM ou ray tracing; presets de qualidade por plataforma ([ADR-001](docs/decisions/ADR-001-renderizacao.md)). |
| **Backend** | Conta → mundo → personagem; o servidor do jogo usa tickets de uso único e funções SQL ("portas"); RLS em toda tabela; a `service_role` vive só no Supabase ([ADR-026](docs/decisions/ADR-026-m5-accounts-and-tables.md)). |

### Estrutura do repositório

```
TamerOnline.uproject
CLAUDE.md            regras e convenções do projeto (era o "manual" do agente)
Source/              7 módulos C++ (TamerOnline, PTCore, PTGameplay, PTUI, PTOnline, PTEditor, PTTest)
Config/              .ini: qualidade, rede, regras de RPC, configurações de jogo
Content/Localization String Tables (pt-BR e inglês) em CSV
Tools/unreal/        scripts Python do editor que CRIAM os assets (idempotentes) + data/*.csv
Tools/blender/       scripts do Blender (exportação, LODs, redução de malhas)
Tools/ui/            geradores de ícones (PNG escrito à mão)
Tools/dev, Tools/test  servidor de desenvolvimento, empacotamento e bateria de aceitação
Backend/supabase/    migrations SQL e testes do banco
Art/UI, Art/graybox  fontes (OFL), ícones e o corpo cinza do treinador (FBX)
docs/                GDD (40 documentos), 38 ADRs, roadmap, orçamentos, devlog, pipeline, UI e mídia
```

Documentos para começar: [roadmap](docs/roadmap.md) · [escopo](docs/escopo.md) · [orçamentos](docs/budgets.md) ·
[combate](docs/gdd/combate.md) · [criaturas](docs/gdd/criaturas.md) · [rede](docs/gdd/rede.md) ·
[contas](docs/gdd/contas.md) · [UI](docs/gdd/ui.md) · [arte](docs/gdd/arte.md) · [devlog](docs/devlog.md).

---

## 🚀 Como rodar localmente

> Não testei estes passos depois de abrir o código (a Unreal não está instalada aqui). É o caminho que eu seguiria.

**Pré-requisitos:** Windows, **Unreal Engine 5.8** (Launcher), Visual Studio 2022 com C++ para jogos, Python 3 e,
para o online, uma conta no Supabase.

1. **Clonar** e gerar os arquivos do Visual Studio (botão direito no `TamerOnline.uproject` → *Generate Visual Studio
   project files*).
2. **Compilar** o editor:
   ```
   "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" TamerOnlineEditor Win64 Development -Project="<caminho>\TamerOnline.uproject" -WaitMutex
   ```
3. **Recriar os assets.** Abra o editor e rode os scripts de `Tools/unreal/` pela ordem das milestones (no console
   do editor: `py "<caminho do script>"`), começando por `m1_create_input_assets.py`, `m1_gas_assets.py`,
   `m1_combat_assets.py`, `m1_appearance_assets.py`, `m1_build_dev_map.py`, depois `m2s2_creature_data.py` (lê os
   CSVs de `Tools/unreal/data/`) e assim por diante. Cada script é idempotente: rodar de novo reconfigura em vez de
   duplicar. O mapa de blocos é `m7_starter_map.py`.
   - Você vai precisar do conteúdo do template *Third Person* da Unreal (o mannequin), que não está aqui.
   - Criaturas não têm modelo: sem um modelo seu, elas aparecem como formas simples.
4. **Testes:**
   ```
   "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<caminho>\TamerOnline.uproject" -ExecCmds="Automation RunTests StartsWith:PT." -unattended -nullrhi -testexit="Automation Test Queue Empty"
   ```
5. **Multiplayer no editor:** Play → *Net Mode: Play As Client*, 2 ou 3 jogadores.
6. **Online (opcional):** crie um projeto no Supabase, aplique as migrations de `Backend/supabase/migrations/` em
   ordem e coloque a URL e a chave **publicável** em `Config/DefaultGame.ini`, seção
   `[/Script/PTOnline.PTOnlineSettings]` (`ProjectUrl` e `PublishableKey`). Sem isso o jogo roda com tudo em memória.
   Os testes do banco estão em `Backend/supabase/tests/`.

Controles principais (teclado e mouse): **WASD** ou clique para andar, **Espaço** soltar/recolher a criatura,
**1–6** golpes da criatura, **Q** esfera de captura, **E** interagir, **B** mochila, **P** Bestiário, **M** mapa,
**V** trocar câmera, **X** controlar a criatura, **Enter** chat, **Esc** menu. Também funciona com controle e toque. A lista completa está em
[`docs/gdd/controles.md`](docs/gdd/controles.md).

---

## 📚 O que aprendi

1. **Multiplayer autoritativo na Unreal:** replicação, RPCs validados com limite por jogador, relevância de rede e
   como testar com 3 clientes e atraso simulado.
2. **Gameplay Ability System** de verdade: onde colocar o ASC, conjuntos de atributos por tipo de corpo, ordem das
   camadas de efeitos e GameplayCues.
3. **Arquitetura orientada a dados:** o C++ não conhece nenhuma espécie; CSV → script Python → Data Asset, com IDs
   estáveis para sempre.
4. **Backend seguro para jogo:** Supabase com RLS, funções SQL como "portas" e tickets de uso único, sem nenhuma chave
   mestra no cliente nem no servidor do jogo.
5. **Trabalhar com agentes de IA num projeto grande:** regras escritas (CLAUDE.md), decisões em ADR, testes
   automáticos como rede de segurança e uma bateria que roda bots antes de cada entrega.

---

## 📌 Status

**Protótipo encerrado, aberto como portfólio.** Não está no ar e não recebe atualizações. O banco de
desenvolvimento não é público: para jogar online é preciso subir o seu próprio Supabase.

## ⚖️ Licença e avisos

- O **código, os scripts, a documentação e o pacote de UI** deste repositório estão sob a licença **MIT**
  ([LICENSE](LICENSE)): use, estude, modifique e continue à vontade.
- As fontes em `Art/UI/Fonts/` (Teko, Barlow, JetBrains Mono) têm licença própria: **SIL Open Font License 1.1**.
- **Projeto de fã, sem nenhuma afiliação** com Nintendo, Game Freak, The Pokémon Company ou CipSoft. Pokémon e Tibia são
  marcas dos seus donos. Nenhum asset dessas marcas, nem de pacotes comprados, está neste repositório.
- O conteúdo da Epic (mannequin, templates) é usado sob a EULA da Unreal Engine e não é distribuído aqui.

## 🤝 Contato

Feito por **Evando Filho Costa**: [LinkedIn](https://www.linkedin.com/in/evandofilhocosta) ·
[GitHub](https://github.com/EvandoFilhoCosta).
Achou um bug ou quer continuar o projeto? Abra uma *issue* ou um *pull request*.
