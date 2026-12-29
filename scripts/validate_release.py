"""Auditoria local de distribucion. No publica ni modifica repositorios remotos."""
import argparse
import json
from pathlib import Path
import platform
import subprocess
import sys
import tempfile

def run(cmd):
    subprocess.run([str(x) for x in cmd],check=True)

def test_names(build):
    raw=subprocess.check_output(["ctest","--test-dir",str(build),"--show-only=json-v1"],text=True)
    return sorted(t["name"] for t in json.loads(raw)["tests"])

def read_cache(build):
    cache={}
    for line in (build/"CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith(("//","#")) or "=" not in line or ":" not in line.split("=",1)[0]:
            continue
        k,v=line.split("=",1)
        cache[k.split(":",1)[0]]=v
    return cache

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--build",default="build-vision")
    p.add_argument("--skip-sanitizers",action="store_true")
    a=p.parse_args()
    root=Path(__file__).resolve().parents[1]
    build=Path(a.build).resolve()
    cache=read_cache(build)
    if cache.get("VMAR_LV_BUILD_DOCUMENT_BUNDLE") not in ("ON","TRUE","1"):
        raise SystemExit("Configure VMAR_LV_BUILD_DOCUMENT_BUNDLE=ON")
    receipt={"platform":platform.platform(),"checks":{},"scope":"local technical validation"}
    report=build/"h08b-acceptance.json"
    try:
        run(["cmake","--build",build,"--parallel"])
        run(["ctest","--test-dir",build,"--output-on-failure","--no-tests=error"])
        receipt["checks"]["release_ctest"]="passed"
        run([sys.executable,root/"scripts/validate_install.py","--build",build])
        receipt["checks"]["installed_consumer"]="passed"
        if a.skip_sanitizers:
            receipt["checks"]["asan_ubsan"]="skipped"
        else:
            flags=[]
            for key,val in cache.items():
                if key.lower().startswith("vmar") and key.endswith("_DIR") and val and not val.endswith("-NOTFOUND"):
                    flags.append(f"-D{key}={val}")
            if cache.get("CMAKE_PREFIX_PATH"):
                flags.append("-DCMAKE_PREFIX_PATH="+cache["CMAKE_PREFIX_PATH"])
            compiler=cache.get("CMAKE_C_COMPILER","clang")
            mlp=cache.get("VMAR_LV_WITH_MLP","OFF")
            if mlp not in ("ON","OFF","TRUE","FALSE","1","0"):
                raise ValueError("Valor VMAR_LV_WITH_MLP no reconocido")
            expected=test_names(build)
            with tempfile.TemporaryDirectory(prefix="vmar-vision-sanitize-") as tmp:
                run(["cmake","-S",root,"-B",tmp,
                     f"-DCMAKE_C_COMPILER={compiler}","-DCMAKE_BUILD_TYPE=Debug",
                     "-DVMAR_LV_BUILD_TESTS=ON","-DVMAR_LV_WITH_LEXICO=ON",
                     "-DVMAR_LV_BUILD_DOCUMENT_BUNDLE=ON",f"-DVMAR_LV_WITH_MLP={mlp}",
                     "-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer",
                     "-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined",
                     "-DCMAKE_SHARED_LINKER_FLAGS=-fsanitize=address,undefined",*flags])
                run(["cmake","--build",tmp,"--parallel"])
                actual=test_names(tmp)
                if not expected or actual!=expected:
                    raise ValueError("La suite sanitizada difiere de Release: "+
                                     str(sorted(set(expected)^set(actual))))
                run(["ctest","--test-dir",tmp,"--output-on-failure","--no-tests=error"])
                receipt["sanitized_test_count"]=len(actual)
            receipt["checks"]["asan_ubsan"]="passed"
        receipt["status"]="passed" if not a.skip_sanitizers else "partial"
    except (subprocess.CalledProcessError,OSError,ValueError) as e:
        receipt["status"]="failed"
        receipt["error"]=str(e)
        raise
    finally:
        report.write_text(json.dumps(receipt,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
        print("Expediente:",report)
    return 0

if __name__=="__main__":
    sys.exit(main())
