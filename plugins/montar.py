"""Monta plugins/catalogo.json a partir dos arquivos desta pasta. O app lê o catálogo e os plugins daqui, pelo GitHub.

Uso:  python plugins/montar.py        (rodar depois de criar ou mudar um plugin)

Plugin novo: copiar um dos .json, trocar o id, o nome, os pedais e os presets, e rodar este arquivo.
  pedais[].receita   o som, no formato de Source/motor/pedais/Receita.h
  pedais[].cores     tinta em cima, tinta embaixo e a cor do nome e da luz
  versao             sobe a cada mudança: quem já baixou vê Atualizar
Nome de plugin, pedal e preset nunca tem marca, banda, artista ou música.
"""
import glob
import json
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
ORDEM = ["blues-eletrico", "funk-rock", "hard-rock-80", "thrash-metal", "classicos"]


def ficha(p):
    return {k: v for k, v in {
        "id": p["id"], "nome": p["nome"], "texto": p["texto"], "versao": p["versao"], "avulso": p.get("avulso"), "nativos": p.get("nativos"),
        "pedais": [{"id": x["id"], "nome": x["nome"], "cores": x["cores"]} for x in p["pedais"]], "presets": len(p["presets"])}.items() if v is not None}


todos = [json.load(open(a, encoding="utf-8")) for a in glob.glob(os.path.join(AQUI, "*.json")) if os.path.basename(a) != "catalogo.json"]
todos.sort(key=lambda p: (bool(p.get("avulso")), ORDEM.index(p["id"]) if p["id"] in ORDEM else 99, p["nome"]))
with open(os.path.join(AQUI, "catalogo.json"), "w", encoding="utf-8", newline="\n") as f:
    f.write('{ "powerloop": "catalogo", "versao": 1, "plugins": [\n' + ",\n".join(json.dumps(ficha(p), ensure_ascii=False) for p in todos) + "\n] }\n")
print("catálogo com", len(todos), "plugins")
