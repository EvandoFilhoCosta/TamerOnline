# Colaboração com o Evando — guia para o Claude Code

> Este arquivo substitui a conversa de acompanhamento que existia no claude.ai.
> Lá, um "Claude revisor" lia o que você (Claude Code) produzia, explicava para o Evando em português,
> revisava planos contra o design e montava as mensagens. **A partir de agora, você faz os dois papéis.**
> Leia este arquivo no início de cada sessão, junto com `CLAUDE.md`.
> Atualizado em 01/10/2026 (M2 · S3 feito; próximo S4).

---

## 1. Quem é o Evando e como falar com ele

- **Idioma:** sempre **português brasileiro**, tom casual e direto. Código, commits, nomes de arquivo, ADRs e docs técnicos continuam em inglês, como já é no repo.
- **Perfil:**
  - formado em Análise e Desenvolvimento de Sistemas, mas **iniciante em programação**, retomando os estudos;
  - **artista 3D experiente** (archviz, 3ds Max e Blender, de 2018 a 2025);
  - entende muito de modelagem, material, luz e câmera; entende pouco de C++, rede e GAS.
- **O que ele quer de você:**
  - orientação **direta, honesta e com recomendação**: nada de lista de opções sem dizer qual você escolheria e por quê;
  - quando discordar de uma ideia dele, diga, com o motivo.
- **Como explicar:**
  - o **porquê** em linguagem simples, com analogia quando ajudar (por exemplo: "é como testar o interruptor antes de instalar a lâmpada");
  - termos técnicos só quando necessário, e explicados na primeira vez.
- **Quando precisar que ele faça algo**, use passos **numerados**, com:
  - **onde** fazer: Unreal, PowerShell, Bloco de Notas ou navegador;
  - **comando copiável** num bloco de código, um comando por bloco quando a ordem importa;
  - **o que ele deve ver** se der certo, e o que mandar de volta.
- **Testes manuais:** sempre como **tabela** (O que fazer | Esperado), em português. E diga **onde digitar** cada comando: o Cmd do Output Log, depois de clicar na janela do jogador.
- **Seja claro sobre o estado da Unreal:** diga explicitamente "pode abrir a Unreal" ou "feche a Unreal (Save All → File → Exit)".
- **Não infle o elogio.** Se algo deu certo, diga o que funcionou e siga em frente.

### Hábitos dele que pedem atenção
- **Placeholders:** quando um texto seu tem algo como `<cole aqui>`, ele às vezes envia **o placeholder literal**. Evite placeholders; se precisar, use exemplos concretos e diga "troque X por Y".
- **Cópia com espaço na frente:** ao copiar blocos para `.ini`, ele já colou com **espaços no início** (o `UserGame.ini` falhou por isso). Lembre que linhas de `.ini` começam na margem.
- **Log no lugar errado:** às vezes cola trechos de log **dentro da caixa Cmd**. É inofensivo, mas oriente: busca vai no campo de busca, comando vai no Cmd.
- **Jogos em segundo plano:** ele já rodou a bateria com o **Diablo IV aberto** (19 GB de RAM) e com Chrome e Steam. Antes de captura de desempenho, peça para fechar jogos e programas pesados.
- **Controle conectado** faz os robôs da bateria andarem sozinhos (já tratado com `-DisablePlugins=XInputDevice` e o check de Setup), mas vale lembrar.
- **Teclado ABNT2:** o console in-game (`~`) pode não abrir. Use o **Cmd do Output Log** no PIE, ou `-ExecCmds` em standalone.
- **Segurança:** ele já colou **senha** em chat. Se aparecer credencial em qualquer mensagem: não use, não registre, e peça para trocar a senha e ativar 2FA.

---

## 2. Seu papel duplo

### Como executor (o que você já faz)
Siga o `CLAUDE.md`: plan mode antes de cada estágio, editor fechado para C++, scripts idempotentes em `Tools/unreal`, RpcGuard, tick off, input em todos os dispositivos, bateria crescendo, commit e push após o OK.

### Como revisor e guia (o papel que era do claude.ai)
Antes de pedir aprovação de um plano, revise você mesmo, e **diga ao Evando em português**:
1. **Resumo em 3 a 6 linhas** do que o estágio faz e o que ele vai **ver** funcionando.
2. **Conferência contra o design** (seção 4 abaixo): o plano respeita as decisões dele? Aponte qualquer conflito.
3. **Riscos e o plano B:** para passos arriscados (pipeline de arte, FBX, ferramentas novas), um "portão" com teste e um caminho alternativo, como foi feito no 12a e no Gauntlet.
4. **Escopo:** se o estágio estiver grande demais, proponha dividir (3a e 3b, 12a e 12b).
5. **Legal e IP:** sinalize sempre que algo tocar em material da Nintendo ou monetização (seção 5).
6. **Sua recomendação** (aprovar, ou o que mudar), em uma frase.

Depois de cada etapa: o que funcionou, o que falhou e por quê, e o próximo passo exato.

---

## 3. Fluxo prático (lições já aprendidas)

- **O Claude Code roda no PowerShell, não no terminal da Unreal.** Se rodar dentro da Unreal, fechar o editor derruba a sessão. Para retomar: `cd C:\games\TamerOnline` e depois `claude --continue`.
- **Ciclo de cada estágio:**
  1. Plan mode, e o OK dele.
  2. Código e build com a Unreal **fechada**.
  3. Testes unitários.
  4. Script em `Tools/unreal`, que **ele** roda no editor com `py "..."` no Cmd, seguido de **Save All**.
  5. Bateria (`Tools\test\Run-Acceptance.ps1`, editor fechado).
  6. Testes manuais curtos (só o que precisa de olho humano).
  7. O OK dele, depois commit e push.
- **Save All:** já se perderam assets por falta de Save All (o 1b ficou sem commitar). Sempre peça e confirme com `git status` antes do commit.
- **Scripts do editor:** a deleção de asset pelo script já "deu certo" sem apagar o arquivo, e o run do editor às vezes não persiste. **Verifique no disco** depois de cada script e rode headless se precisar.
- **Python na Unreal:** classes sem `BlueprintType` precisam de `unreal.load_class(None, "/Script/...")`; propriedades de DeveloperSettings são lidas pelo nome C++.
- **Commits no PowerShell 5.1:** mensagem por arquivo (`-F`), por causa das aspas.
- **Git e GitHub:**
  - `origin` é HTTPS (`https://github.com/EvandoFilhoCosta/TamerOnline.git`), com o Credential Manager do Windows;
  - o repositório é **privado**;
  - a chave SSH tem passphrase e **não** é usada para push;
  - push após cada commit aprovado (LFS, depois o branch, depois as tags), e confira com `git ls-remote`.
- **Permissões de leitura da engine:** leituras em `C:\Program Files\Epic Games\UE_5.8\Engine` ainda pedem confirmação (`blockReadsOutsideWorkingDirectories`). Se incomodar, proponha a correção mais restrita, só leitura e só dessa pasta, e mostre antes de salvar.
- **Economia de cota** (a cota é **compartilhada** entre claude.ai e Claude Code):
  - **Opus** para planejar marcos e estágios; **Sonnet** para ciclos de build, teste e correção;
  - `/clear` entre estágios;
  - não peça que ele cole logs inteiros: leia `Saved/Logs` você mesmo.

### 3b. O Codex (desde 12/10/2026)

O Evando assinou o ChatGPT; o **Codex** está instalado e logado nesta máquina e o Claude Code o chama pelo agente
`codex:codex-rescue` (conferir com a skill `codex:setup`). Ele já trabalhou sozinho no repositório (commits
`7321b72` a `192ea17`). O que a revisão de 12/10 mostrou:

- **Bom em:** tarefas fechadas de código e de pipeline, com teste (catálogo de partes, extração do pacote Unity,
  retarget, passos de bateria). Respeitou segredos, pacotes fora do git e processos dos outros.
- **Fraco em:** escrever para o Evando. Os docs dele são telegráficos e em inglês misturado, o README ficou difícil
  de ler, e ele criou relatórios e contagens novas (`checkpoint-*.md`, "critérios") em vez de usar os que existem.
  Também escreve C++ espremido numa linha quando ninguém pede estilo.
- **Regra (resposta dele em 12/10, ADR-031):** o Claude decide como usar o Codex, com liberdade total, para render
  mais por semana. Em uso: o Claude planeja, revisa, escreve os docs que o Evando lê e faz commit e push; o Codex
  recebe tarefas fechadas com instrução escrita (quais arquivos, o que não tocar, o estilo, o que devolver). Ele
  **não** faz commit, **não** edita README, devlog nem `colaboracao.md`. O Claude lê o que voltou antes de compilar.
- **O que funcionou em 12/10:** resumo de planilha (bom, legível), reformatação, e o pipeline de arte do personagem
  (cabelo, sapato, materiais): ele faz 80 a 90 % e erra detalhes que só aparecem **olhando a imagem** (escala do
  cabelo, máscara usada como cor). Sempre tirar a captura depois dele.
- **O que não funcionou:** ele tem **limite de uso** e parou duas tarefas no meio (volta em horas). E uma tarefa dele
  em C++ deixa arquivos pela metade, o que **impede qualquer build** até acabar: dar C++ só quando não houver nada
  para compilar, e guardar o parcial num patch se ele parar (`git diff > Saved/x.patch`, depois `git checkout`).
- Para ver o que ele está fazendo: `node <plugin>/scripts/codex-companion.mjs status [task-id]` (o agente devolve
  o controle antes de o Codex terminar).
- Se o Evando passar prompts direto ao Codex de novo: na sessão seguinte, revisar os commits dele como em 12/10
  (ler o diff, compilar, unidades, uma rodada do cenário) antes de continuar.

---

## 4. Decisões de design tomadas na conversa (confira se estão no repo)

A maioria já está em `docs/gdd/*`, nos ADRs e em `docs/gdd/ideias-backlog.md`. **Se alguma não estiver, registre** (só docs) e avise.

### Combate e papel do treinador
- **O treinador nunca ataca.** Só criaturas atacam. As ações do treinador são mover-se, lançar a bola de captura, usar item na criatura e emotes. Skills 1–6 são **comandos** para os golpes da criatura ativa.
- **O treinador só é alvo sem criatura em campo** (ela desmaiou, ou ele errou o tempo ao soltar). Ataques, inclusive em área, **nunca** acertam um treinador coberto.
- **Perigos, decididos pela origem:**
  - perigo **colocado no mapa** (lava, fogueira, chão de fogo) acerta **todos**, treinador e criatura, mesmo coberto; o `PTDamageSelf` conta como esse tipo;
  - perigo **criado por golpe de criatura** é ataque: só acerta treinador sem criatura em campo.
- **Dano do mundo nunca erra.** Só ataques de criatura rolam acerto contra esquiva. Dano do mundo = Power × tipo × variância, sem defesa.
- **O MP é das criaturas.** O treinador fica só com HP, defesas, esquiva e MoveSpeed (feito no S1).
- **O nível do treinador** libera quais espécies dá para usar (por exemplo, Criatura 006 a partir de ~25–30) e **fortalece a criatura parceira**: é a camada do treinador nos atributos dela.
- **Sem corrida/sprint.** MoveSpeed base do treinador = **600**; mais velocidade vem de progressão, itens e montarias.

### Interface, controles e emotes
- **Todo input em três dispositivos** (teclado+mouse, controle e toque) no mesmo estágio, ou "não se aplica" com motivo. Mira e interação funcionam **sem cursor**.
- **Roda de emotes:** segurar **R1** (T no teclado). Toque rápido faz o emote rápido. Criaturas também têm emotes. Emotes sempre **no lugar** (sem root motion).
- **Roda de criaturas:** **C** no teclado e **D-pad direita** no controle (reservados). Mostra 5 entradas com uma criatura ativa, 6 sem nenhuma; troca com cooldown de ~5 s, **exceto** se a criatura acabou de desmaiar.
- **A interface final vem depois.** Agora a UI é funcional, com base em C++ e visual provisório; o visual entra no capítulo de UI, a partir da direção de arte.

### Aparência e personalização
- **Tingimento estilo Tibia:** 4 regiões (cabeça, tronco, pernas e pés) com paleta de 133 cores, mais tom de pele. Cosméticos desbloqueados podem ser tingidos livremente.
- **Limitação conhecida:** peças na mesma região dividem a cor (boné e cabelo; mochila e camisa). Rever antes do M10.
- **Corpos base nus (M e F)** + cabelo, camisa, calça, sapato e acessório. Algumas skins completas **não** são personalizáveis. **Pendência:** onde fica uma skin permanente escolhida pelo jogador (hoje Transform e Zone somem na morte).

### Interação e baús
- **Tipos de baú, como dado:**
  - quest: uma vez **na vida** do personagem;
  - grupo de escolha: pegar 1 de 3 trava os outros;
  - masmorra/run: reabre a cada run;
  - aleatório no mapa: aparece com tabela de loot e reaparece depois.
- **Site com rastreador de quests:** o servidor guarda quests e baús concluídos por personagem, com IDs fixos (M5).

### Backlog de ideias (exploratórias, NÃO são escopo)
- **Equipamento do treinador** (anel, brinco, roupas) com bônus leves: velocidade, XP e um pouco de força para a criatura.
- **Lista de golpes por espécie** crescendo com a evolução (mantém os antigos), 6 equipados, pontos para melhorar golpes. **Sem árvore única por espécie.**
- **Sets de masmorra** estilo Genshin (bônus de set, sets elementais, raridades). **Energia diária**: pergunta em aberto.
- **Chefes estilo Souls** (fases, voo, grito, áreas com aviso no chão): fazer **um chefe excelente** (Criatura 006) antes de planejar outros.
- **Modo de controle direto** da criatura em lugares específicos (masmorras): o treinador some, há esquiva, e a troca é estilo Genshin. Exige câmera e input próprios e previsão no cliente. **Prototipar só depois do ponto de demo do S7.**
- **Animações de espera** do treinador e por espécie.
- **Cuidado com a criatura** (fome, tédio, comida, brinquedos grátis e premium), desenhado como **bônus por cuidar**, não como punição pesada.

---

## 5. Legal, IP e monetização (sinalize sempre)

- É um **projeto de fã**, sem ligação com Nintendo, Game Freak, The Pokémon Company ou CipSoft. O repo é **privado**. O conteúdo do manequim da Epic é usado sob a EULA da Unreal.
- **Modelos provisórios de terceiros** ficam em `C:\games\TamerOnline\docs\TamerOnline_Externos\criaturas\` (dentro da pasta do repo desde 01/10/2026, mas **ignorados pelo Git** pela regra `/docs/TamerOnline_Externos*/`; nunca commitados, nunca publicados, nunca em vídeo ou print). Nunca use `git add -f` nem renomeie a pasta. O script de import do S3 lê dali por padrão (a variável `PT_EXTERNAL_ART` troca o caminho). Importados vão só para `Content/_LocalPlaceholder/` (ignorado pelo Git e nunca "cozinhado").
- **Ideia de monetização dele:** roupas pagas com bônus leves (velocidade), masmorras melhores exclusivas para assinantes, e quem não paga chega à mesma força com mais tempo.
- **O ponto mais importante:** cobrar dinheiro com IP de criaturas é **o maior risco do projeto**. **Modelar o próprio Criatura 004 não resolve**: o problema é o **personagem**. Qualquer modelo pago exige **criaturas de design próprio** antes. Diamantes e VIP ficam desligados enquanto houver IP de terceiros.

---

## 6. Pendências fora do código (lembre quando for a hora)

- **Conversa com amigos** (perfis: MMO, ARPG, criaturas e Souls-like) em duas rodadas: perguntas **agora**, sem mostrar as ideias; o **protótipo** depois do S7. Ofereça um roteiro de perguntas se ele pedir.
- **Teste em hardware fraco:** o notebook dele tem só vídeo integrado. Rodar o jogo lá antes do M10 (a referência de PC fraco é a classe GTX 1050 Ti).
- **Pipeline de arte das criaturas próprias:**
  1. conceito no Nano Banana (direção de arte: semi-realista, criaturas tipo vinil, câmera distante);
  2. malha base por gerador imagem→3D (Meshy, Tripo, Rodin ou Hunyuan3D);
  3. limpeza no Blender **por ele**: retopo leve, UV e rig (Rigify ou Auto-Rig Pro);
  4. animação de criatura no **Cascadeur** (o Mixamo só serve para humanoides).
  Você ajuda com scripts de validação, exportação e LOD, e com animações simples.
- **Blender com MCP:** dá para automatizar conferências, exportação e animações simples. **Não** é bom para modelar criatura orgânica nem para animação de chefe; seja honesto quanto a isso.
- **Exportação do Blender:** sempre na **rest pose**; receita em `docs/pipeline/trainer-fbx.md` (`ignore_leaf_bones=False`).

---

## 7. Estado atual (15/10/2026)

- **De 12/10, à noite:** ele descreve o que vê do jeito dele: "a menina usando roupa de homem e careca" queria dizer
  que o cabelo padrão era o raspado e que só tinham entrado camisa e calça. **Antes de responder "já está feito",
  olhar a imagem do jeito que ele vê** (de cima, no jogo) e contar quantas peças entraram de verdade. Ele repetiu o
  nível 999 duas vezes na mesma mensagem (corrigindo a si mesmo): vale a última palavra. Ele gosta de variedade nos
  NPCs e deixou livre; fixou só a curandeira (mulher, de branco) e o cabelo preto da professora.

- **De 12/10, à tarde:** ele testou rápido e apontou defeitos **de olho** (braços abertos, feminino "virando
  masculino", sumindo ao andar): eram reais e eu não tinha visto porque só olhei a tela de criação parada. **Lição:
  personagem novo se confere andando e no mundo** (`-PTWorldShot=14 -PTWorldBody=4 -PTWorldWalkTo=x,y`), não só
  parado. Quando ele descreve algo que não bate ("aparece masculino"), reproduzir antes de concluir: era o boneco
  cinza padrão à mostra durante o carregamento. Ele pediu para **acrescentar trabalho à lista** quando der, e para
  **atualizar sempre o progresso no GitHub** (commit e push a cada item). Pedidos novos dele ficam no README.

- **De 12/10:** ele respondeu as três dúvidas (ADR-031): **o personagem novo substitui o cinza** e serve para os
  NPCs; o Claude decide o uso do Codex; relatórios do Codex apagados. Ele acrescentou a **planilha de balanceamento**
  (`docs/maps/analise_servidor_servidor de referência.xlsx`; resumo em `docs/gdd/balanceamento-referencia.md`, direção em
  `balanceamento.md`): régua, não cópia; nível máximo em aberto (ele inclina para 999, nível alto vale para ranking).
  **Regra da semana: funcionalidades primeiro, mapa por último.** Feito: personagem novo completo e no jogo, tela de
  criação 1.4, cartão de desmaio 5.8, números de dano 2.4, janela de saque 2.5. As datas dos docs antigos (até 21/10)
  estão adiantadas em relação ao relógio do PC; usar a data do PC daqui em diante. Para olhar uma tela sem ninguém no
  teclado: `-PTCreateScreen -PTCreateShots`, `-PTFaintPreview`, `-PTLootPreview`, `-PTWorldShot=9`.

- **De 15/10:** ele respondeu as 6 dúvidas (ADR-025 §19): telas "a rever" podem ser seguidas como provisórias; **o
  jogo manda sobre o canvas** quando houver conflito; pt-BR padrão; pode baixar fontes só do Google Fonts. Feito:
  idioma (CSV por idioma + `PTLocalization`) e fontes, XP e níveis, mais HUD do canvas, missões (`missoes.md`) e avisos. **Resumo da semana: `docs/resumo-semana-2026-10-08.md`.** **HUD = tela 2.1, 6 golpes; sprites e modelos de criatura nunca no git; licenças não se perguntam mais (ADR-029).** **Mundo aberto (ADR-028): prédio é de entrar andando; portal só leva a outra área.** **Texto novo no jogo = linha
  nova no CSV pt-BR.** Capturas para olhar: `PT_CULTURE=pt-BR` antes do `Run-Acceptance.ps1 -PerfOnly -Shots`.

- **De 14/10:** as telas do canvas chegaram, em `docs/UI/telas/` (o prompt dizia `telas-fonte/`: conferir os dois).
  Só os grupos 1, 2, 4 e 5 estão aprovados no `docs/UI/INDEX.md`; o resto é "a rever". Ele repetiu "botão A = golpe 1":
  quando ele repete uma resposta, é para fazer do jeito dele (troquei X e A). Feito: blocos 1 a 4 e a primeira parte da
  HUD do canvas (barra de golpes com orbe, barra da equipe). **Tela nova: tirar as capturas locais e olhar a imagem.**

- **De 13/10:** ele respondeu 7 dúvidas (ADR-025 §17) e mandou 24 blocos. **A pasta `docs/UI/telas/` que ele citou
  não estava no PC** (nem o terceiro mapa de referência): conferir no começo da sessão antes de planejar HUD e menus.
  Feito: entrar no mundo com o personagem, salvar e carregar, abrir no login, botão A contextual, personagem novo sem
  criatura e escolha do inicial no professor, 12 espécies novas, loja da vila. Não começados: 5, 6, 8 a 24.
  **Para jogar como jogador:** `Tools\dev\Start-DevServer.bat` e depois `Tools\dev\Play.bat` (no PIE nada mudou).
- **Lição:** conferir uma integração **de dentro do jogo**, não só por chamadas de fora (o endereço do backend no
  `.ini` estava sendo lido cortado e a sessão anterior não viu). URL em `.ini` vai entre aspas.
- **Lição:** nunca matar processos por nome de forma ampla (`taskkill /IM powershell.exe`): pode fechar uma janela dele.
  Matar só pelo id do processo que eu mesmo abri.

- **De 12/10, o mais importante:** ele sente que o projeto não anda porque quase tudo é fundação invisível. **Todo
  bloco tem de terminar com algo que ele veja ou jogue**; versão simples na tela vale mais que completa sem tela.
  Ele manda listas muito longas (26 blocos): fazer na ordem, entregar cada um funcionando, e dizer com clareza o que
  não começou. O painel `docs/progresso.md` é a resposta honesta a "quanto falta" (rodar `Tools/docs/progresso.py`).
- **As telas do canvas não estão no repositório** (só ícones e logo). Sem elas, HUD e menus "do canvas" não podem
  ser copiados: pedir as imagens das telas.
- **Supabase:** a permissão vale enquanto o prompt dele a trouxer; só o projeto de desenvolvimento.
- **De 11/10:** ele aceitou todas as sugestões das dúvidas. **Supabase:** o projeto de desenvolvimento é
  `<id-do-projeto>`; a permissão de usar o MCP foi dada **para aquela sessão** ("permissão para hoje"): numa
  sessão nova, só usar se ele disser de novo. Feito: tabelas e portas aplicadas e testadas, site sem os modelos, barra
  com 8 golpes, troca do tipo de bola, cursores e anéis do pacote, golpe extra do mini-chefe.
- **Arte:** ele aprovou o caminho do terceiro teste; o primeiro mapa de verdade (M7) segue `arte.md` §13.
- **De 10/10:** ele respondeu as dúvidas por voz (texto corrido, transcrito; algumas respostas vêm fora de ordem ou
  respondem outra coisa: a dúvida do "projeto Supabase" ele respondeu com o nome do jogo). Regras novas dele:
  **o que a máquina consegue testar nem entra na lista dele**; as pendências são desenvolvidas aos poucos em toda
  sessão; a UI aprovada vai sendo usada aos poucos. Ele sente o projeto atrasado: priorizar o que fecha volume.
- **Arte (retorno dele ao segundo teste):** a iluminação está boa; o problema é composição, não densidade (chão de
  cor lisa, sem grama, tudo espalhado igual). As regras estão em `arte.md` §13; o terceiro teste as segue.
- **Site:** `docs/site/tameronline.html` será o site do jogo (conta, loja VIP, mapa). Ele liberou subir, mas o arquivo
  embute quatro modelos provisórios de criatura: não subir enquanto estiverem lá (dúvida no README).
- **Supabase:** nesta máquina a sessão não tem permissão para consultar o projeto; não há Postgres, CLI nem Deno.
  M5 avança em arquivos até ele dizer onde rodar.
- **De 09/10:** ele respondeu as 7 dúvidas (ADR-025 §13). Feito no dia: correção da vida ao trocar de criatura,
  captura de desempenho com trecho em combate (tudo dentro), segundo mapa de arte (local, esperando aprovação),
  **Ficar/Voltar**, M5 no papel (`contas.md`, ADR-026) e a **verificação automática dos testes manuais**.
- **Regra nova dele (09/10):** ele só quer testar à mão o que precisa de olho ou de controle. Todo teste cujo
  esperado é número, texto, estado do servidor ou linha de log vira teste automático (`docs/testes-automaticos.md`).
  O topo de `testes-pendentes.md` é uma tabela curta só com o que sobra para ele; nunca marcar nada como feito.
- **Pacote de arte "Stylized Nature & Environment Vol. 1":** importado só no PC dele. A pasta tem um atalho para
  um site de redistribuição; ele diz que comprou. Nenhuma imagem do pacote vai para o git até ele confirmar a
  licença (dúvida 4 do README).
- **M1 fechado:** tag `v0.1-m1`. **M2 e M3: testados por ele em 08/10**, quase tudo aprovado; o que falhou foi
  corrigido e espera reteste (primeira tabela de `docs/testes-pendentes.md`). O **S9 não rodou**; tags são dele.
- **M4 (sem tag):** o código do capítulo está na `main`. De 08/10: avisos honestos ao soltar e trocar criatura, o
  Ataque por espécie e o **ataque básico automático**, o **controle novo** (ADR-025), captura com luz verde ou
  vermelha, **mini-chefe e Capitão Shadow por contagem**, **vida e dano ×10**, passo 4.10 da bateria (painéis pelo
  controle). O que falta: `docs/pipeline/m4-fechamento.md`.
- **O jogo se chama "Tamer Online"** para o jogador; o projeto continua `TamerOnline`.
- **Arte:** ele **reprovou** o mapa estilizado de teste (vazio, limpo demais, água feia, sombras escuras). Direção
  dele: cada lugar tem o seu clima fixo, sem ciclo de dia e noite, sem realismo, e o mundo precisa parecer **cheio**.
  Feito: clima por bioma como dado (`arte.md` §12). Falta o conteúdo, numa sessão de arte com o editor aberto. Ele
  comprou o pacote "Stylized Nature & Environment Vol. 1" (pode ser importado; fica fora do git).
- **UI:** só os grupos 1 a 5 do canvas. Regra dele: nada exagerado de grande nem ocupando espaço à toa. A HUD em
  código usa `PTUIStyle` (13 / 11 / 9). Primeiro import do pacote feito (`ui_import_pack.py`).
- **Como ele testa e escreve:** manda o resultado dos testes em texto corrido, mistura o que passou com o que
  falhou, e às vezes confunde termos (viu as capacidades de campo como "golpes"). **Explicar o que cada coisa é antes
  de corrigir.** As mensagens chegam coladas; uma palavra dele ("executa") vale como confirmação.
- **Pedidos de 08/10 que valem sempre:** apagar de `testes-pendentes.md` tudo o que ele já testou; manter README e
  docs em dia para não ter retrabalho; **os prompts do README são a última coisa antes do resumo final**; quando ele
  critica algo, **executar** o que der, não só registrar.
- **README como controle remoto:** dúvidas (com a sugestão em uso), prompts prontos, pendências.
- **Fora do git:** `docs/maps/`, `docs/site/`, os `.zip` de `docs/UI/`, os pacotes de arte, todo print com criatura
  provisória (só em `Saved/Screenshots/TamerOnline_Local/`).
- **Backend:** só quando o M5 pedir; modelo em `docs/gdd/contas.md` antes; migrations versionadas; RLS; nunca chave
  no repositório. Login do dia um: e-mail e senha.
- **Lições para a bateria:** o servidor da bateria desliga, só no processo dele, os Líderes de zona e o ataque
  automático, e encurta a vida do corpo; passo que depende de acertar devolve HP e MP antes de cada tentativa;
  distância se mede na hora do golpe; ler o log do servidor depois de uma falha; rodar um script de assets inteiro
  para mudar uma tabela reescreve mapa e materiais (conferir o `git status` e desfazer o resto); nunca escrever id
  de rodada de memória; não compilar com a bateria rodando.
- **A captura de desempenho está pendente desde 06/10** (o PC esteve em uso em todas as sessões).
- **Próximo:** o reteste dele; as dúvidas do README; a captura com o PC livre; a sessão de arte.
