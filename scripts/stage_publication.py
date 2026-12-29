"""Prepara una copia local verificada. Nunca ejecuta Git ni publica."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

import release_manifest as manifest

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--dest",required=True,help="Carpeta nueva fuera del proyecto")
    a=p.parse_args()
    root=manifest.ROOT
    dest=Path(a.dest).expanduser().resolve()
    if dest.exists() or dest==root or dest.is_relative_to(root) or not dest.parent.is_dir():
        raise SystemExit("Destino existente, interno o con padre inexistente")
    subprocess.run([sys.executable,str(root/"scripts/release_manifest.py"),"--verify"],
                   cwd=root,check=True)
    receipt=json.loads((root/"docs/ACEPTACION_H08B.json").read_text(encoding="utf-8"))
    if receipt.get("status")!="passed" or any(receipt.get("checks",{}).get(k)!="passed"
        for k in ("release_ctest","installed_consumer","asan_ubsan")):
        raise SystemExit("Se requiere expediente tecnico H08b aprobado")
    if not (root/".providers/sources.lock.json").is_file():
        raise SystemExit("Falta lock de proveedores")
    paths=manifest.files()+[root/"SHA256SUMS"]
    tmp=Path(tempfile.mkdtemp(prefix=".vision-stage-",dir=dest.parent))
    try:
        for src in paths:
            target=tmp/src.relative_to(root)
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(src,target)
        subprocess.run([sys.executable,str(tmp/"scripts/release_manifest.py"),"--verify"],
                       cwd=tmp,check=True)
        tmp.rename(dest)
    finally:
        if tmp.exists(): shutil.rmtree(tmp)
    print("PASS H08c carpeta local:",dest)

if __name__=="__main__":
    main()
