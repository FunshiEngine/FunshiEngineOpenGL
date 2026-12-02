#!/usr/bin/env python3
"""Valida que la documentacion este en los seis idiomas del editor.

Cada documento se escribe en espanol (X.md) y tiene una traduccion por idioma
al lado: X.en.md, X.pt.md, X.ru.md, X.de.md y X.ja.md. Este script comprueba,
para cada documento en espanol versionado:

  - que existan las cinco traducciones;
  - que cada version (tambien la espanola) enlace a las otras cinco (la barra
    de idiomas del principio);
  - que cada traduccion tenga la misma cantidad de titulos y de bloques de
    codigo que el original: si alguien cambia un documento y no sus
    traducciones, la estructura deja de coincidir y la CI lo marca.

Uso: python3 .github/scripts/validar-docs-idiomas.py [raiz]

Codigo de salida: 0 todo en orden, 1 hay documentos incompletos.
"""

import os
import re
import subprocess
import sys

IDIOMAS = ['en', 'pt', 'ru', 'de', 'ja']

# Carpetas y archivos que no son documentacion propia del motor.
EXCLUIDOS = re.compile(
    r'(^|/)(External|ImGui|ImGuizmo|\.github|\.swarm|\.local)/'
    r'|^FunshiEngineGL/packaging/ifw/'
)
SUFIJO = re.compile(r'\.(' + '|'.join(IDIOMAS) + r')\.md$')


def archivos_md(raiz):
    salida = subprocess.run(['git', 'ls-files', '*.md'], cwd=raiz, capture_output=True, text=True,
                            check=True).stdout
    return [l for l in salida.splitlines() if l and not EXCLUIDOS.search(l)]


def estructura(texto):
    """(titulos, bloques de codigo) fuera de los bloques de codigo."""
    titulos = bloques = 0
    en_codigo = False
    for linea in texto.splitlines():
        if linea.lstrip().startswith('```'):
            if not en_codigo:
                bloques += 1
            en_codigo = not en_codigo
            continue
        if not en_codigo and re.match(r'#{1,6} ', linea):
            titulos += 1
    return titulos, bloques


def variantes(base):
    raiz, _ = os.path.splitext(base)
    return {i: '%s.%s.md' % (raiz, i) for i in IDIOMAS}


def main():
    raiz = sys.argv[1] if len(sys.argv) > 1 else '.'
    todos = set(archivos_md(raiz))
    errores = []
    originales = sorted(f for f in todos if not SUFIJO.search(f))
    for base in originales:
        texto_base = open(os.path.join(raiz, base), encoding='utf-8').read()
        forma = estructura(texto_base)
        versiones = variantes(base)
        nombres = [os.path.basename(base)] + [os.path.basename(v) for v in versiones.values()]
        for idioma, ruta in [('es', base)] + list(versiones.items()):
            if ruta not in todos and not os.path.exists(os.path.join(raiz, ruta)):
                errores.append('%s: falta la traduccion %s' % (base, ruta))
                continue
            texto = texto_base if ruta == base else open(os.path.join(raiz, ruta), encoding='utf-8').read()
            propio = os.path.basename(ruta)
            for otro in nombres:
                if otro != propio and '](' + otro + ')' not in texto:
                    errores.append('%s: la barra de idiomas no enlaza a %s' % (ruta, otro))
            if ruta != base and estructura(texto) != forma:
                errores.append('%s: %d titulos y %d bloques de codigo; el original %s tiene %d y %d'
                               % ((ruta,) + estructura(texto) + (base,) + forma))
    # Traducciones sueltas (sin el documento en espanol).
    for f in sorted(todos):
        m = SUFIJO.search(f)
        if m and f[:m.start()] + '.md' not in todos:
            errores.append('%s: no existe el original en espanol' % f)
    for e in errores:
        print('ERROR:', e)
    print('%d documentos x %d idiomas: %s' % (len(originales), len(IDIOMAS) + 1,
                                               'OK' if not errores else '%d errores' % len(errores)))
    return 1 if errores else 0


if __name__ == '__main__':
    sys.exit(main())
