"""Auditoria local de un manifiesto TSV de documentos. Sin inferencia OCR."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import sys

FIELDS = ["documento", "particion", "estrato", "imagen", "sha256", "referencia", "licencia"]
SPLITS = ("train", "calibration", "test")

def sha256_file(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def audit(manifest):
    manifest = Path(manifest).resolve()
    base = manifest.parent
    docs, hashes = {}, {}
    counts = {s: 0 for s in SPLITS}
    rows = 0
    with manifest.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE)
        if reader.fieldnames != FIELDS:
            raise ValueError("Encabezado TSV incorrecto")
        for line, row in enumerate(reader, 2):
            if None in row or any(v is None for v in row.values()):
                raise ValueError(f"Fila {line}: numero de campos incorrecto")
            doc, split, stratum, name, digest, ref, license_ = (row[k] for k in FIELDS)
            if not doc or not stratum or not name or not license_ or split not in SPLITS:
                raise ValueError(f"Fila {line}: metadatos incompletos")
            path = (base / name).resolve()
            if Path(name).is_absolute() or not path.is_relative_to(base) or not path.is_file():
                raise ValueError(f"Fila {line}: imagen ausente o fuera del banco")
            actual = sha256_file(path)
            if actual != digest:
                raise ValueError(f"Fila {line}: SHA-256 incorrecto")
            if doc in docs and docs[doc] != split:
                raise ValueError(f"Fila {line}: documento en varias particiones")
            if actual in hashes and hashes[actual] != split:
                raise ValueError(f"Fila {line}: contenido repetido entre particiones")
            docs[doc], hashes[actual] = split, split
            counts[split] += 1
            rows += 1
    if not rows:
        raise ValueError("Banco vacio")
    return {"manifest_sha256": sha256_file(manifest), "filas": rows,
            "documentos": len(docs), "imagenes_distintas": len(hashes),
            "filas_por_particion": counts,
            "documentos_por_particion": {s: sum(v == s for v in docs.values()) for s in SPLITS}}

def main():
    p = argparse.ArgumentParser()
    p.add_argument("manifest")
    p.add_argument("--resumen-tsv", action="store_true")
    args = p.parse_args()
    try:
        r = audit(args.manifest)
    except (ValueError, OSError, UnicodeError) as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1
    if args.resumen_tsv:
        print("filas\tdocumentos\timagenes_distintas\ttrain\tcalibration\ttest")
        c = r["filas_por_particion"]
        print(r["filas"], r["documentos"], r["imagenes_distintas"],
              c["train"], c["calibration"], c["test"], sep="\t")
    else:
        print(json.dumps(r, ensure_ascii=False, indent=2))
    return 0

if __name__ == "__main__":
    sys.exit(main())
