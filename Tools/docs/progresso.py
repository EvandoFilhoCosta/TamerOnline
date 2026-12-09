"""Writes docs/progresso.md: the honest progress panel (one line per chapter of the series, done / total items).

The list below IS the source: edit an item's mark when it changes and run
  python Tools/docs/progresso.py
Marks: 1 = done and working in the game or the pipeline, 0 = not done. "Half done" is 0: nothing is rounded up.
"vis" says whether the player can see or play it today (S = sim, P = parte, N = não, só fundação).
"""
import io
import os

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
DATE = "20/10/2026"
SESSION_STATUS = (
    "20/10 à tarde e à noite (a lista da noite, com o Codex): **surf**, **montaria e voo**, **pesca**, **cabeçada**, a **masmorra** "
    "na ilha a oeste de Verdélia, o **Mercado** (banco e comandos no chat), **cidadania de respawn**, **chat da guilda**, "
    "**painel do grupo**, **megafone dourado** e a **caixa de anúncio pela bolsa**, a **recompensa do Ancestral**, os **ícones de "
    "botão** no aviso de interação, os móveis do Centro, a **grade espacial** dos golpes, os dados da Rota 2 e a medida do "
    "L_World01 com Insights. 197 testes de unidade; os passos da bateria de cada item de rede e movimento, duas vezes cada."
)

# volume -> [(chapter, title, vis, what the player sees today, [(item, done)])]
V = {
    "Volume 0 · Escopo mestre (as 17 fundações)": [
        ("2", "As 17 fundações", "N", "Nada direto: são as regras por baixo de tudo.", [
            ("F1 conta → mundo → personagem (no banco)", 1), ("F1 no jogo (login leva ao personagem)", 1), ("F2 dinheiro int64 em carteira", 1),
            ("F3 item e contêiner únicos", 1), ("F4 recompensa pelo correio", 1), ("F5 ficha completa da criatura", 1), ("F6 camadas de atributo", 1),
            ("F7 HP, MP, esquiva, precisão, velocidade", 1), ("F8 estado em batalha", 1), ("F9 hostilidade", 1), ("F10 crédito de abate", 1),
            ("F11 barramento de eventos", 1), ("F12 capacidades de espécie e de zona", 1), ("F13 camadas de aparência", 1),
            ("F14 relógio, temporadas, resets", 0), ("F15 aleatoriedade no servidor com log", 1), ("F16 direitos e chaves (VIP)", 0), ("F17 papéis de staff", 1)]),
    ],
    "Volume 1 · Plano mestre e fundação (M0–M1)": [
        ("1–8", "Método, oficina, projeto em C++", "N", "Nada direto.", [("Repositório, módulos, build, regras", 1), ("Orçamentos medidos", 1)]),
        ("9", "Framework, câmera, controles", "S", "Andar com teclado, controle e toque; câmera de cima.", [("Teclado e mouse", 1), ("Controle", 1), ("Toque", 1), ("Ícones de botão por plataforma e remapeamento", 0)]),
        ("10", "Rede", "N", "Três jogadores no mesmo servidor.", [("Ações validadas com limite de taxa", 1), ("Relevância pelo corpo", 1)]),
        ("11", "GAS", "P", "Barras de vida e mana.", [("Atributos e camadas", 1), ("Regeneração de vida", 1)]),
        ("12", "O treinador", "S", "Personagem novo com cabelo, roupa e tênis; tela de criação com o modelo girando.", [("Corpo, roupas e tingimento", 1), ("Malha unida no celular", 0)]),
        ("13", "Interação universal", "S", "Placas, baús, NPCs.", [("Foco e interação nos três dispositivos", 1)]),
        ("14", "Checkpoint M1", "N", "", [("Tag v0.1-m1", 1)]),
    ],
    "Volume 2 · Criaturas e combate (M2, M4)": [
        ("1", "Pipeline de criatura no Blender", "N", "", [("Scripts de export e validação", 0), ("Primeira criatura própria", 0)]),
        ("2", "Material-mestre da criatura", "P", "Chama ligada à vida, shiny dourado, piscar ao levar dano.", [("Cor, normal, emissivo, vitalidade", 1), ("Shiny", 1), ("Piscar e sumir", 1), ("Shadow", 1), ("Shiny em 4 cores por máscara", 0)]),
        ("3", "Efeitos (Niagara)", "N", "Marcas no chão com formas simples.", [("Biblioteca Niagara", 1), ("Effect Types", 0), ("Chama em Niagara", 0)]),
        ("4", "Modelo de dados", "N", "", [("Espécie, golpe, ficha por CSV", 1), ("Validador", 1)]),
        ("5", "Uma criatura de ponta a ponta", "P", "Creature004, Creature005 e Creature006 com modelo provisório.", [("No jogo, três clientes", 1), ("20 na tela no preset de celular (S9)", 0), ("Modelo próprio", 0)]),
        ("6", "Parceiro", "S", "Soltar, recolher, seguir, Ficar/Voltar, ataque automático.", [("Soltar, recolher, seguir", 1), ("Ficar / Voltar", 1), ("Ataque básico automático", 1), ("Efeitos de arremesso e raio em Niagara", 0)]),
        ("7", "Combate", "S", "6 golpes, moldes (área, cone, linha), status, poções.", [("Golpes com MP e cooldown", 1), ("Moldes e marca no chão", 1), ("18 tipos", 1), ("3 status", 1), ("Sono, confusão, congelamento (regra e golpes)", 1), ("Ícones de estado na barra de vida", 1), ("Poções", 1), ("Reviver", 1)]),
        ("8", "Selvagens", "S", "Zonas com selvagens que vagam, perseguem e voltam.", [("Spawn por zona e IA", 1), ("Zonas que dormem", 1), ("Grade espacial e 200 selvagens", 1)]),
        ("9", "Variantes", "P", "Líder, shiny, mini-chefe, Capitão Shadow (sem visual próprio).", [("Líder", 1), ("Shiny", 1), ("Mini-chefe e Capitão por contagem", 1), ("Visual do Shadow", 1), ("Giant", 0)]),
        ("10", "Desmaio, corpo, saque", "S", "Corpo fica no chão, janela de saque, dono do abate.", [("Corpo e crédito de abate", 1), ("Janela de saque", 1), ("Auto-loot VIP", 0)]),
        ("11", "Captura", "S", "Bola no corpo desmaiado, 3 tipos de bola, luz verde ou vermelha.", [("Captura com chance por dado", 1), ("Troca do tipo de bola", 1), ("Bolas temáticas", 0)]),
        ("12", "Equipe, evolução, golpes", "S", "barra da equipe, depósito, evolução por pedra, aprimorar golpes, Bestiary.", [("Equipe e depósito", 1), ("Evolução", 1), ("Aprimorar e trocar golpes", 1), ("Bestiary", 1), ("Tela da criatura do canvas (primeira versão)", 1)]),
        ("12b", "XP e níveis", "S", "Derrotar selvagens dá XP; a barra e a pílula de nível estão na tela.", [("XP do treinador com curva até 99", 1), ("XP por abate", 1), ("XP da criatura virando pontos de golpe", 1), ("Aviso de subiu de nível na tela", 1)]),
        ("13", "Laboratório e iniciais", "S", "Entre no laboratório pela porta, fale com o professor e escolha entre três; o rival está lá e diz qual pegou.", [("Escolha do inicial", 1), ("Laboratório como interior", 1), ("Rival como personagem", 1), ("Luta com o rival e com treinadores do mapa", 1)]),
        ("14", "Montaria, surf, voo", "N", "", [("Base de capacidades (F12)", 1), ("Montaria", 1), ("Surf", 1), ("Voo", 1)]),
        ("15", "Formas, aprimoramento, ovos", "N", "", [("Formas", 0), ("Aprimoramento", 0), ("Ovos", 0), ("Mega evolução", 0)]),
        ("16", "Checkpoint M4", "N", "", [("Testes manuais certificados e tag", 0)]),
    ],
    "Volume 3 · Mundo, cidade e vida (M6–M8)": [
        ("1–3", "Kit de mapa, andares, luz", "P", "Um primeiro mapa de blocos (L_Starter) com vila, rota, lago e floresta; clima por bioma.", [("Clima por bioma", 1), ("Primeiro mapa jogável (blocos)", 1), ("Mapa com arte final", 0), ("Andares e tetos que somem", 0)]),
        ("4", "A primeira cidade", "P", "Vila com cura, depósito, loja e o professor.", [("Vila com cura, depósito e renascimento", 1), ("Loja", 1), ("Laboratório e casa com interior e portas", 1), ("Centro de cura como prédio", 1)]),
        ("5", "NPCs e diálogo", "S", "Todo NPC da vila conversa; o curandeiro pergunta antes de curar; placas.", [("NPC que cura e NPC de depósito", 1), ("Caixa de escolha com respostas", 1), ("Diálogo guiado por dado", 1), ("Voz e retrato na caixa", 0)]),
        ("6", "Vozes e idiomas", "S", "O jogo abre em português; a tela de login troca para inglês e volta.", [("Todo texto em String Table", 1), ("pt-BR", 1), ("Fontes do canvas", 1), ("Vozes", 0)]),
        ("7", "Itens", "S", "Mochila, mochilas extras, depósito, correio.", [("Itens, pilhas, vínculo", 1), ("Usar item", 1), ("Arrastar e soltar, ícones", 1)]),
        ("8", "Economia e lojas", "P", "Comprar e vender poções e bolas no Mart da vila.", [("Carteira", 1), ("Loja de NPC", 1), ("Troca entre dois jogadores", 1), ("Loja de jogador", 1)]),
        ("9", "Missões", "P", "Missões e conquistas por dado, com rastreador e recompensa; falta o diário, o baú de escolha e o rival.", [("Baú uma vez por personagem", 1), ("Missões com rastreador", 1), ("Diário de missões e baú de escolha", 1), ("Cutscenes", 0)]),
        ("10–11", "Masmorras, casas", "N", "", [("Masmorra: entrada com dificuldade, ondas, chefe, você controla a criatura", 1), ("Masmorra: cubos, passos de crescimento e energia", 1), ("Masmorra: uma por elemento (de teste)", 1), ("Masmorra: sala própria", 0), ("Casas", 0)]),
        ("12", "Social", "P", "Emotes do treinador e da criatura.", [("Emotes", 1), ("Chat (perto, mundo, grupo, privado)", 1), ("Grupo de 4 com XP dividida e painel", 1), ("Banco social (amigos, bloqueio, chat guardado)", 1), ("Lista de amigos no jogo (aba Amigos; falta rodar com conta)", 0)]),
        ("13", "A interface completa", "P", "HUD aproximada da tela 2.1 com acabamento (anel liso, pizza, ícones, itens rápidos), barra da equipe com ícones, minimapa e avisos; menus ainda são listas.", [("HUD provisória (barras, golpes, barra da equipe)", 1), ("Telas de conta", 1), ("HUD do canvas: barra de golpes, orbe e barra da equipe", 1), ("HUD do canvas: arco de vida, letras do controle, XP, nível e subiu de nível", 1), ("HUD do canvas: minimapa, nome da zona, botões de sistema, estados, avisos e anúncio do servidor", 1), ("HUD do canvas: números de dano e cura, aviso de interação, saque, itens rápidos", 1), ("HUD do canvas: megafones (simples e da região)", 1), ("HUD do canvas: botão sobre o alvo e painel do grupo", 0), ("Menu Start e Bestiary do canvas", 1), ("Mochila em grade, tela da criatura e depósito de criaturas (primeira versão)", 1), ("Mochila: dividir pilha e arrastar; criatura: apelido, módulos", 0), ("Mapa e rodas do canvas", 0), ("Menu de opções (qualidade, idioma, tremor)", 1), ("Opções: volumes e tamanho da interface aplicados", 1)]),
        ("14", "Habilidades de campo, pesca", "N", "", [("Obstáculos de campo: cortar e quebrar pedra", 1), ("Cabeçada", 1), ("Pesca", 1)]),
        ("15–16", "Guilda, rankings, PvP, ginásios, eventos", "N", "", [("Guilda", 0), ("Rankings e PvP", 0), ("Eventos e passe", 0), ("Conquistas", 1)]),
    ],
    "Volume 4 · Servidor, escala e lançamento (M5, M10, M11)": [
        ("1", "Arquitetura do backend", "N", "", [("Tabelas com RLS e as portas", 1), ("Edge Functions", 0)]),
        ("2", "Contas, login, personagens", "S", "O jogo abre no login; \"Jogar\" leva ao servidor e você nasce com o nome do personagem.", [("Banco: conta, personagem, ticket", 1), ("Jogo: login e telas", 1), ("Entrar no servidor com o ticket", 1), ("Uma sessão por conta no jogo", 1)]),
        ("3", "Persistência", "S", "Fechou e voltou: criaturas, itens, dinheiro, Bestiary e lugar estão lá.", [("Tabelas de criaturas, itens, correio", 1), ("Carregar e salvar", 1), ("Captura salva na hora", 1), ("Correio e registros de baú salvos", 1), ("Versão do formato de salvamento", 1)]),
        ("4–5", "Servidor dedicado, regiões, canais", "N", "", [("Servidor dedicado no editor", 1), ("Build Linux", 0), ("Canais e fila", 0)]),
        ("6", "Teste de carga", "N", "", [("Bateria com 3 robôs", 1), ("60 jogadores e 200 selvagens", 0)]),
        ("7", "Segurança", "N", "", [("Servidor autoritativo e limite de taxa", 1), ("Detecção e expulsão", 0)]),
        ("8", "VIP e premium", "N", "", [("Saldo premium", 0), ("Loja", 0)]),
        ("9", "Mobile", "P", "Controles de toque na prévia.", [("Controles de toque", 1), ("Build Android", 0)]),
        ("10–15", "Otimização, telemetria, launcher, staff, portfólio, VS 1.0", "N", "", [("Capturas de desempenho por etapa", 1), ("Papéis de staff", 1), ("Telemetria", 0), ("Launcher", 0), ("Portfólio", 0), ("Vertical Slice 1.0", 0)]),
    ],
}
PLAYABLE = [
    "Andar com teclado, controle ou toque, com a câmera de cima, em **dois mapas**: o de testes (L_Dev) e o **L_Starter** (vila, rota, lago, floresta).",
    "Soltar a sua criatura, mandá-la ficar, voltar e atacar; ela continua batendo sozinha no alvo.",
    "Lutar com **6 golpes** na barra (alvo único, área, cone, linha, em si mesmo), com tipos, status e erro.",
    "**Começar do zero:** personagem novo sem criatura, o professor oferece Creature001, Creature004 ou Creature007, e só então o portão da vila deixa sair.",
    "Enfrentar selvagens que vagam, perseguem e desistem (seis espécies novas na rota); Líderes, mini-chefes e o Capitão Shadow. Na vila ninguém te ataca.",
    "Derrotar, **saquear** pela janela de saque e **capturar** com três tipos de bola (a bola acende verde ou vermelha).",
    "Evoluir por pedra, trocar e **aprimorar golpes** no painel, ver a **Bestiary**, guardar criaturas no depósito.",
    "Mochila com mochilas extras, depósito de itens, correio de recompensas, poções.",
    "**Comprar e vender na loja da vila** (poções e bolas) com o dinheiro do saque.",
    "**Jogar em português** (padrão) ou em inglês, com as fontes do desenho.",
    "**Ganhar XP e subir de nível** derrotando selvagens (a barra de XP e o nível aparecem embaixo, à esquerda).",
    "**Entrar em casas:** o laboratório e a casa da mãe têm interior, com porta; todo NPC da vila conversa (o curandeiro pergunta antes de curar) e há placas.",
    "**Criar o seu personagem** numa tela própria: homem ou mulher, tom de pele, penteado, cor do cabelo e roupa inicial, com o modelo girando (o personagem novo aparece no PC que tem o pacote); emotes do treinador e da criatura.",
    "**Entrar no jogo como num jogo de verdade:** abre na tela de login, você escolhe o personagem, aperta Jogar e nasce no mundo com o nome dele.",
    "**Tudo fica salvo:** criaturas, itens, dinheiro, Bestiary e o lugar onde você parou (a criatura capturada é salva na hora).",
    "Jogar a três no mesmo servidor, com atraso de rede, sem um ver a mochila ou a Bestiary do outro.",
]
NOT_YET = [
    "Da HUD do canvas falta o botão sobre o alvo; as teclas ainda não se remapeiam.",
    "Guilda, correio e ranking existem no banco e no cliente (e o chat da guilda), mas não têm tela; o Mercado é por comando no chat.",
    "Nomes de espécies e de golpes continuam em inglês (são nomes próprios até você decidir traduzir).",
    "As criaturas são 15 (três linhas de inicial e seis selvagens), com modelos provisórios que não podem ser publicados.",
    "O mapa novo é de blocos e cores, sem arte final.",
]


def pct(done, total):
    return int(100 * done / total)  # truncated: never rounded up


def write_readme_panel(progress):
    """The README's panel is the top of docs/progresso.md (summary, what is playable, what is missing)."""
    path = os.path.join(ROOT, "README.md")
    readme = io.open(path, encoding="utf-8", newline="").read()
    nl = "\r\n" if "\r\n" in readme else "\n"
    start = readme.index("## 📚 Painel de progresso (honesto)")
    end = readme.index(nl + "## ", start + 4) + len(nl)
    panel = progress[progress.index("## Resumo"):progress.index("## Volume 0")]
    panel = panel.replace("## Resumo", "### Quanto está feito").replace("## O que você consegue jogar hoje", "### O que você consegue jogar hoje")
    panel = panel.replace("## O que um jogador ainda NÃO encontra", "### O que um jogador ainda NÃO encontra")
    text = ("## 📚 Painel de progresso (honesto)\n\n"
            "Capítulo por capítulo, com o que falta em cada um: [docs/progresso.md](docs/progresso.md) (gerado por\n"
            "`Tools/docs/progresso.py`; meio feito conta como não feito e o percentual nunca é arredondado para cima).\n\n"
            + panel.rstrip() + "\n\n").replace("\n", nl)
    io.open(path, "w", encoding="utf-8", newline="").write(readme[:start] + text + readme[end:])


def main():
    out = ["# Progresso honesto", "",
           f"Atualizado em {DATE} por `Tools/docs/progresso.py` (a lista de itens está nesse arquivo: muda lá, roda de novo).",
           "**Como ler:** cada capítulo da série tem os seus itens principais; um item só conta quando está feito e funcionando.",
           "Meio feito conta como não feito, e o percentual é truncado (nunca arredondado para cima).",
           "\"Dá para ver?\" diz se você consegue ver ou jogar aquilo hoje: **Sim**, **Parte** ou **Não** (só fundação).", ""]
    grand_done = grand_total = 0
    summary = []
    body = []
    for volume, chapters in V.items():
        v_done = v_total = 0
        rows = []
        for chapter, title, vis, sees, items in chapters:
            done, total = sum(mark for _, mark in items), len(items)
            v_done += done
            v_total += total
            missing = "; ".join(name for name, mark in items if not mark) or "nada"
            seen = {"S": "Sim", "P": "Parte", "N": "Não"}[vis]
            rows.append(f"| {chapter} | {title} | {done}/{total} | **{pct(done, total)} %** | {seen} | {sees or '—'} | {missing} |")
        grand_done += v_done
        grand_total += v_total
        summary.append((volume, v_done, v_total))
        body += [f"## {volume}: {v_done} de {v_total} itens ({pct(v_done, v_total)} %)", "",
                 "| Cap. | Assunto | Feito | % | Dá para ver? | O que você vê hoje | O que falta |", "|---|---|---|---|---|---|---|"] + rows + [""]
    out += ["## Resumo", "", SESSION_STATUS, "", "| Volume | Itens feitos | % |", "|---|---|---|"]
    out += [f"| {volume} | {done} de {total} | **{pct(done, total)} %** |" for volume, done, total in summary]
    out += [f"| **Tudo** | **{grand_done} de {grand_total}** | **{pct(grand_done, grand_total)} %** |", "",
            "O número geral engana para os dois lados: os volumes 0 e 1 são fundação (quase prontos e invisíveis); o volume 3, onde",
            "está quase tudo o que um jogador chama de \"jogo\" (cidade, missões, social, interface), é o mais atrasado.", "",
            "## O que você consegue jogar hoje", ""]
    out += [f"{index}. {line}" for index, line in enumerate(PLAYABLE, 1)]
    out += ["", "## O que um jogador ainda NÃO encontra", ""] + [f"- {line}" for line in NOT_YET] + [""] + body
    io.open(os.path.join(ROOT, "docs", "progresso.md"), "w", encoding="utf-8", newline="\n").write("\n".join(out))
    write_readme_panel("\n".join(out))
    print(f"[PT] docs/progresso.md: {grand_done} of {grand_total} items ({pct(grand_done, grand_total)} %)")
    for volume, done, total in summary:
        print(f"[PT]   {volume}: {done}/{total} ({pct(done, total)} %)")


if __name__ == "__main__":
    main()
