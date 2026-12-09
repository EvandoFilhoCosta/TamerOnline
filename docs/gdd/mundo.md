# Mundo aberto: como vamos construir (proposta para o dia de design)

**Atualização de 05/10/2026:** o Evando decidiu que o mundo será **estilizado**, para combinar com as criaturas
(rascunho em `docs/gdd/arte-estilizado.md`, ADR-022 proposta; teste local `L_ArtTest_Stylized`). Onde este documento
fala em texturas fotográficas com "passe de estilo", leia texturas estilizadas. O resto do pipeline não muda.

**Estado:** proposta, **nada decidido**. Escrito em 2026-10-03 (bloco 10 da noite) para o Evando decidir no dia de
design. Fontes: Vol. 3 cap. 1–3 e 14, Vol. 4 cap. 5, `docs/budgets.md`, `docs/gdd/arte.md`. Em português porque é um
documento de decisão; quando as decisões forem tomadas, vira especificação (e um ADR por decisão).

O mundo só entra de verdade no **M7** (kit modular, região 1, andares, Cut/Rock Smash/Headbutt, primeira masmorra).
Até lá o `L_Dev` continua sendo o mapa de teste. Este documento serve para você **começar a modelar antes**, sabendo o
que vale a pena fazer.

## 0. Resumo em uma tela

| Assunto | Proposta | Quem faz |
|---|---|---|
| Primeiro passo | Blockout da região 1 na Unreal com caixas na grade de 2 m | Claude (script) + você andando no mapa |
| Chão das rotas | Landscape com 4 camadas (grama, terra, rocha, areia) e mistura por inclinação; neve só no bioma de neve | Claude (material) + você (pintura) |
| Chão das cidades e masmorras | Peças modulares na grade (não Landscape) | você (Blender) |
| Texturas | Tileable 1024² para o terreno, trim sheets 2048² para o kit | você, ou fontes CC0 |
| Construções | Kit modular na grade de 2 m, andar de 4 m; prédios únicos por cima do kit | você (Blender) |
| Natureza | 3–4 árvores, arbustos, 5 rochas e tufos por bioma | você (Blender), ou fontes CC0 no começo |
| Espalhar vegetação | PCG no editor (árvores, rochas, arbustos) + grama do Landscape (tufos) | Claude |
| Vento | No material (World Position Offset), desligado por distância e no preset baixo | Claude |
| Estradas | Spline do Landscape nas rotas; chão modular nas cidades | Claude + você |
| Árvore de Cabeçada | Um interativo com tabela de spawn, colocado à mão | Claude |
| Carregamento | World Partition por região, raio curto, HLOD; servidor com streaming próprio | Claude |

**As decisões que eu preciso de você estão no §13.**

## 1. Blockout na Unreal primeiro
- **O que é:** a região inteira feita de caixas cinzas, na grade, **antes** de qualquer arte. Ruas, quarteirões,
  rotas, desníveis, onde ficam o Centro, a loja e o ginásio, onde nascem os selvagens.
- **Por que primeiro:** o tamanho certo de uma rua, de uma praça e de uma rota só aparece **andando com a câmera do
  jogo**. Descobrir que a cidade é grande demais depois de modelar 40 peças custa semanas; com caixas custa uma tarde.
- **Como:** um script em `Tools/unreal/` (como o `m2b8_biomes.py`) monta o blockout a partir de uma descrição simples.
  Você anda, pede mudanças, eu regenero. As caixas já usam a grade do §4, então a arte final encaixa no mesmo lugar.
- **O que medir no blockout:** tempo a pé entre os pontos (o treinador anda a 6 m/s: atravessar a cidade inicial deve
  levar uns 20–30 s), quantas criaturas cabem na tela numa rota, se o treinador some atrás de prédios.
- **Pronto quando:** dá para fazer o caminho Centro → loja → saída → rota → clareira dos selvagens sem se perder e sem
  achar chato.

## 2. O terreno: Landscape com material em camadas
O livro (Vol. 3 cap. 1.3) separa dois tipos de chão:
- **Cidades, interiores e tudo que tem andares:** chão **modular** (peças de 2 m). É o que permite escada, andar de
  cima, teto que some e o minimapa por andar.
- **Rotas e natureza:** **Landscape**, com no máximo 3–4 camadas de pintura.

**O material do Landscape (proposta):**
- **Camadas:** grama, terra, rocha e areia. **Neve** entra só no Landscape do bioma de neve (no lugar da areia). Cada
  Landscape usa no máximo 4; os biomas trocam quais são.
  - Por quê: cada camada a mais custa amostras de textura em todos os pixels do chão, e o celular é o limite. O número
    exato que o celular aguenta por componente eu **confiro no código da engine e meço** antes de fechar (regra da
    casa: verificar antes de adotar).
- **Mistura por inclinação:** a rocha aparece sozinha onde o terreno é íngreme (o material lê a inclinação), sem você
  pintar barranco por barranco. Você pinta só grama, terra e areia.
- **Mistura por altura** (o "height blend": a terra aparece primeiro nos vãos da grama) no PC Médio para cima; no
  celular, mistura simples.
- **Sem repetição visível:** uma variação de cor grande e suave por cima (uma textura de ruído de baixa resolução) e,
  no PC, a textura amostrada em duas escalas. Vista de cima, a repetição do tile é o defeito mais comum.
- **Proibido aqui (ADR-001):** Nanite, Lumen, Virtual Shadow Maps, lightmaps, e o terreno de malha novo da 5.8 (o livro
  o deixa fora do Slice por ser experimental).
- **Tamanho:** rotas pequenas. A câmera de cima mostra pouco chão de cada vez (uns 15 m de largura a 1080p, pela
  conta do `arte.md` §9); uma rota de 200 × 100 m já é grande.

## 3. Texturas tileable
- **Terreno:** uma textura de cor + normal por camada, **1024²**, tileable, no estilo do `arte.md` (tons quentes
  dessaturados; nada fotorrealista cru). Densidade do `arte.md` §9: 256 px/m no PC, 128 px/m no celular.
- **Kit modular:** **trim sheets** 2048² e atlas compartilhados. Duas ou três texturas cobrem todas as construções de
  uma região (Vol. 3 cap. 1.2): um material, muitas peças, poucos draw calls.
- **Formato:** TGA ou PNG na pasta `Art/` (LFS); máscaras como TGA (regra do projeto para máscaras).
- **De onde vêm:** você pinta ou gera, ou usamos CC0 no começo (§12) e trocamos depois. Textura fotográfica precisa de
  um passe de estilo (menos contraste, menos ruído) para casar com as criaturas.

## 4. Kits modulares na grade (você, no Blender)
**A grade (Vol. 3 cap. 1.1):** peças em múltiplos de **2 m** (200 uu), props encaixando em **1 m**, um andar =
**4 m**. Pivô no **canto** da grade. Isso é o "quadradinho" do Tibia em 3D, e conversa com a IA (250 uu de diferença
de altura já é outro andar).

**Kit de cidade:**
- chão: calçada, rua, praça, grama de canteiro; bordas, cantos e transições;
- paredes de casa: lisa, com porta, com janela; cantos; rodapé;
- telhados **sempre separados** da casa (têm que sumir quando o treinador entra);
- escadas e rampas; muros, cercas, portões; pontes.

**Kit de masmorra / caverna:**
- chão de pedra, paredes de caverna (reta, canto de dentro, canto de fora), pilares;
- penhascos modulares, beiradas, buracos e alçapões, escadas de pedra;
- cristais emissivos (são a "luz" da caverna: `arte.md` §5 e Vol. 3 cap. 3).

**Regras de cada peça:**
- 100–1.500 triângulos (`budgets.md` §3); colisão simples (caixas); bisel nas arestas (pega a luz de cima);
- LOD1 ≈ 50 %; o material vem do trim sheet da região;
- nome no padrão e export em lote por script (`Tools/blender/`), com um validador: pivô no canto, tamanho múltiplo de
  2 m, sem peça fora da grade (o erro clássico do livro).

**Na Unreal:** uma casa é montada **uma vez** e salva como **Packed Level Actor**: a casa repetida vira malhas
instanciadas, com muito menos draw calls.

## 5. Construções únicas
- **Centro de Criaturas, ginásio, loja** (e, depois, banco/depot e a casa do jogador): o corpo é feito do **kit**, e o que
  as torna reconhecíveis são **peças-herói** próprias: a fachada, a placa, o telhado de cor única, o balcão.
- **Regra de leitura (`arte.md` §2):** vista de cima, cada uma tem uma silhueta e uma cor de telhado que não se
  repete. O jogador acha o Centro pelo telhado, não pela placa.
- **Orçamento:** casa inteira 5.000–15.000 triângulos; a peça-herói pode ter textura própria (até 512 px/m).
- **Interior:** no mesmo mapa, com o telhado que some (Vol. 3 cap. 2.2), não um nível separado.
- Os nomes e marcas dos jogos originais só entram em dados e texto, como hoje; os modelos são nossos.

## 6. Conjuntos de natureza por bioma
- **Por bioma (Vol. 3 cap. 1.2):** 3–4 árvores, 2 arbustos, flores, tufos de grama, 5 rochas (de pequena a
  penhasco), troncos caídos.
- **Biomas do Slice:** floresta/campo (a rota inicial) e caverna. Praia, neve e vulcão ficam para depois; a faixa de
  biomas de teste do `L_Dev` já mostra a paleta de cada um.
- **Árvore para câmera de cima:** copa de volume simples (poucos cartões de folha ou uma malha fechada estilizada),
  tronco curto. Vista de cima a copa é quase tudo o que aparece; folha por folha é triângulo jogado fora.
  - Orçamento sugerido: árvore 800–2.500 triângulos no LOD0, LOD1 a 50 %, último LOD um cartão; rocha 50–800.
- **Cor de vértice** para variação e para o vento (§8): pintada no Blender, custa zero no celular.

## 7. PCG para espalhar vegetação
- **O plugin** (Procedural Content Generation) na 5.8 é versão 1.0, fora de beta (conferi no `.uplugin`). Ainda não
  está habilitado no projeto; entra só para o editor de mundo.
- **Regras, não pintura à mão:** "árvores na camada de grama, longe de estrada e de construção, mais densas longe da
  cidade; rochas onde é íngreme; flores perto de água". Mudou a estrada? Regenera.
- **Gerado no editor, não em jogo:** o resultado fica salvo no mapa como malhas instanciadas. O servidor e o celular
  **não rodam PCG**.
- **O que tem colisão existe no servidor:** árvores e rochas grandes (bloqueiam caminho e navmesh). **Grama e flores
  não**: são só do cliente.
- **Tufos de grama:** pela **grama do Landscape** (Landscape Grass), que nasce só no cliente, perto da câmera, e tem
  controle de qualidade pronto (`grass.CullDistanceScale`, de escalabilidade). É a forma de "a grama do celular ter
  menos tufos que a do PC" (Vol. 3 cap. 1.3) sem código nosso.
- **Árvores e arbustos por preset:** `foliage.DensityScale` (de escalabilidade; cada tipo de folhagem precisa
  aceitar). Só para o que **não** tem colisão; árvore que bloqueia caminho não pode sumir num preset.
- Os valores entram no `DefaultScalability.ini`, em todos os níveis (regra do ADR-001).

## 8. Vento no material
- **Como:** World Position Offset no material das folhas e da grama, com a cor de vértice dizendo o quanto cada
  ponto balança (tronco 0, ponta do galho 1). Nada de osso nem animação.
- **Custo:** barato por vértice, mas impede algumas otimizações e custa na sombra. Por isso:
  - **desligado por distância** (a propriedade da malha que desliga o WPO longe da câmera);
  - **desligado no Celular Baixo** (um parâmetro do material trocado por preset);
  - a árvore de Cabeçada usa o **mesmo** parâmetro para "balançar forte" por um instante (§10).
- A força e a direção do vento ficam num Material Parameter Collection: um número muda o mundo todo.

## 9. Estradas por spline
- **Nas rotas (Landscape):** Landscape Splines. A spline achata o terreno, pinta a camada de terra por baixo e, se
  quiser, estende uma malha (calçamento de pedra, cerca ao lado). Mexeu num ponto, a estrada inteira acompanha.
- **Nas cidades:** chão modular do kit; nada de spline.
- **Rios:** a mesma ideia, com um plano de água de material estilizado (Vol. 3 cap. 1.2, "planos com material de água").
- **O PCG lê a spline:** "não plante árvore a menos de 3 m da estrada".

## 10. A árvore de Cabeçada
Vol. 3 cap. 14.1: *"a árvore balança e pode soltar selvagens em volta, com prioridade para quem bateu; cooldown por
árvore."* Encaixa no que já existe:
- **É um interativo:** `UPTInteractableComponent` num ator de árvore (contorno amarelo ao alcance, ADR-020), pedido por
  `Net.Action.Interact`. Nada de sistema novo de alvo.
- **O servidor valida:** distância, se a equipe tem uma criatura com a **capacidade de campo** Headbutt (um campo novo
  no dado da espécie, Vol. 2 cap. 4), e o cooldown **daquela** árvore.
- **A tabela de spawn é dado:** a árvore aponta para uma `UPTSpawnTable` (o mesmo asset das zonas de spawn). O
  servidor sorteia (e loga, como toda aleatoriedade que importa): nada, um item, ou 1–2 selvagens em volta, com
  prioridade de combate para quem bateu.
- **Em rede:** dormente; acorda só quando balança (um contador replicado → todos veem o balanço; ou um GameplayCue).
- **Visual:** o balanço é o vento do §8 no máximo por ~1 s, mais folhas caindo (Niagara, M4).
- **Colocada à mão**, não pelo PCG: precisa ser um ator. Usa a mesma malha das árvores comuns, e o jogador a
  reconhece pelo contorno ao chegar perto.
- **Cut e Rock Smash** são o mesmo sistema com outro resultado (o obstáculo some para todos e volta em ~1 min).

## 11. World Partition e o servidor
- **No cliente:** World Partition por **região**, com raio de carregamento curto (a câmera de cima vê pouco) e HLOD
  para o que está longe (Vol. 3 cap. 1.3). No celular, raio ainda menor por device profile.
- **O que é uma região:** no Vol. 4 cap. 5, **uma região = um mapa** (cidade inicial + rota + floresta; a segunda
  cidade é outra região), e cada **canal** é um processo de servidor daquela região, aberto conforme a lotação (60
  jogadores por canal para começar). O mundo aberto **não é um mapa só**: é uma malha de regiões ligadas por viagem
  (a troca de região é uma troca de servidor).
- **No servidor dedicado**, o World Partition tem duas formas (conferi no código da engine,
  `wp.Runtime.EnableServerStreaming`):
  - **desligado (o padrão):** o servidor carrega **o mapa inteiro** da região. Simples e sem surpresas: IA e navmesh
    sempre existem. Custa memória e o tempo de subir o processo.
  - **ligado:** o servidor só carrega as células perto de algum jogador. Economiza memória em região grande, mas a IA
    e os selvagens de uma célula descarregada **deixam de existir**, e tudo que guarda estado (baú, árvore de
    Cabeçada, zona de spawn) precisa saber sobreviver a isso. Só muda ao iniciar o processo, não em jogo.
  - **Proposta:** começar **desligado** com regiões pequenas, e pôr as **zonas de spawn para dormir** sem jogador por
    perto (o Vol. 4 já pede isso para o M4). Ligar o streaming do servidor só se a medição de memória mandar.
- **Navmesh:** estática por região, construída no editor (como hoje no `L_Dev`, com `BuildNavigationNow`). Como ela
  se divide e carrega com o World Partition eu confiro no código da engine quando formos montar a região (não
  verifiquei ainda).
- **Relevância de rede (ADR-010)** continua igual: o que cada jogador recebe depende do corpo dele, não das células.
- **Fluxo de trabalho:** World Partition usa One File Per Actor (cada ator do mapa é um arquivo). Bom para o Git e
  para o MCP mexer em pedaços; ruim se alguém apagar pasta na mão.
- **Sem Server target ainda** (precisa da engine compilada do código-fonte, M10): até lá a medição é em PIE com
  servidor dedicado, como a bateria faz.

## 12. Orçamentos de celular e fontes gratuitas
**Orçamentos (`budgets.md`), o que o mundo não pode estourar:**

| | Celular | PC |
|---|---|---|
| Draw calls na tela | ~500 | ~1.500 |
| Triângulos visíveis | ~400 mil | ~2 milhões |
| Peça do kit | 100–1.500 tri | igual |
| Casa inteira | 5.000–15.000 tri | igual |
| Prop pequeno | 50–800 tri, sem sombra | igual |
| Densidade de textura | 128 px/m | 256 px/m |
| Luzes locais | nenhuma no Celular Baixo (emissivo + brilho falso) | até 4–8 |
| Sombras | sombra-bolha no Celular Baixo | 1–2 cascatas |

- O que mais pesa num mundo aberto no celular: **draw calls** (resolvido com instâncias, Packed Level Actors e
  atlas), **transparência empilhada** (folhas e grama: usar recorte, não translucidez) e **memória de textura**.
- **Cena de benchmark** (Vol. 3 cap. 1): o ponto mais cheio da cidade, com a câmera num trajeto fixo, medido toda
  semana. É a regra 8 aplicada ao mundo.

**Fontes gratuitas e licenças:**

| Fonte | O que tem | Licença | Cuidado |
|---|---|---|---|
| **Poly Haven** | texturas tileable, HDRIs, alguns modelos | CC0 (domínio público) | Fotorrealista: precisa do passe de estilo |
| **Kenney** | kits low-poly (cidade, natureza, masmorra), UI, ícones | CC0 | Estilo próprio, mais simples que o nosso: ótimo para **blockout** e provisórios |
| **Quaternius** | kits low-poly de natureza e construções | CC0 | Idem |
| **ambientCG** | texturas PBR tileable | CC0 | Idem ao Poly Haven |
| **Fab** (Epic) | de tudo; parte gratuita | **Varia por item**: ler a licença de cada um | Em geral pode usar no jogo e **não pode redistribuir os arquivos**; itens "UE-Only" só valem na Unreal |

- **Regra para tudo que vier de fora:** anotar a origem e a licença em `docs/pipeline/external-art.md` no mesmo commit
  em que o asset entra. CC0 pode ficar no repositório. Item do Fab: só se a licença permitir e enquanto o repositório
  for **privado**; se um dia abrir o repositório, esses saem.
- **Pacotes de conteúdo** mexem em `Config/` e no `.uproject`: auditar depois de instalar (já é regra nossa).
- Nada de modelos de jogos comerciais no repositório (o que vale para os provisórios das criaturas vale aqui).

## 13. Decisões para o dia de design
1. **Tamanho da região 1.** Proposta: cidade inicial (~120 × 120 m) + uma rota (~200 × 100 m) + uma clareira/floresta
   + a entrada de uma caverna. Confirmar no blockout.
2. **Chão das rotas: Landscape ou modular?** Proposta: Landscape nas rotas, modular nas cidades e masmorras (o livro).
   A alternativa "tudo modular" é mais Tibia e mais simples no celular, mas dá rotas com cara de tabuleiro.
3. **Quantas camadas no Landscape.** Proposta: 4, com neve só no bioma de neve. Fechar depois de medir no celular.
4. **Árvores: suas ou CC0 no começo?** Proposta: CC0 (Kenney/Quaternius) para o blockout e as primeiras semanas; as
   suas entram por bioma, na ordem do §14.
5. **Estilo das texturas do terreno:** pintadas à mão, ou fotos CC0 com passe de estilo? Proposta: CC0 estilizado
   primeiro (rápido), pintadas depois se o visual pedir.
6. **Servidor: mapa inteiro ou streaming?** Proposta: mapa inteiro por região, zonas de spawn dormindo; rever com
   medição.
7. **Interiores:** no mesmo mapa com telhado que some (o livro), ou níveis separados? Proposta: mesmo mapa.
8. **Quando começa:** o M7 é o lugar do mundo no roadmap. Proposta: o **blockout** e o **kit mínimo** (itens 1–3 do
   §14) podem andar em paralelo com M3–M6, porque não dependem de código.

## 14. O que você precisa modelar, em ordem de prioridade
Cada item só começa depois que o blockout (§1) confirmar que ele é necessário e de que tamanho.

| # | O quê | Por que nesta ordem | Quantidade |
|---|---|---|---|
| 1 | **Kit de chão e parede de cidade** (calçada, rua, parede lisa / com porta / com janela, cantos, telhado separado) | Sem ele não existe cidade; define a grade e o trim sheet de tudo que vem depois | ~20 peças + 1 trim sheet 2048² |
| 2 | **Uma casa comum** montada do kit (para validar o kit, o telhado que some e o Packed Level Actor) | Prova que o kit funciona antes de fazer mais peças | 1 casa, 2 variações de cor |
| 3 | **Natureza da rota inicial:** 3 árvores, 2 arbustos, 5 rochas, 1 tufo de grama, 1 flor | A rota é onde o jogo acontece (selvagens, Cabeçada); com isso o PCG já tem o que espalhar | ~12 malhas, com LOD e cor de vértice para o vento |
| 4 | **Centro de Criaturas** (peças-herói: fachada, telhado, balcão, placa) | É o primeiro prédio único que o jogador usa (curar); marca a cidade | 1 prédio |
| 5 | **Loja** | Segundo prédio usado (M3: itens) | 1 prédio |
| 6 | **Props de cidade:** poste, banco, placa, cerca, caixa, barril, canteiro | Tira a cara de maquete; baratos | ~10 props num atlas |
| 7 | **Escadas, rampas, muros, ponte** | Desníveis e a ligação cidade → rota | ~8 peças |
| 8 | **Kit de caverna** (chão, parede reta / cantos, pilar, cristal emissivo, penhasco, buraco) | A primeira masmorra do M7 | ~15 peças + 1 trim sheet |
| 9 | **Obstáculos de campo:** arbusto de Cut, pedra rachada de Rock Smash, árvore de Cabeçada (pode ser a árvore do item 3 com variação) | Vol. 3 cap. 14: a linguagem do level design | 3 malhas |
| 10 | **Ginásio** | Só é usado mais tarde (insígnias) | 1 prédio |
| 11 | **Água:** margens, pedras de rio, ponte de madeira | Quando a rota tiver rio; Surf é bem depois | ~6 peças |
| 12 | **Natureza dos outros biomas** (praia, neve, vulcão) | Depois do Slice | 1 conjunto por bioma |

**Antes do item 1, o que eu faço sem você:** o script do blockout, o material do Landscape com as 4 camadas e a
mistura por inclinação (com texturas CC0 provisórias), o validador de peças do Blender (grade, pivô, tamanho) e o PCG
de teste com caixas no lugar das árvores. Assim, quando a primeira peça sua sair do Blender, ela já tem onde encaixar.

## 15. L_Starter: o primeiro mapa jogável (12/10/2026)
- Feito por `Tools/unreal/m7_starter_map.py`, só com formas da engine e materiais do projeto (nada de terceiros no git).
- **O que tem:** vila (casas, NPC de cura, NPC de depósito, três pontos de nascimento, cerca com um portão), rota com três
  zonas de selvagens cada vez mais fortes, lago em que não se entra, floresta com bosques e uma clareira com zona, borda
  de rocha em volta de tudo. Um clima só (floresta de dia). Navegação construída e conferida pelo script.
- **Composição:** segue `arte.md` §13 com formas simples (bosques, uma árvore dourada por bosque, montinhos de pedra,
  manchas de flor, meio aberto).
- **O que falta:** arte de verdade (a variante local `L_Starter_Art` com o pacote comprado não foi feita), loja, diálogo,
  mais espécies, andares, e trocar o mapa padrão do servidor (hoje continua o `L_Dev`, que é o da bateria).
- **Para jogar:** abra `/Game/TamerOnline/Maps/L_Starter` no editor e aperte Play.

## 16. Áreas seguras, portões e o laboratório do L_Starter (13/10/2026)
- **Cidade é área segura:** um `APTZoneRulesVolume` com `bSanctuary`. Nenhuma selvagem escolhe como alvo quem está
  dentro (a perseguição acaba na borda). Jogadores ainda não se ferem em lugar nenhum; quando houver duelo, ele é
  recusado dentro de uma área segura.
- **Portão que pede criatura:** `APTGateVolume`. O servidor devolve para dentro o treinador que não tem nenhuma
  criatura e avisa por quê. É a regra "o treinador nunca ataca" aplicada à saída da vila.
- **Laboratório:** por enquanto é uma casa de teto dourado com a mesa e as três bolas do lado de fora; o professor
  fica atrás da mesa. Interiores serão mapas separados (decisão da fase 0 do mapa do mundo, ainda não escrita).
- **Zonas do L_Starter:** Rota 1 (Criatura 016, Criatura 013), Rota 2 (Criatura 069, Criatura 016, Criatura 025 raro), Margem do lago
  (Criatura 129, Criatura 007 raro), Rota 3 (Criatura 017, Criatura 013, Criatura 025), Floresta (Criatura 004, Criatura 069, Criatura 017,
  Criatura 005, Criatura 001 raro).
- **Nomes provisórios por código** (String Table `PTWorld`): `Name.Npc_Professor`, `Name.Npc_Rival`,
  `Name.Town_Starter`. Para renomear, troque o texto ao lado da chave em `PTGameplayModule.cpp`.

## 17. Portas, portais e interiores (14/10/2026)
- **Portal (`APTPortal`)**: uma porta é dado: o `PortalId` dela, o `DestinationId` (a outra ponta) e se pede criatura.
  O jogador usa como qualquer coisa (Interagir, com alcance e limite de frequência); o servidor confere a regra do
  portal (`PTPortal::Check`: destino existe, fora de combate, criatura se pedir; rejeições contadas em
  `Net.Action.Portal`) e põe o treinador no ponto de chegada da outra ponta. É uma colocação, como renascer, não
  movimento. O parceiro alcança sozinho (a regra de seguir o teleporta quando fica longe).
- **Interiores hoje são salas do mesmo mapa**, numa faixa ao norte da borda de rocha, sem teto (a câmera é de cima).
  Só se chega pela porta: o script do mapa falha se o chão entre a vila e as salas for caminhável. Destino em outro
  mapa (subterrâneo, outra cidade) espera a troca de servidor do M10.
- **L_Starter**: laboratório (mesa das três bolas, professor, rival) e casa (mãe que cura, cama, o baú do
  personagem). Placas da vila, do laboratório, da loja, de casa e da caixa de correio.
- As salas também são área segura.

## 18. Mundo aberto: prédios em que se entra a pé; portal é para outra área (18/10/2026, ADR-028)
Regra do Evando depois de testar o `L_Starter`. **Substitui o §17 no que ele dizia sobre portas.**
- **Prédio:** fica no próprio mapa. Tem chão, paredes com um vão, uma porta (`APTAutoDoor`) e um telhado
  (`APTRoofActor`). Entra-se e sai-se andando. Lá dentro pode haver escada e outros andares, no mesmo mundo.
- **A porta abre sozinha** quando alguém chega perto. Ela é só visual: nunca bloqueia o corpo nem a navegação (assim o
  servidor e o cliente nunca discordam sobre ela).
- **O telhado some** na tela de quem está dentro do prédio (a câmera é de cima).
- **Portal (`APTPortal`) leva a OUTRA área:** caminho de missão (vários portais, um continua e os outros devolvem ao
  começo), zona VIP, centro de trocas, lugar secreto. Um baú pode ser prêmio ou um "baú traquinho" (nome provisório)
  que teleporta. Nada disso está construído ainda; a classe e a ação de rede ficam guardadas para isso.
- **No `L_Starter`:** o laboratório (teto dourado, ao norte) e a casa (teto vermelho, a noroeste) são prédios de
  entrar. As casas do curandeiro e do depósito mudaram de lugar para caber. O mapa não tem mais portal.
- O script do mapa confere que existe caminho a pé, inteiro, da praça até o meio de cada prédio.


## 19. Requisitos confirmados dos sistemas de campo (08/10/2026)

Esta seção aplica o pedido atual. É especificação no papel, não declaração de sistemas implementados.
Nenhum mapa foi alterado. Propostas anteriores permanecem históricas.

| Sistema | O que o mapa precisa fornecer | Regra prevista no servidor |
|---|---|---|
| Água rasa | Faixa de margem, profundidade e limites por dado | Lentidão e respingo; não exige Surf |
| Água funda | Volume bloqueante e entrada/saída na margem | Só Surf ou passagem por cima com Fly |
| Surf | Margens navegáveis e espaço para criatura sob treinador | Capacidade e entrada/saída validadas |
| Fly | Lugares altos inacessíveis andando, pousos por dado, zonas sem voo | Capacidade Fly e proibição por zona |
| Obstáculos | Arbusto, pedra, árvore, buraco, pedra grande, pulo em uma direção | Cut, Rock Smash, Headbutt, Dig, Push; retorno por tempo |
| Andares | Portais mapa/nível/destino, escada e alçapão, subterrâneos 1, 2 e 3 | Destino validado, sem coordenada livre do cliente |
| Montaria | Largura navegável e zonas proibidas | Velocidade por espécie; proibida em combate e zonas marcadas |

Cidades são áreas seguras. Pontes cruzam água sem conceder Surf. Esgotos e cavernas têm pouca luz e luz
em volta do treinador. Andar superior de prédio exige ocultação do telhado. Escala é parâmetro compartilhado
com os budgets. Água vista de cima: escurecer com profundidade, normal de ondas animada, reflexo do céu e
espuma na margem, sem Lumen. Low/celular usam versão simples com os mesmos limites de navegação.
Testes futuros com dois robôs validam capacidades, zonas, portais e retorno dos obstáculos.


## 20. O começo do jogo, o caminho e os spawns fixos (19/10/2026, decisão do Evando)

**O começo.** O personagem novo nasce em **Aurora, na praia** (onde fica a ponte). Fala com o **Professor Arruda**
no laboratório, escolhe o inicial e só então fica livre para explorar o mundo e fazer as missões principais.

**O caminho.** Aurora → **Rota 1** → **Verdélia** → **Pedreira** (cidade de pedra, com muitas cavernas) → **Celeste**. Os
ginásios podem ser feitos **na ordem que o jogador quiser**, e são **muito difíceis**: conteúdo de fim de jogo.

**Spawns fixos.** Cada espécie nasce **sempre no mesmo lugar** e só nele (um ponto de spawn por espécie e lugar), com a
chance de shiny de sempre no nascimento. Os **líderes** (as variantes mais fortes do bando) aparecem pelo mapa sem lugar
fixo. A dificuldade sobe pelo caminho:

| Área | Quem aparece |
|---|---|
| Rota 1 | Só **primeiras formas** (uma lista curta escolhida), área fácil |
| Rota 2 em diante | Outras espécies e **formas evoluídas**: a próxima área é mais difícil |

Como fica nos dados (sem código novo): **uma zona de spawn por ponto**, com uma tabela de **uma espécie** e raio curto
(uns 3 m), em vez de uma zona grande que sorteia várias espécies. Os líderes continuam pelo `leader_chance` e pelas
contagens de abates de `UPTSpawnTable`. Enquanto testamos, o L_Starter mantém a variedade de hoje; o **L_World01** já
nasce com pontos fixos (item 41 do plano).

## Respawn citizenship (2026-10-20, ADR-035 decision 10)
- A registrar NPC of each city (`APTNpcActor::CitizenshipCity` + `CitizenshipCenter`, answer `Citizenship` of the
  dialogue `Citizen`) sells the city's citizenship for its price (`[/Script/PTGameplay.PTCitizenshipSettings]`, PROVISIONAL).
  Bought, a faint brings the trainer back beside that city's Center (the character flag `center.<Map>.<Actor>`,
  saved). Buying another city's moves it; it is bought again every time, even for a city held before.
- A heal at a Center no longer moves the respawn (`bHealSetsRespawn` false). With no citizenship the map's start.
- L_Dev has a registrar (`Npc_Citizen_Dev`, city Dev, Center the test healer). Not yet: the registrars of
  L_World01's Aurora and Verdélia (the map script).
- Staff: `PTSetMoney <amount>`. Guards: `PT.Gameplay.World.Citizenship`, battery `Citizenship` (4.21).
