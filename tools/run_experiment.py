"""Ejecuta la linea base de centroides sobre lineas PGM auditadas."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from audit_dataset import audit, sha256_file

def run(manifest, glyphs, executable, resources, output, gap):
    manifest, glyphs = Path(manifest).resolve(), Path(glyphs).resolve()
    executable, resources, output = (Path(p).resolve() for p in (executable, resources, output))
    if gap < 1 or not executable.is_file() or not resources.is_dir() or output.exists():
        raise ValueError("Parametros invalidos o salida existente")
    report = audit(manifest)
    with manifest.open(encoding="utf-8", newline="") as f:
        rows = list(csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE))
    train = {r["documento"] for r in rows if r["particion"] == "train"}
    held_hashes = {r["sha256"] for r in rows if r["particion"] != "train"}
    test = [r for r in rows if r["particion"] == "test"]
    if not train or not test:
        raise ValueError("Se requieren train y test")
    examples, hashes = [], []
    with glyphs.open(encoding="utf-8", newline="") as f:
        reader = csv.DictReader(f, delimiter="\t", quoting=csv.QUOTE_NONE)
        if reader.fieldnames != ["documento","imagen","sha256","unicode"]:
            raise ValueError("Encabezado de glifos incorrecto")
        for r in reader:
            if None in r or any(v is None for v in r.values()) or r["documento"] not in train:
                raise ValueError("Glifo fuera de train o fila invalida")
            p = (glyphs.parent/r["imagen"]).resolve()
            if Path(r["imagen"]).is_absolute() or not p.is_relative_to(glyphs.parent) or not p.is_file():
                raise ValueError("Ruta de glifo invalida")
            if r["sha256"] in held_hashes:
                raise ValueError("Glifo de entrenamiento identico a imagen reservada")
            if sha256_file(p) != r["sha256"]:
                raise ValueError("Hash de glifo incorrecto")
            code = int(r["unicode"])
            if code < 33 or code > 0x10ffff or 0x7f <= code <= 0x9f or 0xd800 <= code <= 0xdfff:
                raise ValueError("Codigo Unicode invalido")
            if any(c in str(p) for c in "\t\r\n"):
                raise ValueError("Ruta de glifo invalida")
            examples.append((code,p))
            hashes.append({"documento":r["documento"],"sha256":r["sha256"],"unicode":code})
    if not examples or len(examples)>4096 or not 2<=len({x[0] for x in examples})<=256:
        raise ValueError("Se requieren 2..256 clases y hasta 4096 glifos")
    predictions, log = [], []
    with tempfile.TemporaryDirectory() as tmp:
        training = Path(tmp)/"training.tsv"
        training.write_text("".join(f"{c}\t{p}\n" for c,p in examples),encoding="utf-8")
        for r in test:
            p = (manifest.parent/r["imagen"]).resolve()
            proc = subprocess.run([str(executable),str(training),str(p),str(resources),str(gap)],
                                  capture_output=True,text=True,encoding="utf-8")
            if proc.returncode == 3:
                raw = lex = ""
                accepted = "0"
            elif proc.returncode == 0:
                lines = proc.stdout.splitlines()
                if len(lines)!=2 or any("\t" in s for s in lines):
                    raise ValueError("Salida del consumidor incorrecta")
                raw,lex = lines
                accepted = "1"
            else:
                raise ValueError(f"Fallo del consumidor: {proc.stderr.strip()}")
            predictions.append([r["documento"],r["estrato"],accepted,r["referencia"],raw,lex])
            log.append({"imagen":r["imagen"],"codigo":proc.returncode,"diagnostico":proc.stderr.strip()})
    provenance = {"banco":report,"glifos_manifest_sha256":sha256_file(glyphs),
                  "glifos":hashes,"ejecutable_sha256":sha256_file(executable),
                  "recursos":{str(p.relative_to(resources)):sha256_file(p)
                              for p in sorted(resources.rglob("*")) if p.is_file()},
                  "config":{"gap":gap,"modelo":"centroides globales","beam":4,
                            "visual_scale":1,"unknown_penalty":1,"min_gain":0.1},
                  "ejecuciones":log}
    output.mkdir(parents=True,exist_ok=False)
    with (output/"predicciones.tsv").open("w",encoding="utf-8",newline="") as f:
        w=csv.writer(f,delimiter="\t",lineterminator="\n",quoting=csv.QUOTE_NONE)
        w.writerow(["documento","estrato","aceptado","referencia","visual","lexico"])
        w.writerows(predictions)
    (output/"provenance.json").write_text(json.dumps(provenance,ensure_ascii=False,indent=2),encoding="utf-8")

def main():
    p=argparse.ArgumentParser()
    for name in ("manifest","glyphs","executable","resources","output"):
        p.add_argument("--"+name,required=True)
    p.add_argument("--gap",type=int,default=8)
    a=p.parse_args()
    try:
        run(a.manifest,a.glyphs,a.executable,a.resources,a.output,a.gap)
    except (ValueError,OSError,UnicodeError) as e:
        print(f"ERROR: {e}",file=sys.stderr)
        return 1
    print("Experimento registrado:",a.output)
    return 0
if __name__=="__main__":
    sys.exit(main())
