# Proposta de balanceamento

Nada deste arquivo foi aplicado ao jogo. A proposta precisa da aprovação do responsável.

## 1. Como ler esta proposta

- Todos os números são provisórios e devem passar por testes de jogo.
- Espécies, vida e evolução ficam em `Tools/unreal/data/species.csv`, nas colunas `max_health`, `evolves_to` e `evolve_min_trainer_level`.
- A experiência fica em `Tools/unreal/data/trainer_xp.csv`, na linha `XpToNext`, e a força por nível fica em `trainer_level.csv`, nas linhas de atributo.
- Preços ficam na coluna `value` de `items.csv`; saques ficam nas colunas de `drops.csv`; a venda usa `SellFactor` e missões usam `RewardMoney` e `RewardXp` em `Config/DefaultGame.ini`.
- A chance brilhante fica em `ShinyChance` de cada tabela de aparecimento; seus novos multiplicadores e os treinadores ainda precisam de campos próprios.

## 2. Níveis de evolução

Um traço significa que a evolução não existe hoje em `species.csv`. O nível da referência vem de `balanceamento-referencia.md`.

| Espécie | Evolui para | Nível hoje | Nível na referência | Nível proposto |
|---|---|---:|---:|---:|
| Criatura 001 | Criatura 002 | 16 | 40 | 20 |
| Criatura 002 | Criatura 003 | 36 | 80 | 50 |
| Criatura 003 | Não evolui nos dados atuais | — | — | — |
| Criatura 004 | Criatura 005 | 16 | 40 | 20 |
| Criatura 005 | Criatura 006 | 36 | 80 | 50 |
| Criatura 006 | Não evolui nos dados atuais | — | — | — |
| Criatura 007 | Criatura 008 | 16 | 40 | 20 |
| Criatura 008 | Criatura 009 | 36 | 80 | 50 |
| Criatura 009 | Não evolui nos dados atuais | — | — | — |
| Criatura 013 | Criatura 014 | — | 10 | 10 |
| Criatura 016 | Criatura 017 | — | 20 | 18 |
| Criatura 017 | Criatura 018 | — | 80 | 50 |
| Criatura 025 | Criatura 026 | — | 80 | 45 |
| Criatura 069 | Criatura 070 | — | 30 | 20 |
| Criatura 129 | Criatura 130 | — | 90 | 50 |

Proponho níveis 10 a 20 para as primeiras evoluções, pois elas precisam aparecer nas primeiras sessões, e níveis 45 a 50 para as formas finais, pois isso ainda exige progresso sem esperar até o nível 80 da referência.

Criatura 014, Criatura 018, Criatura 026, Criatura 070 e Criatura 130 ainda não estão entre as 15 espécies do arquivo. Esses níveis só podem ser usados depois que elas forem criadas.

## 3. Vida e dano que crescem com o nível

Hoje `trainer_level.csv` tem pontos nos níveis 1, 50, 99 e 999. O jogo traça uma reta entre dois pontos. No nível 10, por exemplo, a vida vale `1 + (10 - 1) ÷ (50 - 1) × (3 - 1) = 1,3673` vezes a vida da espécie.

Essa camada fortalece a criatura do treinador. Ela também servirá para as equipes dos treinadores do mapa. Uma criatura selvagem comum usa a vida base da espécie.

Os valores de vida atuais abaixo já incluem o fator 10 decidido na ADR-025. Não se deve multiplicá-los novamente.

| Espécie | Vida base | Nível 1 | Nível 10 | Nível 25 | Nível 50 | Nível 99 | Nível 250 | Nível 999 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Criatura 004 | 900 | 900 | 1.231 | 1.782 | 2.700 | 4.500 | 4.802 | 6.300 |
| Criatura 006 | 1.350 | 1.350 | 1.846 | 2.672 | 4.050 | 6.750 | 7.203 | 9.450 |
| Criatura 013 | 700 | 700 | 957 | 1.386 | 2.100 | 3.500 | 3.735 | 4.900 |
| Criatura 025 | 800 | 800 | 1.094 | 1.584 | 2.400 | 4.000 | 4.268 | 5.600 |
| Criatura 129 | 650 | 650 | 889 | 1.287 | 1.950 | 3.250 | 3.468 | 4.550 |

Na referência, a vida invocada é `vitalidade × nível do treinador × 16,2`. A vitalidade abaixo foi recuperada da vida selvagem pela fórmula `vida selvagem ÷ nível selvagem ÷ 15`. Estes números não recebem o nosso fator 10, pois a nossa vida da tabela anterior já o recebeu.

| Espécie | Nível 1 | Nível 10 | Nível 25 | Nível 50 | Nível 99 | Nível 250 | Nível 999 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Criatura 004 | 63 | 632 | 1.579 | 3.159 | 6.255 | 15.795 | 63.117 |
| Criatura 006 | 207 | 2.074 | 5.184 | 10.368 | 20.529 | 51.840 | 207.153 |
| Criatura 013 | 65 | 648 | 1.620 | 3.240 | 6.415 | 16.200 | 64.735 |
| Criatura 025 | 57 | 567 | 1.418 | 2.835 | 5.613 | 14.175 | 56.643 |
| Criatura 129 | 32 | 324 | 810 | 1.620 | 3.208 | 8.100 | 32.368 |

A referência cresce em linha reta até ficar grande demais para 999 níveis. A proposta cresce bastante até o nível 99 e pouco depois dele. A vida chega a 10 vezes a base no nível 999. Ataque e defesa chegam a 5 vezes a base. O dano do nosso jogo já usa `DamageScale=1,5`, que representa o fator 10 da ADR-025; ele não deve ser aumentado outra vez.

Bloco proposto para substituir `trainer_level.csv`. O ponto decimal é obrigatório no arquivo CSV.

```csv
Name,1,10,25,50,99,150,250,500,999
MaxHealth,1,1.5,2.5,4,7,7.2,7.5,8.3,10
MaxMana,1,1.2,1.5,2,3,3.1,3.2,3.5,4
Attack,1,1.25,1.6,2.5,4,4.1,4.25,4.5,5
Defense,1,1.25,1.6,2.5,4,4.1,4.25,4.5,5
SpAttack,1,1.25,1.6,2.5,4,4.1,4.25,4.5,5
SpDefense,1,1.25,1.6,2.5,4,4.1,4.25,4.5,5
```

## 4. Curva de XP

A referência segue `50 × nível² - 150 × nível + 200` para a próxima passagem. A fórmula confere com todos os pontos publicados do nível 1 ao 99. Ela também produz os pontos intermediários até 499.

| Nível | Hoje | Referência | Proposta |
|---:|---:|---:|---:|
| 1 | 100 | 100 | 100 |
| 10 | 900 | 3.700 | 3.000 |
| 25 | 4.000 | 27.700 | 30.500 |
| 50 | 12.000 | 117.700 | 129.500 |
| 75 | 30.000 | 270.200 | 297.200 |
| 99 | 60.000 | 475.400 | 522.900 |
| 150 | 110.000 | 1.102.700 | 1.213.000 |
| 250 | 250.000 | 3.087.700 | 3.396.500 |
| 500 | 800.000 | Não informa próxima passagem | 13.667.700 |
| 999 | 2.500.000 | Fora da curva | 54.725.400 |

O nível 500 é o último da tabela da referência. Para propor os níveis 500 e 999, prolonguei a mesma fórmula. Do nível 25 em diante, a proposta usa 110 % do resultado e arredonda para a centena mais próxima. Os dez primeiros níveis ficam abaixo da referência para começarem rápidos.

Linha proposta para substituir a linha `XpToNext` de `trainer_xp.csv`:

```csv
XpToNext,100,3000,30500,129500,297200,522900,1213000,3396500,13667700,54725400
```

As criaturas não têm nível próprio. Para medir uma “criatura do mesmo nível”, usei o nível mínimo atual de cada espécie. A experiência de uma derrota é `max_health × KillXpPerMaxHealth`, ou `max_health × 0,05`. As passagens entre pontos da curva atual são retas.

| Espécie | Nível usado | XP para passar hoje | XP por derrota | Derrotas por nível hoje |
|---|---:|---:|---:|---:|
| Criatura 004 | 1 | 100 | 45 | 2,22 |
| Criatura 001 | 1 | 100 | 47,5 | 2,11 |
| Criatura 007 | 1 | 100 | 46,5 | 2,15 |
| Criatura 013 | 1 | 100 | 35 | 2,86 |
| Criatura 016 | 1 | 100 | 38 | 2,63 |
| Criatura 069 | 1 | 100 | 39 | 2,56 |
| Criatura 129 | 1 | 100 | 32,5 | 3,08 |
| Criatura 025 | 8 | 722,22 | 40 | 18,06 |
| Criatura 005 | 16 | 2.140 | 52,5 | 40,76 |
| Criatura 002 | 16 | 2.140 | 55 | 38,91 |
| Criatura 008 | 16 | 2.140 | 54 | 39,63 |
| Criatura 017 | 18 | 2.553,33 | 50 | 51,07 |
| Criatura 006 | 36 | 7.520 | 67,5 | 111,41 |
| Criatura 003 | 36 | 7.520 | 72,5 | 103,72 |
| Criatura 009 | 36 | 7.520 | 71 | 105,92 |

Essa tabela mostra um salto grande depois do começo. Missões e treinadores precisam pagar parte do nível para a caça não ser a única fonte.

## 5. Economia sem dinheiro caindo das criaturas

Hoje toda espécie tem uma linha de `drops.csv` com `item_id=0`, chance 1 e uma faixa de dinheiro. Não existe outro multiplicador de dinheiro nas seções lidas de `DefaultGame.ini`.

| Espécies | Dinheiro mínimo | Dinheiro máximo | Média por derrota |
|---|---:|---:|---:|
| Criatura 004, Criatura 001 e Criatura 007 | 5 | 12 | 8,5 |
| Criatura 005, Criatura 002 e Criatura 008 | 10 | 22 | 16 |
| Criatura 006, Criatura 003 e Criatura 009 | 25 | 45 | 35 |
| Criatura 013 e Criatura 129 | 3 | 8 | 5,5 |
| Criatura 016 | 3 | 9 | 6 |
| Criatura 017 | 10 | 20 | 15 |
| Criatura 025 | 8 | 18 | 13 |
| Criatura 069 | 4 | 10 | 7 |

Proponho remover somente essas 15 linhas de dinheiro quando esta proposta for aprovada. Pedras, poções, bolas e materiais continuam caindo como hoje.

Uma criatura comum derruba, em média, `chance × (mínimo + máximo) ÷ 2` unidades do material. A tabela usa apenas linhas `ALWAYS`. Linhas de líder e mini-chefe não entram na conta.

| Material | Espécies que derrubam | Média por derrota dessas espécies | Venda hoje | Venda proposta | Novo `value` |
|---|---|---:|---:|---:|---:|
| FlameScale | Criatura 004, Criatura 005 e Criatura 006 | 0,675; 1; 1,65 | 7,5 | 20 | 40 |
| LeafFiber | Criatura 001, Criatura 002, Criatura 003 e Criatura 069 | 0,675 | 7,5 | 20 | 40 |
| AquaShell | Criatura 007, Criatura 008, Criatura 009 e Criatura 129 | 0,675 | 7,5 | 20 | 40 |
| SoftFeather | Criatura 016 e Criatura 017 | 0,675 | 6 | 16 | 32 |
| StaticFur | Criatura 025 | 0,675 | 12,5 | 30 | 60 |

“Venda hoje” é `items.csv value × SellFactor`, com `SellFactor=0,5`. O novo `value` também foi calculado como `venda proposta ÷ 0,5`.

| Compra | Preço hoje | Preço proposto | Uso atual |
|---|---:|---:|---|
| capture-orb | 100 | 50 | Multiplicador 1 |
| GreatOrb | 300 | 150 | Multiplicador 1,5 |
| UltraOrb | 800 | 400 | Multiplicador 2 |
| Potion | 50 | 75 | Recupera 400 de vida |
| SuperPotion | 200 | 250 | Recupera 1.000 de vida |
| FireStone | 5.000 | 17.000 | Evolução de fogo |
| WaterStone | 5.000 | 12.000 | Evolução de água |
| LeafStone | 5.000 | 12.000 | Evolução de planta |

As pedras seguem os preços da referência. Bolas custam metade do valor atual. As poções sobem pouco porque a nova curva de vida aumenta o valor de uma cura.

| Tipo de missão | Pagamento atual encontrado | Pagamento proposto |
|---|---:|---:|
| Missão curta comum | 200 a 300 | 500 |
| Missão comum de rota | 300 | 1.000 |
| Final de sequência | Não existe exemplo | 2.000 |
| Conquista | 200 a 2.500 | 300 a 3.000 |

A conta assume 60 derrotas normais por hora, divididas igualmente entre as 15 espécies, e uma missão curta por hora. Ela ignora pedras e itens raros. Os materiais renderiam cerca de 865,40 por hora. A missão levaria o total a 1.365,40. Isso compra 27 capture-orb, 9 GreatOrb, 3 UltraOrb, 18 Potion ou 5 SuperPotion. O jogador pode misturar essas compras.

## 6. Shiny

Hoje a área de teste grava `ShinyChance=0,02`, ou 2 %. Os geradores das áreas de início e dos biomas não gravam esse campo, cujo padrão é 0 %. Os arquivos binários das áreas não permitem confirmar o valor salvo sem abrir o Unreal.

Hoje não existe multiplicador de vida ou dano para shiny em `PTCreatureSettings` nem em `PTCreatureVariants`. Portanto, sua força é 1 vez a normal. A captura usa multiplicador 0,25. A referência usa 2 % onde shiny existe, mas o resumo não informa um multiplicador numérico de força.

| Regra | Hoje | Referência | Proposta |
|---|---:|---:|---:|
| Chance por nascimento | 2 % na área de teste; padrão 0 % | 2 % onde existe; 1 % para Criatura 130 | 0,5 % nas áreas normais |
| Vida | 1 vez | Não informado | 5 vezes |
| Dano | 1 vez | Não informado | 2 vezes |
| Experiência da derrota | Normal | Não informado | 5 vezes, pela vida máxima |
| Material comum | Uma rolagem normal | Sem saque na referência | 3 vezes a quantidade normal |
| Dinheiro direto | Faixa normal atual | Sem saque na referência | Nenhum |

A chance proposta equivale a um shiny a cada 200 nascimentos, em média. A recompensa principal continua sendo a captura. O bônus de experiência sai automaticamente de `vida máxima × 0,05` quando a vida receber o multiplicador 5. O material maior compensa uma derrota sem criar dinheiro.

## 7. Treinadores do mapa

Cada treinador paga uma vez por personagem. Suas criaturas não pagam experiência separada. Todas as equipes abaixo usam apenas as 15 espécies atuais.

A recompensa é `XP para o próximo nível na curva proposta × fração`. Quando o nível fica entre duas colunas do CSV, usei a reta entre elas. O resultado final foi arredondado para o inteiro mais próximo.

| Nível | Equipe | Fração de um nível | Experiência paga |
|---:|---|---:|---:|
| 5 | Criatura 013 e Criatura 016 | 25 % | 347 |
| 10 | Criatura 129, Criatura 069 e Criatura 025 | 30 % | 900 |
| 20 | Criatura 004, Criatura 007 e Criatura 017 | 35 % | 7.467 |
| 35 | Criatura 005, Criatura 002, Criatura 008 e Criatura 025 | 40 % | 28.040 |
| 50 | Criatura 006, Criatura 003 e Criatura 009 | 45 % | 58.275 |
| 75 | Criatura 017, Criatura 025, Criatura 003 e Criatura 006 | 50 % | 148.600 |
| 100 | Criatura 006, Criatura 003, Criatura 009, Criatura 025 e Criatura 017 | 60 % | 321.859 |
| 150 | Criatura 006, Criatura 003, Criatura 009, Criatura 025, Criatura 017 e Criatura 069 | 75 % | 909.750 |

As equipes usam mais membros e mais formas finais conforme o nível sobe. Itens especiais continuam para uma decisão posterior.

## 8. O que eu não consegui decidir

- Se a experiência deve mesmo chegar a 110 % da referência, principalmente depois do nível 500, onde a referência termina.
- Se os níveis 20 e 50 são os momentos certos para os iniciais evoluírem.
- Se Criatura 014, Criatura 018, Criatura 026, Criatura 070 e Criatura 130 devem entrar antes de seus níveis serem configurados.
- Se 60 derrotas por hora e uma missão curta por hora representam o mapa real.
- Se o shiny deve ter 0,5 %, vida 5 vezes maior, dano 2 vezes maior e três vezes o material.
- Se o shiny derrotado pode ser capturado depois de pagar a experiência e o material maior.
- Quais treinadores dão itens e se o jogador pode trocar de criatura durante a luta.
- Quanto os equipamentos futuros devem aumentar ataque, defesa e chance de crítico antes de recalibrar esta curva.
