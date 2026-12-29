"""Testes do PowerLoop. O publicar.py roda estes testes antes de publicar e para se algum falhar.

Uso (na pasta do PowerLoop):
    python testes/testar.py                       testa o programa compilado em build
    python testes/testar.py --zip dist/X.zip      testa o programa que está no pacote (é o que o publicar.py faz)
    python testes/testar.py --so tela             só uma parte: som, tela ou imagem (pode juntar: --so som,tela)
    python testes/testar.py --aceitar som         o resultado de agora vira a referência (som, imagem ou tudo).
                                                  Usar só quando a mudança foi feita de propósito.

O que confere:
    pacote   a versão do programa é a do CMakeLists.txt e a tela embutida é a da pasta ui
    som      pedais, voz, afinador, bateria, loop e atalhos do Windows; os sons precisam sair idênticos aos da referência
    salvos   loops e sons guardados por versões anteriores abrem igual
    tela     cliques, teclas e comandos; encaixe e área de toque em 25 tamanhos de janela, em pé e deitada
    imagem   a tela principal e as janelas, comparadas com a referência

Usa o Edge sem janela e o Pillow (pip install pillow). Nada do que está salvo no PC é lido ou alterado.
Tudo roda em uma área de trabalho separada (escondido.py): nenhuma janela aparece na tela nem pega o teclado.
"""
import ctypes
import hashlib
import http.server
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time
import wave
import zipfile

from escondido import esconder

sys.stdout.reconfigure(encoding="utf-8", errors="replace", line_buffering=True)
AQUI = os.path.dirname(os.path.abspath(__file__))
PASTA = os.path.dirname(AQUI)
UI = os.path.join(PASTA, "ui")
REF = os.path.join(AQUI, "referencia")
SAIDA = os.path.join(PASTA, "dist", "testes")

# em todos, nada pode ficar cortado, sobreposto ou fora da janela. 864 × 1536 é a tela vertical do Ric; 1366 × 688, a de um notebook com a barra de tarefas
TAMANHOS = [(2560, 1440), (1920, 1080), (1600, 960), (1440, 900), (1366, 768), (1366, 688), (1280, 800), (1280, 720), (1200, 1920), (1180, 820), (1080, 1920), (1024, 768), (864, 1536), (915, 412), (844, 390), (820, 1180), (768, 1024), (760, 900), (650, 900), (640, 900), (500, 520), (430, 932), (412, 915), (390, 844), (360, 640)]
PAGINAS = ("palco", "timbre", "loops", "ritmo", "voz", "presets", "presets:setups", "pedais:meus", "pedais:catalogo", "biblioteca:loops", "biblioteca:gravadas", "biblioteca:musicas", "estudio", "ajustes:audio", "ajustes:transmissao", "ajustes:desempenho", "ajustes:atalhos", "ajustes:sobre", "ajuda")
JANELAS = ("afinador", "sincronia", "corte", "instrumento", "inicio:1", "licencas", "salvar", "salvar:2", "feedback", "menu")
quadros = lambda quais, w, h: [(f"salvos=presets&cena=cheia&abrir={a}", w, h) for a in quais]
IMAGENS = {
    "pedais": (5760, 4500, [("salvos=0.3.1&cena=cheia&abrir=timbre:" + p, 1440, 900) for p in ("gate", "wah", "comp", "fuzz", "solo", "dist", "sat", "chorus", "eco", "delay", "rev", "amp", "oitavas", "phaser", "flanger", "tremolo", "boost", "blues", "hard")]),
    "computador": (5760, 4500, quadros(PAGINAS, 1440, 900) + [("salvos=novo&abrir=presets", 1440, 900)]),
    "janelas": (2880, 4500, quadros(JANELAS, 1440, 900)),
    "vertical": (3456, 1536, quadros(PAGINAS[:3] + ("ritmo",), 864, 1536)),
    "tablet": (3280, 1180, quadros(("timbre", "presets", "ajustes:audio", "corte"), 820, 1180)),
    "celular-deitado": (3376, 780, quadros(("palco", "timbre", "loops", "ritmo", "voz", "presets", "ajustes:audio", "afinador"), 844, 390)),
    "celular": (3120, 2532, quadros((*PAGINAS[:6], "pedais:meus", "pedais:catalogo", "biblioteca:loops", "estudio", "mais", *JANELAS[:3], "ajustes:atalhos", "ajustes:audio", "ajuda", "inicio:1"), 390, 844)),
}
ESCALAS = [(1920, 1080, 150), (1440, 900, 125), (1366, 768, 150), (1280, 720, 80), (864, 1536, 125), (390, 844, 90), (760, 900, 150), (500, 520, 150), (390, 844, 125)]      # com o tamanho da interface, em %
GRUPOS = ("deitado", "em-pe", "tamanhos-1", "tamanhos-2")      # um navegador para cada, ao mesmo tempo
TEXTOS = ["10-voz.txt", "11-ponte.txt", "12-faixa-voz.txt", "13-pedais.txt", "14-afinador.txt", "15-tom.txt", "19-loops-antigos.txt"]

ESPERA = 150      # segundos; com o computador livre, tudo leva uns 10
falhas, aceitar = [], set()


def confere(nome, certo, obs=""):
    print(("  ok      " if certo else "  FALHOU  ") + nome + (f"  [{obs}]" if obs and not certo else ""))
    if not certo:
        falhas.append(nome)
    return certo


def ler_json(nome, padrao):
    p = os.path.join(REF, nome)
    return json.load(open(p, encoding="utf-8")) if os.path.isfile(p) else padrao


def gravar_json(nome, dado):
    os.makedirs(REF, exist_ok=True)
    with open(os.path.join(REF, nome), "w", encoding="utf-8", newline="\n") as f:
        json.dump(dado, f, ensure_ascii=False, indent=1)
        f.write("\n")


def versao():
    cm = open(os.path.join(PASTA, "CMakeLists.txt"), encoding="utf-8").read()
    v = re.search(r"project\(PowerLoop VERSION ([0-9.]+)", cm).group(1)
    t = re.search(r'set\(POWERLOOP_TESTE "([^"]*)"\)', cm).group(1)
    return v + ("-" + t if t else "")


def valores_de_fabrica():
    """Os nomes e os valores iniciais dos parâmetros, como estão no motor (Corrente.h)."""
    s = open(os.path.join(PASTA, "Source", "motor", "Corrente.h"), encoding="utf-8").read()
    nomes = re.findall(r'"([^"]+)"', re.search(r"static const char\* names\[\] = \{(.*?)\};", s, re.S).group(1))
    bloco = re.sub(r"//[^\n]*", "", re.search(r"const float defaults\[numParams\] = \{(.*?)\};", s, re.S).group(1))
    valores = [float(x) for x in re.findall(r"-?\d+(?:\.\d+)?", bloco)]
    assert len(nomes) == len(valores), "Corrente.h: quantidade de nomes e de valores diferente"
    return {n: int(v) if v == int(v) else v for n, v in zip(nomes, valores)}


# ---------- organização da tela: o que não pode se misturar ----------
def testar_organizacao():
    print("\nOrganização")
    arqs = [os.path.join(r, a) for r, _, x in os.walk(UI) for a in x]
    nomes = [os.path.basename(a) for a in arqs]
    confere("nenhum arquivo com nome repetido", len(nomes) == len(set(nomes)), ", ".join(sorted({n for n in nomes if nomes.count(n) > 1})))
    soltas = []
    for a in arqs:
        if os.path.basename(a) == "cores.css":
            continue
        for i, linha in enumerate(open(a, encoding="utf-8"), 1):
            for c in re.findall(r"#[0-9a-fA-F]{3,8}\b|rgba?\([^)]*\)", linha):
                if not re.match(r"rgba\((0, ?0, ?0|255, ?255, ?255),", c):
                    soltas.append(f"{os.path.relpath(a, UI)}:{i} {c}")
    confere("toda cor está em aparencia/cores.css", not soltas, "; ".join(soltas[:5]))
    presos = [f"{os.path.basename(a)}:{i}" for a in arqs if a.endswith(".css") for i, linha in enumerate(open(a, encoding="utf-8"), 1) if ":hover" in linha and "@media (hover: hover)" not in linha]
    confere("a cor ao passar o mouse não fica presa no toque", not presos, ", ".join(presos[:8]))
    css = "".join(open(a, encoding="utf-8").read() for a in arqs if a.endswith((".css", ".js", ".html")))
    criadas, usadas = set(re.findall(r"(--[\w-]+)\s*:", css)) | set(re.findall(r'setProperty\("(--[\w-]+)"', css)), set(re.findall(r"var\((--[\w-]+)", css))
    confere("toda cor e medida usada existe", not usadas - criadas, ", ".join(sorted(usadas - criadas)))
    textos = open(os.path.join(UI, "aparencia", "textos.js"), encoding="utf-8").read()
    codigos = set(re.findall(r'aviso \((?:[^;"]*\? )?"([^"]+)"', open(os.path.join(PASTA, "Source", "Main.cpp"), encoding="utf-8").read())) | set(re.findall(r'aviso \([^;]*: "([^"]+)"\)', open(os.path.join(PASTA, "Source", "Main.cpp"), encoding="utf-8").read()))
    codigos |= set(re.findall(r'"(backup-[a-z-]+[a-z])"', open(os.path.join(PASTA, "Source", "Backup.h"), encoding="utf-8").read()))
    confere("todo aviso do programa tem texto", len(codigos) > 5 and all(f'"{c}":' in textos for c in codigos), ", ".join(c for c in codigos if f'"{c}":' not in textos))


# ---------- pacote ----------
def testar_pacote(exe):
    print("\nPacote")
    dados = open(exe, "rb").read()
    for raiz, _, arqs in os.walk(UI):
        for a in arqs:
            p = os.path.join(raiz, a)
            confere(f"tela embutida igual à da pasta: {os.path.relpath(p, UI)}", open(p, "rb").read() in dados, "compilar de novo")
    for a in ("geist.woff2", "geist-licenca.txt", "licencas.json"):
        confere(f"{a} dentro do programa", open(os.path.join(PASTA, "assets", a), "rb").read() in dados)
    confere("sem caminhos de teste no programa", b"scratchpad" not in dados)


# ---------- as janelas de abrir e salvar do Windows, confirmadas pelo teste. janelas: { título: arquivo a digitar, ou None } ----------
def confirmar_janelas(janelas, vistas, fim):
    u = ctypes.windll.user32
    u.GetDlgItem.restype = ctypes.c_void_p
    tipo = ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)

    def olha(janela, _):
        classe, titulo = ctypes.create_unicode_buffer(64), ctypes.create_unicode_buffer(200)
        u.GetClassNameW(ctypes.c_void_p(janela), classe, 64)
        u.GetWindowTextW(ctypes.c_void_p(janela), titulo, 200)
        if classe.value == "#32770" and titulo.value in janelas and u.IsWindowVisible(ctypes.c_void_p(janela)):
            if titulo.value not in vistas:
                vistas.append(titulo.value)
                if janelas[titulo.value]:
                    u.SendMessageW(ctypes.c_void_p(u.GetDlgItem(ctypes.c_void_p(janela), 1148)), 0x000C, None, ctypes.c_wchar_p(janelas[titulo.value]))      # WM_SETTEXT, nome do arquivo
                    return True
            u.PostMessageW(ctypes.c_void_p(janela), 0x0111, ctypes.c_void_p(1), None)      # WM_COMMAND, botão padrão (Salvar)
        return True

    while not fim.wait(0.3):
        u.EnumWindows(tipo(olha), None)


# ---------- a tela dentro do programa, em uma pasta separada e sem abrir os aparelhos de som ----------
def testar_programa(exe, tmp):
    print("\nPrograma")
    pasta = os.path.join(tmp, "programa")
    with zipfile.ZipFile(os.path.join(AQUI, "dados", "loops-antigos.zip")) as z:
        z.extractall(os.path.join(pasta, "Loops"))
    os.makedirs(os.path.join(pasta, "dados"))
    with open(os.path.join(pasta, "dados", "atalhos.json"), "w") as f:
        f.write('{"play1": "KeyQ"}')

    def rodar(vez, abrir=lambda linha: subprocess.run(linha, timeout=40)):
        r = os.path.join(pasta, "resultado.txt")
        if os.path.isfile(r):
            os.remove(r)
        js = open(os.path.join(AQUI, "tela", "no-programa.js"), encoding="utf-8").read().replace("VEZ", str(vez))
        if vez == 3:
            js = "// com aparelhos\n" + js
        with open(os.path.join(pasta, "roteiro.js"), "w", encoding="utf-8") as f:
            f.write(js)
        try:
            abrir(f'"{exe}" --teste-tela "{pasta}"')
        except subprocess.TimeoutExpired:
            return ["o programa não fechou"]
        return json.loads(open(r, encoding="utf-8-sig").read()) if os.path.isfile(r) and open(r, encoding="utf-8-sig").read(1) == "[" else ["sem resultado"]

    vistas, fim = [], threading.Event()
    threading.Thread(target=confirmar_janelas, args=({"Exportar preset": None, "Importar presets": os.path.join(pasta, "Do teste.powerpreset"), "Exportar loop": None, "Pasta de destino": None}, vistas, fim), daemon=True).start()
    confere("abre, toca nos botões, exporta e importa um preset, salva, abre e exporta um loop", *(lambda f: (not f, "; ".join(f)))(rodar(1)))
    fim.set()
    hoje = time.strftime("%Y-%m-%d")
    copia = os.path.join(pasta, f"PowerLoop {hoje}.powerbackup")
    vistas2, fim = [], threading.Event()
    threading.Thread(target=confirmar_janelas, args=({"Salvar diagnóstico": None, "Exportar backup": None, "Restaurar backup": copia}, vistas2, fim), daemon=True).start()

    def wav(*nome):
        p = os.path.join(pasta, *nome)
        if not os.path.isfile(p):
            return None
        with wave.open(p, "rb") as w:
            return w.getnchannels(), w.getsampwidth() * 8, round(w.getnframes() / w.getframerate(), 2)
    lp = json.load(open(os.path.join(pasta, "Loops", "0.2.12 aparado", "projeto.json"), encoding="utf-8"))["loop"]
    quer = (2, 24, round((lp["len"] - sum(b - a for a, b in lp["aparos"])) / lp["taxa"], 2))
    separados = sorted(os.listdir(os.path.join(pasta, "0.2.12 aparado"))) if os.path.isdir(os.path.join(pasta, "0.2.12 aparado")) else []
    tem = [wav("0.2.12 aparado.wav")] + [wav("0.2.12 aparado", a) for a in separados]
    confere("exportação em WAV de 24 bits, com o tamanho do loop", vistas == ["Exportar preset", "Importar presets", "Exportar loop", "Pasta de destino"] and len(separados) == 3 and all(x == quer for x in tem), f"janelas {vistas}, arquivos {separados}, {tem}, esperado {quer}")
    confere("aberto de novo, tudo volta como estava; exporta e restaura um backup", *(lambda f: (not f, "; ".join(f)))(rodar(2)))
    fim.set()
    dentro = sorted(zipfile.ZipFile(copia).namelist()) if os.path.isfile(copia) else []
    confere("backup com os dados e os loops, sem sobras na pasta", {"powerloop.json", "dados/predefinicoes.json", "dados/atual.json", "loops/Última sessão/projeto.json", "loops/Última sessão/faixa-1.wav"} <= set(dentro) and zipfile.ZipFile(copia).testzip() is None and not os.path.exists(os.path.join(pasta, "restaurando")), str(dentro)[:300])
    diag = os.path.join(pasta, f"PowerLoop diagnóstico {hoje}.txt")
    diag = open(diag, encoding="utf-8-sig").read() if os.path.isfile(diag) else ""
    confere("diagnóstico com versão, som e registro, sem a pasta da pessoa", diag.startswith(f"PowerLoop {versao()}") and "Áudio" in diag and "registro.txt" in diag and "PowerLoop fechado" in diag and os.path.expanduser("~").lower() not in diag.lower(), diag[:200])
    confere("abre os aparelhos de som do computador (com volume zero)", *(lambda f: (not f, "; ".join(f)))(rodar(3)))
    def faixas(nome):
        p = os.path.join(pasta, "Loops", nome, "projeto.json")
        return [f.get("mudo") for f in json.load(open(p, encoding="utf-8"))["faixas"] if f.get("arquivo") and os.path.getsize(os.path.join(pasta, "Loops", nome, f["arquivo"])) > 1000] if os.path.isfile(p) else None
    confere("gravação por salvar guardada sozinha, uma só", (faixas("Última sessão"), faixas("Sessão anterior")) == ([True, False], None), f"{faixas('Última sessão')} {faixas('Sessão anterior')}")
    fichas = [json.load(open(os.path.join(pasta, "Loops", n, "projeto.json"), encoding="utf-8")) for n in ("Última sessão",)]
    confere("loops salvos com identificação e hora", all(re.fullmatch(r"[0-9a-f-]{36}", f.get("id") or "") and abs(f.get("salvo", 0) / 1000 - time.time()) < 600 for f in fichas), str([(f.get("id"), f.get("salvo")) for f in fichas]))
    depois_do_x = []

    def com_x(linha):      # WM_CLOSE na janela do teste, como o X. A tela pergunta, o roteiro responde Não salvar e o programa fecha
        p, u, dono = subprocess.Popen(linha), ctypes.windll.user32, ctypes.c_ulong()

        def olha(janela, _):
            u.GetWindowThreadProcessId(ctypes.c_void_p(janela), ctypes.byref(dono))
            titulo = ctypes.create_unicode_buffer(64)
            u.GetWindowTextW(ctypes.c_void_p(janela), titulo, 64)
            if dono.value == p.pid and titulo.value == "PowerLoop" and u.IsWindowVisible(ctypes.c_void_p(janela)):
                u.PostMessageW(ctypes.c_void_p(janela), 0x0010, None, None)
            return True
        time.sleep(5)
        u.EnumWindows(ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)(olha), None)
        time.sleep(1)
        depois_do_x.append(p.poll() is None)
        p.wait(40)
    rodar(4, com_x)
    r = os.path.join(pasta, "resultado.txt")
    confere("fechar no X: pede o nome, e Não salvar fecha sem deixar cópia", depois_do_x == [True] and not os.path.isfile(r) and faixas("Última sessão") is None, f"aberto depois do X: {depois_do_x}, cópia {faixas('Última sessão')}, " + (open(r, encoding="utf-8-sig").read()[:200] if os.path.isfile(r) else ""))
    reg = os.path.join(pasta, "registro.txt")
    linhas = open(reg, encoding="utf-8-sig").read().splitlines() if os.path.isfile(reg) else []
    falta = [x for x in (f"PowerLoop {versao()} aberto", "PowerLoop fechado", "Tela: erro de teste (teste.js:7)", "Som ligado: ") if not any(x in y for y in linhas)]
    outros = [x for x in linhas if not re.search(r"aberto  \||PowerLoop fechado|erro de teste|Som ligado: |Sincronia medida: ", x)]
    confere("registro de erros: anota abertura, fechamento, som e erros da tela", not falta, "falta: " + "; ".join(falta))
    queda = os.path.join(tmp, "queda")
    subprocess.run(f'"{exe}" --teste-cair "{queda}"', timeout=30)
    caiu = open(os.path.join(queda, "registro.txt"), encoding="utf-8-sig").read() if os.path.isfile(os.path.join(queda, "registro.txt")) else ""
    confere("queda do programa anotada, com o lugar", "Fechou com erro c0000005 em PowerLoop+0x" in caiu, caiu[:200])
    confere("nenhum erro no registro", not outros, "; ".join(outros[:4]))


def dos_plugins(campo):
    """Os pedais ou os presets de todos os plugins da pasta plugins."""
    pasta = os.path.join(PASTA, "plugins")
    return [x for a in sorted(os.listdir(pasta)) if a.endswith(".json") and a != "catalogo.json" for x in json.load(open(os.path.join(pasta, a), encoding="utf-8"))[campo]]


def presets_de_fabrica(arquivo="presets-de-fabrica.js"):
    """A lista de ui/estado/presets-de-fabrica.js (ou de pedais-de-receita.js), que é JSON entre os colchetes de fora."""
    t = open(os.path.join(UI, "estado", arquivo), encoding="utf-8").read()
    t = t[t.index("= [") + 2:t.rindex("]") + 1]
    json.loads(t)
    return t


# ---------- som, loop e arquivos antigos ----------
def testar_som(exe, tmp):
    print("\nSom")
    pasta = os.path.join(tmp, "som")
    with zipfile.ZipFile(os.path.join(AQUI, "dados", "loops-antigos.zip")) as z:
        z.extractall(os.path.join(pasta, "loops-antigos"))
    with open(os.path.join(pasta, "presets.json"), "w", encoding="utf-8") as f:
        json.dump(json.loads(presets_de_fabrica()) + dos_plugins("presets"), f)
    with open(os.path.join(pasta, "receitas.json"), "w", encoding="utf-8") as f:
        json.dump(json.loads(presets_de_fabrica("pedais-de-receita.js")) + dos_plugins("pedais"), f)
    try:
        subprocess.run(f'"{exe}" --teste-som "{pasta}"', timeout=120)
    except subprocess.TimeoutExpired:
        return confere("o teste interno terminou", False, "passou de 120 s")

    def txt(nome):
        p = os.path.join(pasta, nome)
        return open(p, encoding="utf-8-sig").read().strip().replace("\r\n", "\n") if os.path.isfile(p) else ""

    confere("versão do programa", txt("0-versao.txt") == versao(), f"{txt('0-versao.txt') or 'nenhuma'}, no CMakeLists.txt {versao()}")
    for nome, arq in (("loop station", "17-loop.txt"), ("pedais em estéreo", "18-pedais-estereo.txt"), ("dados salvos e cópias de segurança", "20-dados.txt"), ("saída limpa, botões suaves, proteções e calibração", "21-correcoes.txt"), ("backup, restauração e diagnóstico", "22-backup.txt"), ("presets de fábrica e dos plugins com o mesmo volume", "23-presets.txt")):
        t = txt(arq)
        confere(nome, t.endswith("TUDO CERTO"), "; ".join(re.findall(r"^FALHOU (.*)$", t, re.M)) or "sem resultado")
    confere("atalhos globais do Windows", re.search(r"recusadas: nenhuma \| disparou: (teste|teclas simuladas bloqueadas)$", txt("16-atalhos.txt")), txt("16-atalhos.txt")[-90:])

    agora = {"sons": {a: hashlib.sha256(open(os.path.join(pasta, a), "rb").read()).hexdigest() for a in sorted(os.listdir(pasta)) if a.endswith(".wav")},
             "textos": {a: txt(a).split("\n") for a in TEXTOS}}
    if aceitar & {"som", "tudo"}:
        gravar_json("som.json", agora)
    ref = ler_json("som.json", {"sons": {}, "textos": {}})
    dif = sorted(a for a in set(agora["sons"]) | set(ref["sons"]) if agora["sons"].get(a) != ref["sons"].get(a))
    confere(f"{len(ref['sons'])} sons idênticos aos da referência", bool(ref["sons"]) and not dif, ", ".join(dif))
    for a in TEXTOS:
        x, y = agora["textos"][a], ref["textos"].get(a, [])
        confere("loops de versões anteriores" if a.startswith("19") else f"medidas de {a[3:-4]}", x == y and x != [""],
                " / ".join(f"veio {p!r}, era {q!r}" for p, q in zip(x, y) if p != q)[:300] or f"{len(x)} linhas, eram {len(y)}")


# ---------- tela ----------
class Servidor(http.server.ThreadingHTTPServer):
    daemon_threads = True
    request_queue_size = 128      # quatro Edges pedindo arquivos ao mesmo tempo

    def __init__(self):
        super().__init__(("127.0.0.1", 0), Pedido)
        self.resultados, self.chegou = {}, {n: threading.Event() for n in (*GRUPOS, *IMAGENS)}
        self.fabrica = json.dumps(valores_de_fabrica()).encode()
        self.url = f"http://127.0.0.1:{self.server_address[1]}"


class Pedido(http.server.BaseHTTPRequestHandler):
    TIPOS = {".html": "text/html", ".js": "text/javascript", ".css": "text/css", ".png": "image/png", ".svg": "image/svg+xml", ".json": "application/json", ".woff2": "font/woff2"}

    def log_message(self, *_):
        pass

    def manda(self, corpo, tipo):
        self.send_response(200)
        self.send_header("Content-Type", tipo + ("; charset=utf-8" if tipo.startswith(("text", "app")) else ""))
        self.send_header("Content-Length", str(len(corpo)))
        self.send_header("Cache-Control", "max-age=600")
        self.end_headers()
        self.wfile.write(corpo)

    def do_POST(self):
        r = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        self.manda(b"{}", "application/json")
        self.server.resultados[r["nome"]] = r["dado"]
        self.server.chegou[r["nome"]].set()

    def do_GET(self):
        caminho = self.path.split("?")[0].lstrip("/") or "index.html"
        if caminho == "teste/fabrica.json":
            return self.manda(self.server.fabrica, "application/json")
        if caminho.startswith("teste/grupo/"):
            return self.manda(pagina_dos_testes(caminho.split("/")[-1]).encode(), "text/html")
        if caminho.startswith("teste/pronta/"):   # segura a página até os quadros estarem prontos: o Edge só tira a foto depois
            self.server.chegou[caminho.split("/")[-1]].wait(ESPERA)
            return self.manda(b"", "image/png")
        if caminho.startswith("teste/imagem/"):
            return self.manda(pagina_da_imagem(caminho.split("/")[-1]).encode(), "text/html")
        bases = [(PASTA + os.sep + "plugins", caminho[8:])] if caminho.startswith("plugins/") else [(AQUI + os.sep + "tela", caminho[6:])] if caminho.startswith("teste/") else [(UI, caminho), (os.path.join(PASTA, "assets"), caminho)]
        for base, resto in bases:
            p = os.path.normpath(os.path.join(base, resto))
            if p.startswith(base + os.sep) and os.path.isfile(p):
                corpo = open(p, "rb").read()
                if caminho == "index.html":   # o motor de mentira entra antes de tudo; os testes, no fim
                    corpo = corpo.replace(b"<head>", b'<head><script src="/teste/dados.js"></script><script src="/teste/motor-falso.js"></script>', 1)
                    corpo = corpo.replace(b"</body>", b'<script src="/teste/casos.js"></script><script src="/teste/medidas.js"></script><script src="/teste/abrir.js"></script></body>')
                return self.manda(corpo, self.TIPOS.get(os.path.splitext(p)[1], "application/octet-stream"))
        self.send_error(404)


def pagina_dos_testes(qual):
    return """<!DOCTYPE html><meta charset="utf-8"><style>iframe{border:0;display:block}</style><script src="/teste/casos.js"></script><body><script>
const QUAL = "%s", TAM = %s, r = {};
// 4 páginas por vez, sem animação: leve o bastante para rodar com o computador ocupado. Cada caso roda deitado e em pé
const fila = !QUAL.startsWith("tamanhos") ? CASOS.map((c, i) => [`/index.html?parado=1&caso=${i}&${c[1]}`, ...(QUAL === "deitado" ? [1600, 960] : [864, 1536])]) : TAM.map(([w, h, z]) => [`/index.html?parado=1&medir=1&salvos=presets&cena=cheia${z ? "&tamanho=" + z : ""}`, w, h]);
let faltam = fila.length;
const proximo = () => { const q = fila.shift(); if (!q) return; const f = document.createElement("iframe"); [f.src, f.width, f.height] = q; document.body.appendChild(f); };
addEventListener("message", e => {
  const d = e.data; if (d === "pronta") return;
  if (d.caso !== undefined) r[d.caso] = { nome: CASOS[d.caso][0], ...d }; else r[`${d.largura}x${d.altura}x${d.tamanho}`] = d.problemas;
  [...document.querySelectorAll("iframe")].find(f => f.contentWindow === e.source).remove(); proximo();
  if (--faltam === 0) fetch("/resultado", { method: "POST", body: JSON.stringify({ nome: QUAL, dado: r }) });
});
for (let i = 0; i < 4; i++) proximo();
</script></body>""" % (qual, json.dumps((TAMANHOS + ESCALAS)[qual.endswith("1")::2]))


def pagina_da_imagem(nome):
    quadros = "".join(f'<iframe src="/index.html?parado=1&{q}" width="{w}" height="{h}"></iframe>' for q, w, h in IMAGENS[nome][2])
    avisa = f'''<script>let faltam = {len(IMAGENS[nome][2])}; addEventListener("message", () => {{ if (--faltam === 0) fetch("/resultado", {{ method: "POST", body: JSON.stringify({{ nome: "{nome}", dado: 1 }}) }}); }});</script>'''
    return (f'<!DOCTYPE html><meta charset="utf-8"><style>*{{margin:0}}body{{background:#000;font-size:0;overflow:hidden}}iframe{{border:0}}img{{position:absolute}}</style>'
            f'<body>{avisa}{quadros}<img src="/teste/pronta/{nome}" width="0" height="0"></body>')


def edge(tmp, nome, *args):
    exe = next((p for p in (os.path.join(os.environ.get(v, ""), r"Microsoft\Edge\Application\msedge.exe") for v in ("ProgramFiles(x86)", "ProgramFiles")) if os.path.isfile(p)), None)
    assert exe, "não achei o Microsoft Edge"
    return subprocess.Popen([exe, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--no-first-run", "--disable-extensions", "--force-device-scale-factor=1",
                             "--user-data-dir=" + os.path.join(tmp, "edge-" + nome), *args], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def abrir_tela(srv, tmp):
    return {n: edge(tmp, n, "--window-size=1920,1080", f"{srv.url}/teste/grupo/{n}") for n in GRUPOS}


def abrir_imagens(srv, tmp, nomes):
    ps = []
    for nome in nomes:
        w, h, _ = IMAGENS[nome]
        arq = os.path.join(tmp, nome + ".png")
        ps.append((nome, arq, edge(tmp, nome, f"--window-size={w},{h}", "--screenshot=" + arq, f"{srv.url}/teste/imagem/{nome}")))
    return ps


def testar_tela(srv, ps):
    r = {}
    for n, p in ps.items():
        srv.chegou[n].wait(ESPERA)
        p.kill()
        r[n] = srv.resultados.get(n)
    print("\nTela")
    if not confere("os testes da tela terminaram", all(r.values()), f"passou de {ESPERA} s: " + ", ".join(n for n in r if not r[n])):
        return
    for i in sorted(r["deitado"], key=int):
        deitado, em_pe = r["deitado"][i], r["em-pe"][i]
        f = deitado["falhas"] + ["em pé: " + x for x in em_pe["falhas"]]
        confere(deitado["nome"], not f and deitado["feitos"] > 0 and em_pe["feitos"] > 0, "; ".join(f))
    medidos = {**r["tamanhos-1"], **r["tamanhos-2"]}
    for w, h, z in [(*x, 100)[:3] for x in TAMANHOS + ESCALAS]:
        prob = medidos.get(f"{w}x{h}x{z}", ["não mediu"])
        confere(f"encaixe em {w} × {h}" + (f", interface em {z}%" if z != 100 else ""), not prob, f"{len(prob)}: " + "; ".join(prob[:14]))


def testar_imagem(srv, ps, tmp, repetir=True):
    from PIL import Image, ImageChops
    diferentes = []
    for nome, arq, p in ps:
        try:
            p.wait(ESPERA + 30)
        except subprocess.TimeoutExpired:
            p.kill()
        if not confere(f"{nome}: gerou a imagem", srv.chegou[nome].is_set() and os.path.isfile(arq), f"a tela não ficou pronta em {ESPERA} s"):
            continue
        agora, ref = Image.open(arq).convert("RGB"), os.path.join(REF, nome + ".webp")
        if aceitar & {"imagem", "tudo"}:
            os.makedirs(REF, exist_ok=True)
            agora.save(ref, lossless=True, method=6)
        if not confere(f"{nome}: tem referência", os.path.isfile(ref)):
            continue
        antes = Image.open(ref).convert("RGB")
        if not confere(f"{nome}: mesmo tamanho", antes.size == agora.size, f"{agora.size}, era {antes.size}"):
            continue
        # o navegador pode suavizar o contorno de uma curva de dois jeitos: até 400 pontos com diferença que não se vê passam; visíveis, 40
        cru = ImageChops.difference(antes, agora).convert("L")
        dif, visiveis = cru.point(lambda v: 255 if v > 2 else 0), cru.point(lambda v: 255 if v > 32 else 0).histogram()[255]
        n = dif.histogram()[255]
        igual = n <= 400 and visiveis <= 40
        if not igual and repetir:      # com o computador ocupado, a foto pode sair incompleta: a mudança só vale se aparecer em duas
            diferentes.append(nome)
            continue
        if not confere(f"{nome}: igual à referência", igual, f"{n} pontos diferentes, {visiveis} visíveis, em {dif.getbbox()}; veja {os.path.join(SAIDA, nome + '-*.png')}"):
            os.makedirs(SAIDA, exist_ok=True)
            for sufixo, im in (("antes", antes), ("agora", agora), ("diferenca", dif)):
                im.save(os.path.join(SAIDA, f"{nome}-{sufixo}.png"))
    if diferentes:
        for nome in diferentes:
            srv.chegou[nome].clear()
            shutil.rmtree(os.path.join(tmp, "edge-" + nome), ignore_errors=True)
        testar_imagem(srv, abrir_imagens(srv, tmp, diferentes), tmp, False)


def opcao(nome):
    return sys.argv[sys.argv.index(nome) + 1] if nome in sys.argv and sys.argv.index(nome) + 1 < len(sys.argv) else ""


def main():
    esconder()
    aceitar.update(x for x in opcao("--aceitar").split(",") if x)
    so = set(x for x in opcao("--so").split(",") if x) or {"som", "tela", "imagem"}
    if (aceitar - {"som", "imagem", "tudo"}) or (so - {"som", "tela", "imagem"}):
        sys.exit("opção desconhecida: use som, tela, imagem ou tudo")
    t0, tmp, srv = time.time(), tempfile.mkdtemp(prefix="powerloop-testes-"), None
    try:
        pacote = opcao("--zip")
        exe = os.path.join(PASTA, "build", "PowerLoop_artefacts", "Release", "PowerLoop.exe")
        if pacote:
            with zipfile.ZipFile(pacote) as z:
                z.extractall(os.path.join(tmp, "pacote"))
            exe = os.path.join(tmp, "pacote", "PowerLoop.exe")
        print(f"PowerLoop {versao()}  ·  testando {pacote or 'o programa da pasta build'}")
        if "som" in so:
            testar_pacote(exe)
            testar_som(exe, tmp)       # sozinho: ele mede o uso do processador
            testar_programa(exe, tmp)
        if "tela" in so:
            testar_organizacao()
        if so & {"tela", "imagem"}:
            srv = Servidor()
            threading.Thread(target=srv.serve_forever, daemon=True).start()
            if "tela" in so:
                testar_tela(srv, abrir_tela(srv, tmp))
            if "imagem" in so:         # depois da tela e poucas por vez: juntas, passam do que o computador aguenta
                print("\nImagem")
                for i in range(0, len(IMAGENS), 3):
                    testar_imagem(srv, abrir_imagens(srv, tmp, list(IMAGENS)[i:i + 3]), tmp)
    finally:
        if srv:
            srv.shutdown()
        for _ in range(10):            # o Edge leva um instante para soltar os arquivos
            shutil.rmtree(tmp, ignore_errors=True)
            if not os.path.isdir(tmp):
                break
            time.sleep(0.3)
    print(f"\n{'TUDO CERTO' if not falhas else 'FALHAS: ' + str(len(falhas))}  ·  {time.time() - t0:.0f} s")
    sys.exit(1 if falhas else 0)


if __name__ == "__main__":
    main()
