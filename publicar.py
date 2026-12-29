"""Publica a Release do PowerLoop no GitHub, com os dois .zip e o texto do CHANGELOG.

Uso (na pasta do PowerLoop):
    python publicar.py            publica como Pre-release (uma parte: 0.2.2, 0.2.3…) e pergunta antes
    python publicar.py --release  publica como Release (a parte que fecha o objetivo do número)
    python publicar.py --simular  só confere tudo, não publica nada
    python publicar.py --sim      não pergunta antes de publicar
    python publicar.py --launcher publica o launcher (junta com --simular ou --sim)

Antes de publicar o app (e também no --simular), roda o testes/testar.py no .zip que vai subir.
Se um teste falhar, nada é publicado.

Launcher: versão própria (POWERLOOP_LAUNCHER_VERSAO), Release própria (tag launcher-v<versão>, texto em
launcher/CHANGELOG.md) e sempre a "Latest" do GitHub. Assim o destaque da página e o link
.../releases/latest/download/PowerLoop-Launcher.zip entregam o launcher mais novo, e ele se atualiza por ela.
As versões do app nunca são "Latest" e só saem depois que o launcher do CMakeLists.txt estiver publicado.

Nas notas vai escondido <!-- launcher: N --> (a versão do launcher em número: 1.2.3 = 10203).
O app leva o .zip do launcher junto porque os launchers da 0.2.2 à 0.2.10-3 só se atualizam pela versão do app.

Versão mínima (só quando uma mudança técnica exigir, ex.: servidor de contas):
    python publicar.py --release --minima 0.8.0 --a-partir 2027-03-01
    Quem estiver abaixo da 0.8.0 vê o aviso com o prazo; a partir da data, precisa atualizar pra continuar.
    Sem --a-partir, vale na hora. Grava nas notas <!-- minima: 0.8.0 2027-03-01 -->.

Antes, uma vez só: instalar o GitHub CLI e entrar com "gh auth login" (no Chrome da TEMERON).
A versão vem do CMakeLists.txt; os .zip vêm do empacotar.ps1; a tag v<versão> já precisa estar no GitHub.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
PASTA = os.path.dirname(os.path.abspath(__file__))


def rodar(*cmd):
    r = subprocess.run(cmd, cwd=PASTA, capture_output=True, text=True, encoding="utf-8", errors="replace")
    return r.returncode, (r.stdout + r.stderr).strip()


def parar(msg):
    print("PAROU: " + msg)
    sys.exit(1)


def achar_gh():
    return shutil.which("gh") or next((c for c in (r"C:\Program Files\GitHub CLI\gh.exe",) if os.path.isfile(c)), None)


def achar_repo():
    cod, saida = rodar("git", "remote", "get-url", "origin")
    r = re.search(r"github\.com[:/](.+?)(?:\.git)?$", saida)
    if cod != 0 or not r:
        parar("não achei o repositório do GitHub")
    return r.group(1)


def versao_do_launcher():
    """(versão, número interno), como no CMakeLists.txt"""
    cm = open(os.path.join(PASTA, "CMakeLists.txt"), encoding="utf-8").read()
    g = re.search(r"set\(POWERLOOP_LAUNCHER_VERSAO (\d+)\.(\d+)\.(\d+)\)", cm)
    if not g:
        parar("não achei POWERLOOP_LAUNCHER_VERSAO no CMakeLists.txt")
    a, b, c = (int(x) for x in g.groups())
    if b > 99 or c > 99:
        parar("a versão do launcher passa de 99 em um dos números")
    return f"{a}.{b}.{c}", a * 10000 + b * 100 + c


def publicar_launcher():
    simular = "--simular" in sys.argv
    versao, geracao = versao_do_launcher()
    tag = "launcher-v" + versao
    arquivo = os.path.join(PASTA, "dist", "PowerLoop-Launcher.zip")
    doNumero = os.path.join(PASTA, "dist", f"PowerLoop-Launcher-v{versao}.zip")
    if not os.path.isfile(arquivo) or not os.path.isfile(doNumero) or open(arquivo, "rb").read() != open(doNumero, "rb").read():
        parar("falta o .zip do launcher desta versão (rode o empacotar.ps1)")
    log = open(os.path.join(PASTA, "launcher", "CHANGELOG.md"), encoding="utf-8").read()
    n = re.search(r"^## \[" + re.escape(versao) + r"\][^\n]*\n(.*?)(?=^## \[|\Z)", log, re.S | re.M)
    notas = n.group(1).strip() if n else ""
    if not notas:
        parar(f"não achei o texto da {versao} no launcher/CHANGELOG.md")
    repo = achar_repo()
    print(f"Launcher: {versao}  (número interno {geracao})")
    print(f"GitHub:   {repo}  ·  tag {tag}  ·  fica como Latest")
    print(f"Arquivo:  {os.path.basename(arquivo)}  ({os.path.getsize(arquivo) / 1048576:.1f} MB)")
    print("Texto:    " + notas.splitlines()[0] + f"  (+{len(notas.splitlines()) - 1} linhas)")
    # os testes do launcher, no arquivo que vai subir
    pasta = tempfile.mkdtemp(prefix="powerloop-publicar-")
    try:
        shutil.unpack_archive(arquivo, pasta)
        if subprocess.run([sys.executable, os.path.join(PASTA, "testes", "escondido.py"), "node", os.path.join(PASTA, "testes", "launcher.mjs"), os.path.join(pasta, "PowerLoop Launcher.exe")], cwd=PASTA).returncode != 0:
            parar("um teste do launcher falhou")
    finally:
        shutil.rmtree(pasta, ignore_errors=True)
    cod, saida = rodar("git", "ls-remote", "--tags", "origin", tag)
    tem_tag = cod == 0 and tag in saida
    if simular:
        print("Conferido. Nada foi publicado (--simular)." + ("" if tem_tag else f" Falta subir a tag {tag}."))
        return
    if not tem_tag:
        parar(f"a tag {tag} ainda não está no GitHub")
    gh = achar_gh()
    if not gh:
        parar("o GitHub CLI não está instalado")
    cod, _ = rodar(gh, "release", "view", tag, "--repo", repo)
    if cod == 0:
        parar(f"a Release {tag} já existe no GitHub (não mexi em nada)")
    if "--sim" not in sys.argv and input(f"Publicar o launcher {versao} agora? (s/n) ").strip().lower() not in ("s", "sim"):
        print("Nada foi publicado.")
        return
    with tempfile.NamedTemporaryFile("w", suffix=".md", delete=False, encoding="utf-8") as f:
        f.write(notas + f"\n\n<!-- launcher: {geracao} -->\n")
        arq_notas = f.name
    try:
        cod, saida = rodar(gh, "release", "create", tag, arquivo, "--repo", repo, "--verify-tag",
                           "--title", f"PowerLoop Launcher {versao}", "--notes-file", arq_notas, "--latest")
    finally:
        os.remove(arq_notas)
    if cod != 0:
        parar("o GitHub recusou: " + (saida.splitlines()[-1] if saida else "erro sem mensagem"))
    print("Publicado: " + saida.splitlines()[-1])


def main():
    if "--launcher" in sys.argv:
        return publicar_launcher()
    simular = "--simular" in sys.argv
    sem_perguntar = "--sim" in sys.argv
    estavel = "--release" in sys.argv

    def valor(opcao):
        if opcao not in sys.argv:
            return ""
        i = sys.argv.index(opcao)
        if i + 1 >= len(sys.argv) or sys.argv[i + 1].startswith("--"):
            parar(f"faltou o valor depois de {opcao}")
        return sys.argv[i + 1]

    minima = valor("--minima").lstrip("vV")
    a_partir = valor("--a-partir")
    if minima and not re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.-]+)?", minima):
        parar(f"versão mínima inválida: {minima} (use assim: 0.8.0)")
    if a_partir and not re.fullmatch(r"\d{4}-\d{2}-\d{2}", a_partir):
        parar(f"data inválida: {a_partir} (use assim: 2027-03-01)")
    if a_partir and not minima:
        parar("--a-partir só vale junto com --minima")

    cm = open(os.path.join(PASTA, "CMakeLists.txt"), encoding="utf-8").read()
    m = re.search(r"project\(PowerLoop VERSION ([0-9.]+)", cm)
    if not m:
        parar("não achei a versão no CMakeLists.txt")
    versao = m.group(1)
    t = re.search(r'set\(POWERLOOP_TESTE "([^"]*)"\)', cm)
    teste = t.group(1) if t else ""
    if teste:
        versao += "-" + teste
    tag = "v" + versao
    versao_lan, geracao = versao_do_launcher()
    if teste:
        estavel = False   # versão com "-beta" etc. nunca é Release

    zips = [os.path.join(PASTA, "dist", f"PowerLoop-{tag}.zip"),
            os.path.join(PASTA, "dist", f"PowerLoop-Launcher-v{versao_lan}.zip")]
    for z in zips:
        if not os.path.isfile(z):
            parar(f"falta {z} (rode o empacotar.ps1)")

    log = open(os.path.join(PASTA, "CHANGELOG.md"), encoding="utf-8").read()
    n = re.search(r"^## \[" + re.escape(versao) + r"\][^\n]*\n(.*?)(?=^## \[|^\[)", log, re.S | re.M)
    notas = n.group(1).strip() if n else ""
    if not notas:
        parar(f"não achei o texto da {versao} no CHANGELOG.md")

    # Release: se chama pelo número do meio ("PowerLoop 0.8") e as notas juntam todas as partes da 0.8
    # (como o Hytale: o "Update 3" do Release traz as Parts 1, 2 e 3 do Pre-release)
    grande = ".".join(versao.split("-")[0].split(".")[:2])
    titulo = f"PowerLoop {grande}" if estavel else f"PowerLoop {versao}"
    if estavel:
        partes = re.findall(r"^## \[(" + re.escape(grande) + r"\.\d+)\][^\n]*\n(.*?)(?=^## \[|^\[)", log, re.S | re.M)
        ordem, itens = ["Novo", "Alterado", "Corrigido", "Removido"], {}
        for _, texto in reversed(partes):   # da 1ª parte pra última
            chave = None
            for linha in texto.strip().splitlines():
                h = re.match(r"^###\s+(\S+)", linha)
                if h:
                    chave = h.group(1)
                    itens.setdefault(chave, [])
                    if chave not in ordem:
                        ordem.append(chave)
                elif chave and linha.strip():
                    itens[chave].append(linha)
        notas = "\n\n".join(f"### {k}\n" + "\n".join(itens[k]) for k in ordem if itens.get(k))
        # texto próprio da Release ("## [0.2]"), quando houver: resume o número, sem o que mudou de uma parte para outra
        proprio = re.search(r"^## \[" + re.escape(grande) + r"\][^\n]*\n(.*?)(?=^## \[|^\[)", log, re.S | re.M)
        if proprio and proprio.group(1).strip():
            notas = proprio.group(1).strip()
        if not notas:
            parar(f"não achei o texto das partes da {grande} no CHANGELOG.md")

    # --testado: o testar.py acabou de passar neste mesmo .zip
    if "--testado" not in sys.argv and subprocess.run([sys.executable, os.path.join(PASTA, "testes", "testar.py"), "--zip", zips[0]], cwd=PASTA).returncode != 0:
        parar("os testes falharam. Nada foi publicado.")
    print()

    repo = achar_repo()

    cod, saida = rodar("git", "ls-remote", "--tags", "origin", tag)
    if cod != 0 or tag not in saida:
        parar(f"a tag {tag} ainda não está no GitHub")

    print(f"Versão:  {versao}")
    print("Canal:   " + ("RELEASE (fecha o número; todo mundo recebe)" if estavel else "Pre-release (só quem escolheu Pre-release no launcher)"))
    print(f"Launcher: {versao_lan}")
    if minima:
        print(f"Mínima:  {minima}" + (f" a partir de {a_partir}" if a_partir else " (vale na hora!)"))
    print(f"GitHub:  {repo}  ·  tag {tag}")
    for z in zips:
        print(f"Arquivo: {os.path.basename(z)}  ({os.path.getsize(z) / 1048576:.1f} MB)")
    print(f"Título:  {titulo}" + (f"  (junta as partes {', '.join(v for v, _ in partes)})" if estavel else ""))
    print("Texto:   " + notas.splitlines()[0] + f"  (+{len(notas.splitlines()) - 1} linhas)")

    gh = achar_gh()
    if not gh:
        if simular:
            print("Conferido. (falta instalar o GitHub CLI para publicar de verdade)")
            return
        parar("o GitHub CLI não está instalado")

    cod, _ = rodar(gh, "auth", "status", "-h", "github.com")
    if cod != 0:
        parar('falta entrar no GitHub: rode "gh auth login" uma vez')

    cod, _ = rodar(gh, "release", "view", tag, "--repo", repo)
    if cod == 0:
        parar(f"a Release {tag} já existe no GitHub (não mexi em nada)")
    cod, _ = rodar(gh, "release", "view", "launcher-v" + versao_lan, "--repo", repo)
    if cod != 0:
        parar(f"o launcher {versao_lan} ainda não foi publicado (antes: python publicar.py --launcher)")

    if simular:
        print("Conferido. Nada foi publicado (--simular).")
        return
    canal = "Release" if estavel else "Pre-release"
    if not sem_perguntar and input(f"Publicar a {tag} como {canal} agora? (s/n) ").strip().lower() not in ("s", "sim"):
        print("Nada foi publicado.")
        return

    with tempfile.NamedTemporaryFile("w", suffix=".md", delete=False, encoding="utf-8") as f:
        f.write(notas + f"\n\n<!-- launcher: {geracao} -->\n")
        if minima:
            f.write(f"<!-- minima: {minima}{' ' + a_partir if a_partir else ''} -->\n")
        arq_notas = f.name
    try:
        cmd = [gh, "release", "create", tag, *zips, "--repo", repo, "--verify-tag",
               "--title", titulo, "--notes-file", arq_notas]
        cmd += ["--latest=false"] if estavel else ["--prerelease", "--latest=false"]   # a Latest é sempre o launcher
        cod, saida = rodar(*cmd)
    finally:
        os.remove(arq_notas)
    if cod != 0:
        parar("o GitHub recusou: " + saida.splitlines()[-1] if saida else "erro sem mensagem")
    print("Publicado: " + saida.splitlines()[-1])


if __name__ == "__main__":
    main()
