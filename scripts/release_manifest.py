"""Genera o verifica hashes del arbol fuente seleccionado."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
DIRS=("include","src","cmake","docs","examples","reference","scripts","tests","tools")
EXCLUDE={".DS_Store","SHA256SUMS","__pycache__",".git"}

def digest(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for block in iter(lambda:f.read(1024*1024),b""):
            h.update(block)
    return h.hexdigest()

def files():
    found=set()
    for p in ROOT.iterdir():
        if p.is_file() and (p.suffix in (".c",".sh",".py") or p.name in
           ("CMakeLists.txt","README.md","CHANGELOG.md","LICENSE","RELEASE_ID.json",
            ".gitignore",".gitattributes")):
            found.add(p)
    for name in DIRS:
        d=ROOT/name
        if d.is_dir():
            for p in d.rglob("*"):
                if any(x in EXCLUDE or x.startswith("build-") for x in p.relative_to(ROOT).parts):
                    continue
                if p.is_symlink():
                    raise ValueError(f"Enlace simbolico no admitido: {p}")
                if p.is_file():
                    found.add(p)
    lock=ROOT/".providers/sources.lock.json"
    if lock.is_file():
        found.add(lock)
    for p in found:
        if p.is_symlink():
            raise ValueError(f"Enlace simbolico no admitido: {p}")
    return sorted(found,key=lambda p:p.relative_to(ROOT).as_posix())

def main():
    p=argparse.ArgumentParser()
    g=p.add_mutually_exclusive_group(required=True)
    g.add_argument("--write",action="store_true")
    g.add_argument("--verify",action="store_true")
    p.add_argument("--version",default="0.1.0-rc.1")
    p.add_argument("--receipt",help="Expediente H08b aprobado generado por validate_release.py")
    a=p.parse_args()
    sums=ROOT/"SHA256SUMS"
    if a.write:
        receipt=None
        if a.receipt:
            receipt=json.loads(Path(a.receipt).read_text(encoding="utf-8"))
            if receipt.get("status")!="passed" or any(
                receipt.get("checks",{}).get(k)!="passed"
                for k in ("release_ctest","installed_consumer","asan_ubsan")):
                raise ValueError("El expediente no contiene todas las comprobaciones aprobadas")
            target=ROOT/"docs/ACEPTACION_H08B.json"
            target.parent.mkdir(exist_ok=True)
            target.write_text(json.dumps(receipt,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
        identity=ROOT/"RELEASE_ID.json"
        old=json.loads(identity.read_text(encoding="utf-8")) if identity.exists() else {}
        old.update({"project":"vMAR.LSS.Vision","software_version":a.version,
                    "release_state":"local-candidate","abi_revision":1,
                    "distribution_audit":"passed" if receipt else "unverified"})
        identity.write_text(json.dumps(old,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
        entries=[f"{digest(p)}  {p.relative_to(ROOT).as_posix()}\n" for p in files()]
        sums.write_text("".join(entries),encoding="utf-8")
    else:
        expected={}
        for line in sums.read_text(encoding="utf-8").splitlines():
            sha,name=line.split("  ",1)
            path=Path(name)
            if path.is_absolute() or ".." in path.parts or name in expected:
                raise ValueError("Entrada de manifiesto invalida")
            expected[name]=sha
        actual={p.relative_to(ROOT).as_posix():digest(p) for p in files()}
        if actual!=expected:
            changed=sorted(k for k in set(actual)|set(expected) if actual.get(k)!=expected.get(k))
            raise ValueError("Diferencias: "+", ".join(changed))
    print("PASS SHA256SUMS")
    return 0

if __name__=="__main__":
    try:
        sys.exit(main())
    except (ValueError,OSError) as e:
        print("ERROR:",e,file=sys.stderr)
        sys.exit(1)
