# Plano da semana de 19/10/2026 — dos seus testes ao mapa

Feito a partir do [relato dos seus testes de 18/10](relato-testes-tameronline-2026-10-18.md) (build de teste, teclado e
mouse, duas contas), das referências em `docs/maps/referencia/`, do mapa do Blender em
`Art/blender/mapa_regional_v01/` e dos modelos do Tripo em `docs/maps/sprits/ITENS_PARA_TRIPO_148_PNG/`.

**A ordem segue a sua:** primeiro o que impede testar o resto (criação, salvamento, depósito, rival, chefe, poções),
depois combate, mochila, social e telas, e só no fim o mapa. Cada item termina com algo que você vê ou joga. Os
números (1 a 42) são os mesmos do prompt de viagem do README; um item sai da lista quando estiver pronto.

**Atualizado no fim de 19/10:** os itens prontos saíram (estão no devlog e nos commits do dia). Ficou o que falta.

---

## O que falta dos blocos 1 a 6

| # | O que fazer | De onde veio | Situação |
|---|---|---|---|
| 3 | **O terceiro golpe some depois de reabrir** | F02 | Não reproduzido: o código nunca tira o golpe e o log do servidor de 18/10 não tem pedido de troca. O cliente agora escreve no log quando um golpe sai da barra: no próximo teste o log diz o que aconteceu (reteste) |
| 32 | **HUD piscando** sobre mochila/equipe | F30 | Não reproduzido; você mesmo viu que não aconteceu na última sessão (reteste). O X fino está pronto |
| 34 | **Gravata com cor própria** | F33 | **Feito na máscara (20/10):** a gravata usa a cor da Cabeça; falta ver no jogo (teste N5) e corrigir o PTWear com o pacote local (prompt novo, item 16) |

## Bloco 7 — O mapa

### Como está o mapa do Blender comparado às referências

Olhei as quatro referências (`00_mapa_conectado`, `pallet`, `rota 1`, `viridian`) e os renders finais de
`viridian_003` e `pallet_005`.

| Área | O que já se parece | O que mais falta |
|---|---|---|
| **Geral** | Ilhas ligadas por pontes, mar em volta, Aurora ao sul, Verdélia ao norte | **Relevo**: a referência é um arquipélago de **paredões de pedra altos**, platôs e escadas; o Blender é plano, com um anel baixo de pedras. **Densidade**: a referência tem mata fechada e flor em todo canto; o Blender tem muito gramado vazio |
| **Aurora** | É a mais próxima: praça redonda com árvore no meio, laboratório com cúpula ao norte, casas em volta, cais | Laboratório num **terraço mais alto** com escada e muro de arrimo; lago com vitórias-régias a leste; praia e cais com barco a sudoeste; cercas e canteiros em volta de cada casa; as trilhas laranja estão saturadas demais (na referência são terra bege e pedra) |
| **Rota 1** | Trilha que sobe para o norte, lagos, bosques | Uma **trilha principal clara** (hoje são muitos laços iguais); **manchas de capim alto** (onde as criaturas vivem — viram as zonas de spawn); paredões dos dois lados; degraus de pulo |
| **Verdélia** | Praça redonda com fonte, ponte a oeste, saída norte | **É a mais distante:** no Blender são 14 casas iguais em grade, muradas, com gramado vazio. Na referência é uma cidade compacta e orgânica num platô: Centro (telhado vermelho), Mart (azul), **ginásio de telhado verde** ao norte, casas variadas coladas umas nas outras, escadarias, e a oeste o lado selvagem (mata, clareira, lago com cerca) separado por um canal com ponte |

Você já avisou: na imagem do mapa conectado, a área embaixo de Celeste grudada em Verdélia é erro da referência.

### A grama "tipo cabelo" que balança

Na Unreal isso é **grama instanciada** (muitas folhinhas desenhadas de uma vez) com o vento no material, que
fica leve e funciona no celular. O sistema de cabelo da Unreal (Groom) **não** serve para chão: é pesado demais para
o orçamento. Recomendação: lâminas de grama em cartões, densidade por qualidade gráfica, e a grama se abre um pouco
quando o personagem passa.

### Os passos

| # | O que fazer | Situação |
|---|---|---|
| 40 | **Fatia de teste na Unreal** | **Feito (20/10):** L_World01 versão 05 medido (Low 3,5 ms, Epic 7,9 ms); falta a captura do Insights (prompt novo, item 18) |
| 41 | **Aurora + Rota 1 + Verdélia jogáveis** | **Feito (20/10):** início na praia, portas e interiores, professor, enfermeira, Mart, guarda, guardião, treinadores, placas, baú, obstáculos. Faltam copas transparentes e a Rota 2 (prompt novo, itens 12 e 13) |


---

## Para depois (desenho, sem código agora)

- **Ilha dos Ancestrais** e o progresso do mundo (um chefe por vez, morto uma vez só, abre ilhas novas): [ilha-ancestrais.md](gdd/ilha-ancestrais.md).

## Testes que continuam com você

Atualizados no topo de [`testes-pendentes.md`](testes-pendentes.md): só o que ainda não foi testado e não depende
das correções acima. Controle e toque continuam para a rodada que você escolher.
