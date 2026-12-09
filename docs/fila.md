# Fila de blocos

A fila longa de trabalho, na numeração original dos pedidos do Evando (os números não mudam). A ordem em que os blocos são feitos está no README, em "O que vem a seguir": **funcionalidades primeiro, mapa por último** (regra de 12/10/2026). Um bloco sai daqui quando está feito e testado.

| Bloco | O que falta / ponto exato |
|---|---|
| 1 | ADR-030 e controles existentes preservados. DeviceCoverage e ViewGesture passaram; testar fisicamente navegação/foco/retorno e conforto. Conversa/XP aparecem nas capturas; não equivale à aprovação manual. |
| 2 | HUD, máximo 25% do orçamento: corrigir botões Mochila/Mapa/Menu elevados em 4:3; borda tracejada de golpe vazio; pontas redondas do anel; M/Esc visíveis nas capturas, verificar View/Start fisicamente; minimapa circular com chão e seta; buffs com ícone/nome/tempo; grupo; tecla + Selecionar/Falar/Abrir sobre alvo com nome · selvagem e HP; XP ciano→dourado; sombra dourada da pílula ativa; dica de troca por dispositivo. Capturas reais nas quatro proporções no checkpoint; nenhum acabamento novo nesta retomada. |
| 3 | Ligar sprites à equipe, mochila, depósito, inicial, loot e notificações; retrato no Bestiário e tela da criatura. Cobertura de arquivos passou para as 15 espécies; falta teste de integração por tela, incluindo ausência de sprites e substituto genérico. |
| 4 | Base existente compilada; catálogo/material reimportados; BodyParts.Assets/Rules/Save aprovados. Dois robôs validaram registro e componente montado/remoção, IDs inválidos, sliders reservados e troca de corpo. Falta persistência online pelo jogo (credenciais), avaliação visual de posição/CPD, catálogo final e entradas de arte autorizadas. Só altura atua 0,92–1,08; demais sliders reservados. IDs pequenos preservados; contrato provisório original22+extensão10=32 bytes, sem nova medida de banda. |
| 5 | Telas de teste desligáveis conforme Login/CharCreate/Loading: criar conta, entrar, recuperar senha, mundo, até 3 personagens, criação com treinador 3D girando/abas do catálogo/cores, nome 3–16 letras sem números, confirmar/apagar, fundo + criatura correndo, entrada no mundo. Teclado, controle com teclado na tela e toque; capturas comparadas. Não iniciadas. |
| 6 | Idioma/fontes já existentes: revalidar String Tables e falas por dado, pt-BR padrão/en reserva, Teko/Barlow/JetBrains Mono e OFL, chaves faltantes e acentos. Não declarar novamente concluído sem testes. |
| 7 | Progressão já existente: revalidar curva CSV até 99, XP próprio da criatura, abate e atributos; números provisórios. Preservar regra atual: criatura não tem nível próprio, XP paga aprimoramentos; qualquer divergência vira decisão documentada. |
| 8 | HUD 2.3 Interact, 2.4 CombatFx (dano/estados), 2.5 Loot com pegar tudo automático reservado a VIP, 2.6 LevelUpMini, 2.7 Alerts, 2.8 PlayerAnnounce; conferir o que já existe e completar. |
| 9 | Menus Start/mochila como tile, abas/espaços bloqueados, criatura (Resumo/Equipamento/Golpes/Aparência/Evolução e retrato), Bestiário rápido/geral, depósito, desmaio, rodas de itens/emotes e mapa; três dispositivos; cenário abre cada tela e verifica textos. |
| 10 | Conferir missões/conquistas existentes; principal dourada/secundária azul, rastreador, objetivos abater/falar/entregar/chegar, recompensas por loot, baú de escolha, ≥5 missões/10 conquistas salvas; professor primeiro, rival opcional com luta curta. |
| 11 | Diálogo canvas; Scan/Return com taxa/sorteio no servidor/log; armazém da conta; loja/cura canvas; apelido no controle; correio; outras casas; desconexão em combate salva após 10 s. |
| 12 | Água rasa lenta com respingo e funda bloqueada salvo Surf/Fly; lago L_Starter, profundidade/ondas/reflexo do céu/espuma, sem Lumen, variante Low/mobile; testes de servidor. |
| 13 | Surf por movimento custom, capacidade na criatura, entrada/saída na margem, criatura sob treinador, servidor e dois robôs. |
| 14 | Fly por movimento custom, água funda/lugares altos/pouso por dado/zonas proibidas, servidor e testes. |
| 15 | Cut/Rock Smash/Headbutt/Dig/Push: arbusto/pedra/árvore/buraco/pedra grande com retorno; plataforma de pulo unidirecional; um de cada no L_Starter, validação e testes. |
| 16 | Subterrâneos 1/2/3, portais por dado, escada/alçapão, caverninha/esgoto escuros com luz do treinador, andar superior e telhado; servidor e cenário. |
| 17 | Montaria por velocidade de espécie, montar/desmontar, bloqueio em combate e zonas. |
| 18 | Receitas provisórias por esqueleto local não bípede: idle/andar/ataque/desmaio; corrigir CLIPS FAILED e teste do mínimo. |
| 19 | Evolução das seis selvagens de rota; lotes de 15 espécies com golpes/drops/evolução/capacidades; dormir/fugir/grupo/territorial por dado; sprites. |
| 20 | Morte/renascimento por dado, telas e testes sem perda indevida ou duplicação. |
| 21 | Pesca, TM/tutor, melhoria de módulo, tela de saída. |
| 22 | Mochila completa (categorias/ordenar/dividir/favoritos/usar) e depósito (caixas/ordenar/favoritos/soltar com confirmação). |
| 23 | Boss com respawn longo e crédito compartilhado, zona VIP, instância mínima por grupo. |
| 24 | Mega: números provisórios, formas adultas/nível 50–65/bracelete/pedra/barra por acerto. |
| 25 | Opções por conta: gráficos/áudio/idioma/remapeamento/tamanho UI/daltonismo/ícones de plataforma. |
| 26 | Especificação já escrita em `docs/gdd/mundo.md` §15: subterrâneos, alturas, água, pontes, cidades seguras, portais, escala e requisitos 12–17. Conferida; nenhum mapa construído. |
| 27 | Amigos, grupo de 4, chat/canais/filtro, megafones; migration/RLS/testes SQL ao tocar banco. |
| 28 | Guilda; migration/RLS/testes SQL ao tocar banco. |
| 29 | Troca, correio entre jogadores e loja de jogador; migration/RLS/SQL e antidupe com dois robôs. |
| 30 | Eventos de 7 dias/passe/perfil/rankings; migration/RLS/testes SQL. |
| 31 | Saldo premium no servidor, loja e guarda-roupa; sem pagamento real, registrar e parar nesse ponto. |
| 32 | Tutorial guiado, duelo 1x1/elo, denúncia e ovo. |
| 33 | Ban/silêncio/auditoria/GM/economia/exportar/apagar conta; cenário bot hostil. |
| 34 | 150 ms/2% perda, 10 bots/banda contra budgets, Android se disponível, Windows empacotado/fumaça, desempenho com PC livre/HUD/água, Validate Assets e warnings. |
