# Telas do canvas Tamer Online (fonte)

Estas são as telas do canvas de UI como arquivos HTML, para o Claude local ler em vez de inventar o desenho.

## Como usar
- INDEX.md: lista de todas as telas, com o estado (aprovada, com ajuste, descartada).
- telas/: as telas válidas. telas/descartadas/: só para consulta, NÃO implementar.
- Estilo "Modelo A": fundo #0b0f1a, ciano #4ee3ff, dourado #ffcf4a, painéis de vidro. Fontes Teko, Barlow e JetBrains Mono. Os valores exatos estão no bloco <style> de cada arquivo.
- Regra do projeto: criatura, treinador e mapa mostrados na UI são o 3D real do jogo (os desenhos nas telas são só marcadores de lugar).
- Textos: todos viram String Table (en e pt-BR). Ícones: pacote em docs/UI.
- Entradas: teclado+mouse, controle e toque em toda tela (CLAUDE.md, ADR-002).

Para o Claude local: leia INDEX.md, depois o arquivo da tela que for implementar. Os rótulos no HTML são o texto final em português.
