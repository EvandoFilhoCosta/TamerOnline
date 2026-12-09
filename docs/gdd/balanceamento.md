# Balanceamento — direção e fonte de referência

> Decidido pelo Evando em 12/10/2026. Os números do servidor de referência estão em
> [`balanceamento-referencia.md`](balanceamento-referencia.md) (resumo da planilha
> `docs/maps/analise_servidor_servidor de referência.xlsx`, que fica só no PC dele).
> Este arquivo diz **como usar** aqueles números. Nada aqui mudou um número do jogo ainda.

## 1. Para que serve a planilha

Ela é a análise de um servidor antigo de TamerOnline que o Evando tinha: economia, preços, pedras, evolução, força das
criaturas, spawns, XP e drops. Serve de **régua**, para os nossos números não ficarem soltos. Não é para copiar.

## 2. O que muda em relação à referência (decisões do Evando)

| Assunto | Referência | No nosso jogo |
|---|---|---|
| Nível inicial | começa no 5 | **começa no 1** (já é assim) |
| Dificuldade geral | servidor "fácil" de Tibia | por enquanto **entre fácil e média**; a intenção é ficar **um pouco mais difícil** que a referência |
| De onde vem a força | nível e reforço com pedras | nível **e equipamentos** (crítico, ataque e outros bônus leves), ainda por fazer: os números de hoje não contam com eles |
| Dinheiro | cai das criaturas | **hoje ainda cai; no futuro não vai cair.** O dinheiro vem de vender o que se pega e de missões |
| Jeito do jogo | caça livre, estilo Tibia | **MMORPG com missões**: parte do XP, dos itens e do dinheiro vem delas |
| Shiny (brilhante) | mais forte, 2 % de chance onde existe | **bem mais forte**: quando aparecer, tem de ser muito difícil de derrotar |
| Nível máximo | curva até o 500 | em aberto, ver a seção 3 |

## 3. Nível máximo: 999 (decidido em 12/10/2026, provisório)

O Evando decidiu: **por enquanto 999**, sabendo que ainda vai pensar nisso (a faixa fica muito grande). A regra que
ele deu: **a força sempre aumenta com o nível, mas pouca coisa** depois do começo.

O que foi posto no jogo (dados, provisórios):

| Nível | XP para o próximo | Vida (multiplicador da espécie) | Ataque, defesa e mana |
|---|---|---|---|
| 1 | 100 | 1 | 1 |
| 50 | 12.000 | 3 | 2 |
| 99 | 60.000 | 5 | 3 |
| 250 | 250.000 | 5,3 | 3,2 |
| 500 | 800.000 | 5,9 | 3,4 |
| 999 | 2.500.000 | 7 | 4 |

- Do 1 ao 99 nada mudou: é onde a força cresce de verdade e as espécies são liberadas.
- Do 100 ao 999 a força continua subindo, devagar: os 900 níveis de cima dão o mesmo ganho que cerca de 45 níveis de
  baixo. O XP por nível cresce bastante, para os níveis altos demorarem.
- Onde mexer: `Tools/unreal/data/trainer_xp.csv` e `trainer_level.csv` (rodar `m8_xp_data.py` e `m1_gas_assets.py`),
  e `MaxTrainerLevel` em `DefaultGame.ini`.

## 4. Onde a distância para a referência é maior (para a calibração)

Tirado da tabela de comparação do resumo. É a lista do que calibrar primeiro, **não** uma lista de mudanças feitas:

| Assunto | Como estamos | O que isso quer dizer |
|---|---|---|
| XP para subir | de 4 a 10 vezes menos que a referência do nível 10 ao 99 | o nosso jogo sobe de nível **muito mais rápido**; para "um pouco mais difícil" a curva precisa crescer |
| Evolução dos iniciais | níveis 16 e 36, contra 40 e 80 | evoluímos **cedo demais** se a régua for a referência |
| Vida das criaturas fortes | Criatura 006 com 1.350, contra 16.588 | a nossa vida **não cresce com o nível do treinador** como lá; falta essa fórmula |
| Preço das bolas | 100, 300 e 800, contra 5, 20 e 120 | bolas **caras** para o dinheiro que entra; rever junto com o fim do dinheiro em drop |
| Preço das pedras | 5.000, contra 12.000 a 17.000 | pedras **baratas** |
| Drops comuns | 45 a 55 %, contra quase 100 % | já somos mais avaros que a referência |
| Recarga dos golpes | de 1 a 20 s, contra mediana de 20 s e máximo de 180 s | os nossos golpes voltam **bem mais rápido** (combate mais ativo; é de propósito) |

## 5. Ordem de trabalho proposta

1. ~~Fechar a dúvida do nível máximo~~ (999, provisório).
2. ~~Níveis de evolução (`species.csv`) e a força que cresce com o nível (`trainer_level.csv`)~~ Aplicado em 13/10
   (ADR-032), como na proposta. A curva de XP (`trainer_xp.csv`) não mudou.
3. ~~Economia sem dinheiro em drop: preços de compra e venda, recompensa de missão.~~ Aplicado em 13/10 (ADR-032).
4. ~~Shiny: multiplicador próprio de vida e dano em `PTCreatureVariants`, e a chance por zona.~~ Feito em 12/10
   (provisório): selvagem com vida ×5 e dano ×2; capturado fica com vida ×1,15 e dano ×1,1. A chance já era de cada
   tabela de aparecimento (`ShinyChance`). Os números ficam em `DefaultGame.ini` (`Shiny*Multiplier`).
5. Equipamentos do treinador entram depois e recalibram o item 2.

Cada passo é uma mudança de dados (CSV e `.ini`), com teste, e só depois de o Evando ver os números propostos.
