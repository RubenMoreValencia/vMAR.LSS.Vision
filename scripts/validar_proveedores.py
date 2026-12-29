import json
import os
import subprocess
from pathlib import Path

raiz = Path(__file__).resolve().parents[1]
cache = raiz / ".providers"

registro = json.loads(
    (cache / "sources.lock.json").read_text(encoding="utf-8")
)

identificador = registro["snapshot"]
fuentes = cache / "snapshots" / identificador
trabajo = raiz / "build-providers" / identificador
prefijo = trabajo / "install"

def ejecutar(comando):
    print("\n>>>", " ".join(map(str, comando)), flush=True)
    subprocess.run(
        list(map(str, comando)),
        check=True,
        cwd=raiz
    )

def validar(nombre, opciones=(), instalar=False):
    fuente = fuentes / nombre
    build = trabajo / nombre

    if not (fuente / "CMakeLists.txt").is_file():
        raise RuntimeError(f"Falta fuente: {nombre}")

    ejecutar([
        "cmake", "-S", fuente, "-B", build,
        "-DCMAKE_C_COMPILER=clang",
        "-DCMAKE_BUILD_TYPE=Release",
        f"-DCMAKE_PREFIX_PATH={prefijo}",
        f"-DCMAKE_INSTALL_PREFIX={prefijo}",
        "-DCMAKE_POSITION_INDEPENDENT_CODE=ON",
        *opciones
    ])

    ejecutar(["cmake", "--build", build, "--parallel"])
    ejecutar(["ctest", "--test-dir", build, "--output-on-failure",
              "--no-tests=error"])

    if instalar:
        ejecutar(["cmake", "--install", build])

    print(f"=== {nombre} PASS ===", flush=True)

trabajo.mkdir(parents=True, exist_ok=True)

validar(
    "vMAR.Prototypes",
    ["-DVMAR_PROTO_BUILD_TESTS=ON"],
    instalar=True
)

validar(
    "vMAR.Image",
    ["-DVMAR_IMAGE_BUILD_TESTS=ON"],
    instalar=True
)

validar(
    "vMAR.LSS",
    ["-DBUILD_TESTING=ON"],
    instalar=True
)

validar(
    "vMAR.LSS.ES",
    [
        "-DBUILD_TESTING=ON",
        f"-DVMAR_LSS_SOURCE_DIR={fuentes / 'vMAR.LSS'}"
    ]
)

validar(
    "vMAR.LSS.Lexico",
    [
        "-DBUILD_TESTING=ON",
        f"-DVMAR_LSS_ES_SOURCE_DIR={fuentes / 'vMAR.LSS.ES'}"
    ]
)

validar(
    "vMAR.LSS.PLN",
    [
        "-DBUILD_TESTING=ON",
        f"-DVMAR_LSS_LEXICO_SOURCE_DIR={fuentes / 'vMAR.LSS.Lexico'}",
        f"-DVMAR_LSS_ES_SOURCE_DIR={fuentes / 'vMAR.LSS.ES'}",
        "-DLSS_H13_R_BRIDGE=OFF"
    ]
)

print("\n=== H00-R1 PROVEEDORES BASE PASS ===")
print("Prefijo:", prefijo)
