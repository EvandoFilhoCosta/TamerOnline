<!-- Atualização corrente; seções abaixo preservam histórico. -->
Validação atual: build/import aprovados, 136 unidades, dois robôs 41/0, bateria 523/0 + 523/0.
Online bloqueado por credenciais. Capturas/diferenças: checkpoint de integração (relatório apagado em 12/10/2026, no histórico do git).
Fila e tabela manual atuais prevalecem sobre os números históricos abaixo.

# Resumo da semana (fechada em 08/10/2026)

> Retomada atual: consulte (relatório apagado em 12/10/2026, no histórico do git) (relatório apagado em 12/10/2026, no histórico do git).
> SQL 71/0, Python 10/10, helper MSVC 11/11; código nativo novo não compilado, sem capturas válidas de gameplay.
> O restante deste documento é histórico e não certifica entregas da retomada.

Semana de segunda (05/10) até hoje, pelo relógio do PC. **Atenção às datas:** os documentos do projeto (devlog, ADRs)
usam datas "de projeto" que andam na frente do calendário (de 06/10 a 21/10 nesta semana). Aqui eu uso as datas dos
documentos, para você achar cada coisa no `docs/devlog.md`.

## 1. O que foi feito

### Combate, captura e criaturas (começo da semana)
- Captura no corpo desmaiado, com bola como item, sorteio no servidor e registro; saque que espera no corpo.
- Golpes em formato (cone, linha, área, em si mesmo) com a marca no chão; estados (queimado, envenenado, paralisado).
- Evolução por pedra e nível, pontos de melhoria de golpe, painel de golpes, depósito de criaturas, shiny e Bestiário.
- Parceiro: ataque automático, Ficar / Voltar; mini-chefe e Capitão Shadow; vida e dano ×10.
- **18/10:** captura de **uma chance só** (a bola abre mão do saque; se quebrar, o corpo some) e **mira no mouse**
  (Q vira a mira, o clique escolhe o corpo).

### Contas, salvar e o primeiro lugar do jogo
- Login de verdade contra o banco de desenvolvimento, personagem, salvar e carregar tudo (criaturas, itens, dinheiro,
  Bestiário, lugar, correio, baús), uma sessão por conta, formato de salvamento com versão.
- `L_Starter`: vila, rota, lago e floresta; personagem novo sem criatura escolhe o inicial no professor; a vila é
  área segura; loja que compra e vende; conversas por dado; placas.
- **18/10 (regra sua):** prédio é de **entrar andando** (porta que abre sozinha, telhado que some); portal fica só
  para outra área. O laboratório e a casa já seguem a regra.

### Idioma, XP, missões
- O jogo em **português** (inglês de reserva) com as fontes do canvas (Teko, Barlow, JetBrains Mono).
- **XP e níveis** do treinador até 99; a criatura ganha XP próprio que rende pontos de golpe.
- **Missões e conquistas:** 4 da história, 2 secundárias, 10 conquistas, rastreador na tela, recompensas, salvas.

### Interface (o que mais mudou no fim da semana)
- **HUD igual à tela 2.1:** 6 golpes em dois arcos; orbe de 150 px com o retrato da criatura recortado em círculo,
  esfera com volume, anel liso em duas metades (vida à esquerda, MP à direita); botão do canto que troca para o
  treinador; nível e XP do treinador ao lado do orbe; recarga em "pizza"; cadeado no ataque básico.
- **Itens rápidos** com ícone, quantidade e tecla: bola (Q), poção (R), baga (7), quarto espaço (8). No controle:
  RB, R3, LT + X, LT + B.
- **barra da equipe** com o ícone de cada espécie, "ATIVO" / "DESMAIADO", pílula ativa mais larga e dourada.
- Minimapa (radar) com o nome do lugar, botões Mochila / Mapa / Menu com ícone (Mapa e Menu abrem "Em breve"),
  avisos laterais, faixa de anúncio do servidor, cartão de subiu de nível, caixa de conversa no visual do canvas.
- **Sprites:** ícone e retrato das 15 espécies e imagem de 10 itens, importados como arquivos **só do seu PC**.

### Arte e personagem
- Pacote "Action Male and Female" medido contra o orçamento e ligado ao treinador como teste; você não gostou e o
  **treinador antigo voltou a ser o padrão** (o pacote liga com `pt.LocalTrainerPack 1`).
- Guia de como trazer um pacote de corpo base novo: `docs/pipeline/corpo-base.md`.

### Ferramentas e testes
- Bateria de aceitação com 492 conferências (3 robôs), 133 testes de unidade, 68 testes SQL; capturas de tela
  locais em qualquer proporção (`-ShotSize`); painel de progresso honesto no README.

## 2. O que falhou
- **Uma rodada da bateria falhou em 19/10** porque o servidor travou 26,7 s com o PC com pouca memória livre; a
  rodada seguinte e a bateria repetida passaram, sem mudança de código. Vale fechar outros programas antes de rodar.
- **O pacote de personagem** tinha esqueleto próprio: emotes e desmaio do jogo não tocavam nele, e o cabelo "não
  estava preso" quando você testou (eu não consegui reproduzir em imagem parada).
- **O teste online** (`Run-OnlineSave.ps1`) não foi rodado depois das missões e do XP: o salvamento dessas duas
  coisas está coberto por teste de unidade e SQL, não de ponta a ponta.
- Dois scripts de documentação pararam no meio em sessões diferentes; foram concluídos à mão e conferidos.

## 3. O que parou no meio e onde
| O quê | Onde parou |
|---|---|
| Catálogo de partes do personagem (bloco 4) | Não começou no código. Existe só o guia `docs/pipeline/corpo-base.md`. |
| Telas de conta e personagem no visual do canvas (bloco 5) | Não começou. As telas de login que existem são as simples. |
| Sprites em todo lugar (bloco 3) | Feito na barra da equipe, no orbe e nos itens rápidos. Falta na equipe da mochila, no depósito, na escolha do inicial, no loot, nas notificações, no Bestiário e na tela da criatura. |
| HUD 2.1, acabamento (bloco 2) | Ver a lista de diferenças abaixo. |
| Missões | Faltam o diário, o baú de escolha e a luta com o rival. |
| Diálogo e NPCs | Faltam retrato de quem fala, Scan e Return, armazém da conta, telas de loja e de cura do canvas, correio da vila, interior das outras casas. |
| Prédios de entrar andando | Só o laboratório e a casa; sem escada nem segundo andar. |
| Água, surf, voo, obstáculos, subterrâneos, montaria | Não começados. |
| Tudo o mais da fila (menus, morte, social, guilda, troca, loja premium...) | Não começado. |

## 4. Diferenças que sobraram entre o jogo e o canvas (tela 2.1)
- O **espaço vazio de golpe** não tem borda tracejada (só o "+" e o tom apagado).
- O anel do orbe tem **pontas retas**, não arredondadas.
- A **recarga** em "pizza" cobre o quadrado inteiro do golpe (com os cantos arredondados), como no desenho; não conferi a pizza em movimento, só parada.
- **Mapa e Menu** têm ícone mas **não têm tecla** (as telas não existem; abrem uma janela "Em breve").
- O **minimapa** é um radar de pontos, sem o chão.
- A linha de **buffs** mostra só os três estados que existem, sem ícone nem tempo.
- Não há **painel de grupo** (não existe grupo) nem o botão **"tecla + Selecionar / Falar / Abrir"** sobre o alvo com "· selvagem" (isso é a tela 2.3).
- A **barra de XP do pé** é de um tom só, não o degradê de ciano para dourado.
- O brilho dourado da **pílula ativa** é um tom liso, sem sombra em volta.
- A dica da barra da equipe diz F1 a F6 (as teclas do jogo), não Tab.
- Os **ícones dos itens** são os sprites da sua pasta (só no seu PC); sem eles aparecem discos coloridos.
- Capturas desta rodada só em 16:9 (as outras proporções foram olhadas antes do acabamento).

## 5. O que você precisa testar à mão, em ordem
Faça cada item com **teclado + mouse** e depois com o **controle**. A tabela completa, com o "esperado" de cada um,
está no topo de `docs/testes-pendentes.md`.

1. **HUD 2.1 (linha 00000).** Play em qualquer mapa, com `docs/UI/telas/Main.dc.html` aberto ao lado. Solte a
   criatura, lute, gaste MP, deixe-a apanhar. `PTGiveItem 10 12`, `PTGiveItem 1 5`, `PTGiveItem 4 8`, `PTGiveXp 45`.
   Use a poção com **R** e a baga com **7** (controle: R3 e LT + X). Clique no botão do canto do orbe. Clique em Mapa
   e em Menu. Olhe a recarga de um golpe rodando.
2. **barra da equipe (linha 00001).** Duas ou três criaturas (`PTGiveCreature 1`, `PTGiveCreature 7`), troque, deixe uma
   desmaiar, clique na que está fora.
3. **Prédios sem teleporte (linha 0000).** No `L_Starter`, entre e saia do laboratório e da casa.
4. **Captura com mira e de uma chance só (linha 0001).** Q, clique no corpo; `PTForceCapture 2` para a bola quebrar.
5. **Dois consertos (linha 0002).** A conversa fecha ao andar; o segundo clique na barra da equipe recolhe.
6. **Missões (linha 000).** Personagem novo no `L_Starter`: professor, inicial, sair da vila, 5 derrotas.
7. **Caixa de conversa (linha 001)**, **idioma e fontes (00)**, **XP por abate (01)**.
8. **Entrar no jogo de verdade (linhas A e B)**: `Start-DevServer.bat`, `Play.bat`, fechar e voltar.
9. As linhas mais antigas da tabela (C em diante) continuam valendo.
10. Opcional (linha 00002): `pt.LocalTrainerPack 1` e `PTSetBody 2` para rever o pacote de personagem.

## 6. Para segunda
O prompt pronto está no README ("Prompts prontos"). As dúvidas abertas também estão lá, cada uma com a sugestão que
já está em uso.
