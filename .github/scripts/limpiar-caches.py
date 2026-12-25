#!/usr/bin/env python3
"""Borra las caches de GitHub Actions que ninguna corrida futura puede leer.

Una cache solo se lee desde su propia ref, desde la rama base de un PR y desde
la rama por defecto. Por eso, cuando un PR se cierra, una rama se borra o un tag
ya se publico, sus caches quedan ocupando lugar hasta que GitHub las desaloja
(el repo tiene 10 GB). GitHub desaloja por uso mas viejo, asi que puede llevarse
las de las ramas largas, que son las que leen los PRs nuevos y los tags.

Que se borra:
  - refs/pull/N/*  de un PR cerrado o mergeado;
  - refs/heads/X   de una rama que ya no existe;
  - las de un tag (refs/tags/v*), pasado un dia: solo las lee un re-run del tag;
  - en las ramas que siguen vivas, las copias viejas de una misma familia de
    claves (vcpkg-*, ccache-*): queda la mas nueva de cada ref.
Las de sccache (sccache/..., una por objeto compilado) son el contenido de la
cache y no se tocan mientras su ref exista.

Uso:
  limpiar-caches.py --pr N        caches del PR N (al cerrarse)
  limpiar-caches.py --rama X      caches de la rama X (al borrarse)
  limpiar-caches.py --barrido     todo lo anterior en todo el repo
  --simular                       solo lista, no borra
  --repo dueno/nombre             por defecto $GITHUB_REPOSITORY

Necesita gh autenticado (en Actions: GH_TOKEN con permiso actions: write).
"""

import argparse
import datetime as dt
import json
import os
import re
import subprocess
import sys
import urllib.parse

# Ramas largas: nunca se borra su cache por "rama inexistente".
RAMAS_LARGAS = {'master', 'main', 'develop', 'test'}

# Familias de claves con una sola copia util por ref (la mas nueva).
FAMILIAS = [
    ('vcpkg', re.compile(r'^vcpkg-')),
    ('ccache-msvc', re.compile(r'^ccache-msvc-')),
    ('ccache-mingw', re.compile(r'^ccache-mingw-')),
    ('ccache', re.compile(r'^ccache-')),
]

UN_DIA = dt.timedelta(days=1)


def gh(*args, entrada=None):
    resultado = subprocess.run(['gh', *args], input=entrada, capture_output=True, text=True)
    if resultado.returncode != 0:
        raise RuntimeError(f"gh {' '.join(args)}: {resultado.stderr.strip()}")
    return resultado.stdout


def gh_json_paginado(ruta, campo):
    """GET paginado de la API REST; junta los elementos de `campo`."""
    elementos = []
    pagina = 1
    while True:
        separador = '&' if '?' in ruta else '?'
        datos = json.loads(gh('api', f'{ruta}{separador}per_page=100&page={pagina}'))
        lote = datos[campo] if campo else datos
        elementos.extend(lote)
        if len(lote) < 100:
            return elementos
        pagina += 1


def fecha(texto):
    return dt.datetime.fromisoformat(texto.replace('Z', '+00:00'))


def familia(clave):
    for nombre, patron in FAMILIAS:
        if patron.match(clave):
            return nombre
    return None


def ref_de_tag(ref):
    # GitHub guarda las caches de un tag como refs/tags/v* o, segun la corrida,
    # como refs/heads/refs/tags/v*.
    return ref.startswith('refs/tags/') or ref.startswith('refs/heads/refs/tags/')


class Limpiador:
    def __init__(self, repo, simular):
        self.repo = repo
        self.simular = simular
        self.borradas = 0
        self.bytes = 0
        self.motivos = {}

    def caches(self, ref=None):
        ruta = f'repos/{self.repo}/actions/caches'
        if ref:
            ruta += '?ref=' + urllib.parse.quote(ref, safe='')
        return gh_json_paginado(ruta, 'actions_caches')

    def borrar(self, cache, motivo):
        self.borradas += 1
        self.bytes += cache.get('size_in_bytes', 0)
        self.motivos[motivo] = self.motivos.get(motivo, 0) + 1
        if self.simular:
            print(f"[simular] {motivo}: {cache['ref']} {cache['key']}")
            return
        try:
            gh('api', '-X', 'DELETE', f"repos/{self.repo}/actions/caches/{cache['id']}")
        except RuntimeError as error:
            # Otra corrida pudo borrarla primero: no es un fallo.
            print(f"aviso: {error}", file=sys.stderr)

    def por_ref(self, refs, motivo):
        for ref in refs:
            for cache in self.caches(ref):
                self.borrar(cache, motivo)

    def barrido(self):
        todas = self.caches()
        ramas = {r['name'] for r in gh_json_paginado(f'repos/{self.repo}/branches', None)}
        estado_pr = {}
        ahora = dt.datetime.now(dt.timezone.utc)
        vivas = []

        for cache in todas:
            ref = cache['ref']
            m = re.match(r'^refs/pull/(\d+)/', ref)
            if m:
                numero = m.group(1)
                if numero not in estado_pr:
                    try:
                        datos = json.loads(gh('api', f'repos/{self.repo}/pulls/{numero}'))
                        estado_pr[numero] = datos['state']
                    except RuntimeError:
                        estado_pr[numero] = 'desconocido'
                if estado_pr[numero] == 'closed':
                    self.borrar(cache, 'PR cerrado')
                else:
                    vivas.append(cache)
            elif ref_de_tag(ref):
                if ahora - fecha(cache['created_at']) > UN_DIA:
                    self.borrar(cache, 'tag ya publicado')
                else:
                    vivas.append(cache)
            elif ref.startswith('refs/heads/'):
                rama = ref[len('refs/heads/'):]
                if rama not in ramas and rama not in RAMAS_LARGAS:
                    self.borrar(cache, 'rama borrada')
                else:
                    vivas.append(cache)
            else:
                vivas.append(cache)

        # Copias viejas de una misma familia dentro de cada ref viva.
        grupos = {}
        for cache in vivas:
            nombre = familia(cache['key'])
            if nombre:
                grupos.setdefault((cache['ref'], nombre), []).append(cache)
        for grupo in grupos.values():
            grupo.sort(key=lambda c: fecha(c['created_at']), reverse=True)
            for vieja in grupo[1:]:
                self.borrar(vieja, 'copia vieja')

    def resumen(self):
        accion = 'Se borrarian' if self.simular else 'Se borraron'
        lineas = [f"{accion} {self.borradas} caches ({self.bytes / 2**20:.0f} MB)."]
        for motivo, cantidad in sorted(self.motivos.items()):
            lineas.append(f"- {motivo}: {cantidad}")
        texto = '\n'.join(lineas)
        print(texto)
        destino = os.environ.get('GITHUB_STEP_SUMMARY')
        if destino:
            with open(destino, 'a', encoding='utf-8') as archivo:
                archivo.write('### Limpieza de caches\n\n' + texto + '\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    modo = parser.add_mutually_exclusive_group(required=True)
    modo.add_argument('--pr', type=int)
    modo.add_argument('--rama')
    modo.add_argument('--barrido', action='store_true')
    parser.add_argument('--simular', action='store_true')
    parser.add_argument('--repo', default=os.environ.get('GITHUB_REPOSITORY'))
    args = parser.parse_args()
    if not args.repo:
        parser.error('falta --repo (o GITHUB_REPOSITORY)')

    limpiador = Limpiador(args.repo, args.simular)
    if args.pr is not None:
        limpiador.por_ref([f'refs/pull/{args.pr}/merge', f'refs/pull/{args.pr}/head'], 'PR cerrado')
    elif args.rama is not None:
        if args.rama in RAMAS_LARGAS:
            print(f"{args.rama} es una rama larga: no se toca.")
            return 0
        limpiador.por_ref([f'refs/heads/{args.rama}'], 'rama borrada')
    else:
        limpiador.barrido()
    limpiador.resumen()
    return 0


if __name__ == '__main__':
    sys.exit(main())
