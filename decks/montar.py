"""Monta o perfil do PowerLoop para decks de botões.

Uso:  python decks/montar.py
Gera: decks/PowerLoop.ulanziDeckProfile  (Ulanzi Studio, grade de 5 x 3: D200)
      decks/icones/*.png                 (196 x 196, servem para qualquer marca)

Os botões usam os atalhos globais de fábrica do PowerLoop (PADRAO.global em ui/estado/atalhos.js).
"""
import io
import json
import os
import subprocess
import sys
import tempfile
import uuid
import zipfile

from PIL import Image

AQUI = os.path.dirname(os.path.abspath(__file__))
EDGE = r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe"
# na ordem do icones.html: da esquerda para a direita, de cima para baixo. As teclas têm o nome que o Ulanzi grava.
ESPACO = "空格"
BOTOES = [
    ("rec-1", "Ctrl+Shift+F1"), ("rec-2", "Ctrl+Shift+F2"), ("rec-3", "Ctrl+Shift+F3"), ("rec-4", "Ctrl+Shift+F4"),
    ("tocar-parar", "Ctrl+Alt+" + ESPACO), ("metronomo", "Ctrl+Alt+F5"), ("bateria", "Ctrl+Alt+B"),
    ("noise-gate", "Ctrl+Alt+F6"), ("reverb", "Ctrl+Alt+F7"), ("compressor", "Ctrl+Alt+F8"),
    ("fuzz", "Ctrl+Alt+F9"), ("distortion", "Ctrl+Alt+F10"), ("guitarra-baixo", "Ctrl+Alt+F11"),
]


def novo_id(nome):   # sempre o mesmo id para o mesmo botão
    return str(uuid.uuid5(uuid.NAMESPACE_URL, "powerloop/ulanzi/" + nome))


def icones():
    with tempfile.TemporaryDirectory() as t:
        foto = os.path.join(t, "folha.png")
        subprocess.run([EDGE, "--headless=new", "--disable-gpu", "--hide-scrollbars", "--force-device-scale-factor=1",
                        "--user-data-dir=" + os.path.join(t, "perfil"), "--window-size=980,900", "--screenshot=" + foto,
                        "file:///" + os.path.join(AQUI, "icones.html").replace("\\", "/")], check=True, capture_output=True, timeout=60)
        folha = Image.open(foto).convert("RGB")
    os.makedirs(os.path.join(AQUI, "icones"), exist_ok=True)
    saida = {}
    for i, (nome, _) in enumerate(BOTOES):
        x, y = (i % 5) * 196, (i // 5) * 196
        b = io.BytesIO()
        folha.crop((x, y, x + 196, y + 196)).save(b, "PNG", optimize=True)
        saida[nome] = b.getvalue()
        with open(os.path.join(AQUI, "icones", nome + ".png"), "wb") as f:
            f.write(saida[nome])
    return saida


def ulanzi(png):
    perfil, pagina = novo_id("perfil"), novo_id("pagina")
    acoes = {}
    for i, (nome, tecla) in enumerate(BOTOES):
        img = f"Images/{nome}.png"
        acoes[f"{i % 5}_{i // 5}"] = {
            "Action": "com.ulanzi.ulanzideck.system.hotkey", "ActionID": novo_id(nome), "ActionParam": {"Hotkey": tecla},
            "LinkedTitle": True, "Name": "Atalho de Teclado", "State": 0,
            "Plugin": {"Name": "Sistema", "UUID": "com.ulanzi.deck.system", "Version": "1.0"},
            "ViewParam": [{"Icon": img, "IconRel": img, "Text": ""}]}
    raiz = perfil + ".ulanziProfile/"
    pag = raiz + "Profiles/" + pagina + "/"
    folha = {"Controllers": [{"Actions": acoes, "Type": "Keypad"}, {"Actions": {}, "Type": "Encoder"}], "Icon": "", "Name": ""}
    capa = {"Device": {"Model": "D200", "UUID": ""}, "Icon": "powerloop.png", "Name": "PowerLoop",
            "Pages": {"Current": pagina, "Pages": [pagina]}, "Version": 2}
    b = io.BytesIO()
    with zipfile.ZipFile(b, "w", zipfile.ZIP_DEFLATED) as z:
        for d in (raiz, raiz + "Profiles/", pag, pag + "Files/", pag + "Images/"):
            z.writestr(d, b"")
        for nome, dados in png.items():
            z.writestr(pag + "Images/" + nome + ".png", dados)
        z.writestr(pag + "manifest.json", json.dumps(folha, ensure_ascii=False, separators=(",", ":")).encode("utf-8"))
        icone = io.BytesIO()
        Image.open(os.path.join(AQUI, "..", "assets", "icone-256.png")).convert("RGBA").resize((64, 64), Image.LANCZOS).save(icone, "PNG")
        z.writestr(raiz + "powerloop.png", icone.getvalue())
        z.writestr(raiz + "manifest.json", json.dumps(capa, ensure_ascii=False, separators=(",", ":")).encode("utf-8"))
    destino = os.path.join(AQUI, "PowerLoop.ulanziDeckProfile")
    with open(destino, "wb") as f:
        f.write(b"#Version: 2\n" + b.getvalue())
    return destino


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    print("Pronto:", ulanzi(icones()))
