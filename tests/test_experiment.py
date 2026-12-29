import csv
import hashlib
import json
from pathlib import Path
import subprocess
import shutil
import sys
import tempfile

def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def pgm(p, w, h, pixels):
    p.write_bytes((f"P2\n{w} {h}\n255\n"+" ".join(map(str,pixels))+"\n").encode())

def table(p, header, rows):
    with p.open("w",encoding="utf-8",newline="") as f:
        w=csv.writer(f,delimiter="\t",lineterminator="\n",quoting=csv.QUOTE_NONE)
        w.writerow(header);w.writerows(rows)

def shape(t):
    w=2 if t==0 else 12
    h=2 if t==1 else 12
    return w,h,[0 if t!=2 or x==y or x==y+1 else 255
                for y in range(h) for x in range(w)]

def main():
    executable,resources,runner=sys.argv[1:4]
    with tempfile.TemporaryDirectory() as tmp:
        root=Path(tmp)
        glyphs=[]
        for t,code in enumerate([97,103,117]):
            w,h,p=shape(t)
            name=f"g{t}.pgm"
            pgm(root/name,w,h,p)
            glyphs.append(["train_doc",name,sha(root/name),code])
        pixels=[255]*(80*16)
        for x,t in zip([1,10,25,41],[0,1,2,0]):
            w,h,p=shape(t)
            for y in range(h):
                pixels[(y+2)*80+x:(y+2)*80+x+w]=p[y*w:(y+1)*w]
        pgm(root/"line.pgm",80,16,pixels)
        table(root/"manifest.tsv",
              ["documento","particion","estrato","imagen","sha256","referencia","licencia"],
              [["train_doc","train","sintetico","g0.pgm",sha(root/"g0.pgm"),"a","synthetic"],
               ["test_doc","test","sintetico","line.pgm",sha(root/"line.pgm"),"agua","synthetic"]])
        table(root/"glyphs.tsv",["documento","imagen","sha256","unicode"],glyphs)
        subprocess.run([sys.executable,runner,"--manifest",str(root/"manifest.tsv"),
                        "--glyphs",str(root/"glyphs.tsv"),"--executable",executable,
                        "--resources",resources,"--output",str(root/"result")],check=True)
        with (root/"result/predicciones.tsv").open(encoding="utf-8") as f:
            rows=list(csv.DictReader(f,delimiter="\t"))
        assert len(rows)==1 and rows[0]["visual"]=="agua" and rows[0]["lexico"]=="agua"
        p=json.loads((root/"result/provenance.json").read_text())
        assert p["banco"]["documentos"]==2
        if len(sys.argv)>4:
            shutil.copytree(root/"result",Path(sys.argv[4]))
    print("PASS experiment smoke")

if __name__=="__main__":
    main()
