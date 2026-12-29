import argparse
import hashlib
import io
import json
import os
import re
import tarfile
import tempfile
import urllib.request
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CACHE = ROOT / ".providers"
LOCK = CACHE / "sources.lock.json"

OWNER = "RubenMoreValencia"

REPOS = [
    "vMAR",
    "vMAR.Prototypes",
    "vMAR.Image",
    "vMAR.LSS",
    "vMAR.LSS.ES",
    "vMAR.LSS.Lexico",
    "vMAR.LSS.PLN",
    "vMAR.MLP",
]


def descargar(url):
    solicitud = urllib.request.Request(
        url,
        headers={"User-Agent": "vMAR-LSS-Vision"}
    )
    with urllib.request.urlopen(solicitud, timeout=180) as respuesta:
        return respuesta.read()


def revision_publica(repo):
    url = f"https://api.github.com/repos/{OWNER}/{repo}/commits/HEAD"
    sha = json.loads(descargar(url))["sha"]

    if not re.fullmatch(r"[0-9a-f]{40}", sha):
        raise RuntimeError(f"SHA inválido para {repo}")

    return sha


def extraer_fuentes(contenido, destino):
    destino.mkdir(parents=True, exist_ok=True)

    with tarfile.open(
        fileobj=io.BytesIO(contenido),
        mode="r:gz"
    ) as archivo:

        for miembro in archivo:
            partes = Path(miembro.name).parts

            if len(partes) <= 1:
                continue

            relativas = partes[1:]

            if any(p in ("..", "/") for p in relativas):
                raise RuntimeError("Ruta insegura")

            ruta = destino.joinpath(*relativas)

            if miembro.isdir():
                ruta.mkdir(parents=True, exist_ok=True)

            elif miembro.isfile():
                ruta.parent.mkdir(parents=True, exist_ok=True)

                origen = archivo.extractfile(miembro)

                if origen is None:
                    raise RuntimeError("Archivo ilegible")

                ruta.write_bytes(origen.read())

                if miembro.mode & 0o111:
                    ruta.chmod(ruta.stat().st_mode | 0o111)

            else:
                raise RuntimeError(
                    f"Tipo de archivo no admitido: {miembro.name}"
                )


def obtener_proveedores(actualizar=False):
    CACHE.mkdir(parents=True, exist_ok=True)
    snapshots = CACHE / "snapshots"
    snapshots.mkdir(exist_ok=True)

    if LOCK.exists() and not actualizar:
        registro = json.loads(LOCK.read_text())
        carpeta = snapshots / registro["snapshot"]

        if not all(
            (carpeta / repo / "CMakeLists.txt").is_file()
            for repo in REPOS
        ):
            raise RuntimeError("Snapshot incompleto")

        print("=== REVISIONES REGISTRADAS ===")
        print(carpeta)
        return

    revisiones = {}

    for repo in REPOS:
        print(f"Consultando {repo}", flush=True)
        revisiones[repo] = revision_publica(repo)

    identificador = hashlib.sha256(
        json.dumps(revisiones, sort_keys=True).encode()
    ).hexdigest()[:20]

    carpeta = snapshots / identificador
    manifiesto = carpeta / "manifest.json"

    if carpeta.exists():
        previo = json.loads(manifiesto.read_text())

        if previo["commits"] != revisiones:
            raise RuntimeError("Conflicto de revisiones")

        hashes = previo["archive_sha256"]

    else:
        hashes = {}

        with tempfile.TemporaryDirectory(dir=snapshots) as temporal:
            trabajo = Path(temporal) / "sources"
            trabajo.mkdir()

            for repo, sha in revisiones.items():
                print(f"Descargando {repo} {sha}", flush=True)

                url = (
                    f"https://codeload.github.com/"
                    f"{OWNER}/{repo}/tar.gz/{sha}"
                )

                contenido = descargar(url)
                hashes[repo] = hashlib.sha256(contenido).hexdigest()

                extraer_fuentes(contenido, trabajo / repo)

                if not (trabajo / repo / "CMakeLists.txt").is_file():
                    raise RuntimeError(f"Fuente incompleta: {repo}")

            datos = {
                "commits": revisiones,
                "archive_sha256": hashes
            }

            (trabajo / "manifest.json").write_text(
                json.dumps(datos, indent=2)
            )

            os.replace(trabajo, carpeta)

    registro = {
        "snapshot": identificador,
        "commits": revisiones,
        "archive_sha256": hashes
    }

    archivo_temporal = LOCK.with_suffix(".tmp")

    archivo_temporal.write_text(
        json.dumps(registro, indent=2)
    )

    os.replace(archivo_temporal, LOCK)

    print("\n=== PROVEEDORES PREPARADOS ===")
    print(carpeta)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--update", action="store_true")
    args = parser.parse_args()

    obtener_proveedores(args.update)
