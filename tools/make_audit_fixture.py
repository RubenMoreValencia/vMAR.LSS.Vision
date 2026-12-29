"""Crea un banco sintetico pequeno para pruebas del auditor."""
import csv
import hashlib
from pathlib import Path
import sys

root = Path(sys.argv[1])
root.mkdir(parents=True, exist_ok=True)
rows = []
for i, (doc, split) in enumerate([("d1","train"),("d1","train"),
                                   ("d2","calibration"),("d3","test")]):
    data = f"P2\n1 1\n255\n{i}\n".encode()
    name = f"imagen{i}.pgm"
    (root/name).write_bytes(data)
    rows.append([doc,split,"sintetico",name,hashlib.sha256(data).hexdigest(),
                 f"muestra{i}","synthetic"])
with (root/"manifest.tsv").open("w",encoding="utf-8",newline="") as f:
    w=csv.writer(f,delimiter="\t",lineterminator="\n",quoting=csv.QUOTE_NONE)
    w.writerow(["documento","particion","estrato","imagen","sha256","referencia","licencia"])
    w.writerows(rows)
