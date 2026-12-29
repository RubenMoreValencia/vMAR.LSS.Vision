"""Instala en un prefijo temporal y compila un consumidor fuera del arbol."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile

def call(args, **kwargs):
    subprocess.run([str(x) for x in args],check=True,**kwargs)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--build",default="build-vision")
    a=p.parse_args()
    root=Path(__file__).resolve().parents[1]
    build=Path(a.build).resolve()
    cache={}
    for line in (build/"CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith(("//","#")) or "=" not in line or ":" not in line.split("=",1)[0]:
            continue
        key,val=line.split("=",1)
        cache[key.split(":",1)[0]]=val
    if cache.get("VMAR_LV_BUILD_DOCUMENT_BUNDLE") not in ("ON","TRUE","1"):
        raise SystemExit("Configure VMAR_LV_BUILD_DOCUMENT_BUNDLE=ON")
    resources=(build/"lex_resources.txt").read_text(encoding="utf-8").splitlines()[0]
    flags=[]
    for key in ("vmar_image_DIR","vmar_prototypes_DIR","CMAKE_PREFIX_PATH"):
        val=cache.get(key)
        if val and not val.endswith("-NOTFOUND"):
            flags.append(f"-D{key}={val}")
    with tempfile.TemporaryDirectory(prefix="vmar-vision-install-") as tmp:
        t=Path(tmp);prefix=t/"prefix";src=t/"consumer";out=t/"build"
        call(["cmake","--install",build,"--prefix",prefix])
        shutil.copytree(root/"examples/installed_consumer",src)
        call(["cmake","-S",src,"-B",out,f"-Dvmar_lss_vision_DIR={next(prefix.rglob('vmar_lss_visionConfig.cmake')).parent}",*flags])
        call(["cmake","--build",out,"--parallel"])
        call([out/"vision_consumer",resources])
    print("PASS H08a instalacion y consumidor externo")

if __name__=="__main__":
    main()
