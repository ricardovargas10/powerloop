"""Gera licencas.json: os componentes de terceiros que vão dentro do PowerLoop, com o texto da licença tirado de cada um.
Rodar de novo ao atualizar uma biblioteca: python assets/licencas.py"""
import glob
import json
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
M = os.path.join(AQUI, "..", "libs", "JUCE", "modules")
FORMATOS, IMAGENS = "juce_audio_formats/codecs/", "juce_graphics/image_formats/"
# nome, licença, arquivo com o texto
LISTA = [
    ("Geist", "SIL Open Font License 1.1", os.path.join(AQUI, "geist-licenca.txt")),
    ("JUCE", "AGPLv3 ou licença comercial JUCE 9", os.path.join(M, "..", "LICENSE.md")),
    ("Microsoft Edge WebView2 SDK", "BSD de 3 cláusulas", glob.glob(os.path.join(AQUI, "..", "libs", "Microsoft.Web.WebView2.*", "LICENSE.txt"))[0]),
    ("ASIO SDK", "Steinberg ASIO ou GPLv3", "juce_audio_devices/native/asio/LICENSE.txt"),
    ("zlib", "zlib", "juce_core/zip/zlib/LICENSE"),
    ("HarfBuzz", "MIT", "juce_graphics/fonts/harfbuzz/COPYING"),
    ("SheenBidi", "Apache 2.0", "juce_graphics/unicode/sheenbidi/LICENSE"),
    ("LunaSVG", "MIT", "juce_graphics/drawables/lunasvg/LICENSE"),
    ("PlutoVG", "MIT", "juce_graphics/drawables/lunasvg/plutovg/LICENSE"),
    ("libpng", "libpng 2.0", IMAGENS + "pnglib/LICENSE"),
    ("libjpeg", "Independent JPEG Group", IMAGENS + "jpglib/README"),
    ("libwebp", "BSD de 3 cláusulas", IMAGENS + "libwebp/COPYING"),
    ("FLAC", "BSD de 3 cláusulas", FORMATOS + "flac/Flac Licence.txt"),
    ("Ogg", "BSD de 3 cláusulas", FORMATOS + "ogg/COPYING"),
    ("Vorbis", "BSD de 3 cláusulas", FORMATOS + "vorbis/COPYING"),
    ("Opus", "BSD de 3 cláusulas", FORMATOS + "opus/opus/COPYING"),
    ("opusfile", "BSD de 3 cláusulas", FORMATOS + "opus/opusfile/COPYING"),
    ("libopusenc", "BSD de 3 cláusulas", FORMATOS + "opus/libopusenc/COPYING"),
]


def texto(nome, arquivo):
    t = open(arquivo if os.path.isabs(arquivo) else os.path.join(M, arquivo), encoding="utf-8", errors="replace").read().replace("\r\n", "\n")
    if nome == "libjpeg":       # o README inteiro é o manual: só a parte da licença
        i = t.index("LEGAL ISSUES\n====")
        t = t[i:t.index("\nREFERENCES\n====", i)]
    return t.strip()


if __name__ == "__main__":
    dado = [{"nome": n, "licenca": x, "texto": texto(n, a)} for n, x, a in LISTA]
    with open(os.path.join(AQUI, "licencas.json"), "w", encoding="utf-8", newline="\n") as f:
        json.dump(dado, f, ensure_ascii=False, indent=1)
        f.write("\n")
    print(len(dado), "componentes,", sum(len(d["texto"]) for d in dado) // 1024, "KB")
