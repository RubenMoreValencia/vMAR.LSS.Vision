import hashlib
import importlib.util
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location("audit_dataset", Path(__file__).resolve().parents[1] / "tools/audit_dataset.py")
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

class AuditTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.addCleanup(self.tmp.cleanup)

    def manifest(self, rows):
        p = self.root / "manifest.tsv"
        p.write_text("\t".join(mod.FIELDS)+"\n"+"\n".join("\t".join(r) for r in rows)+"\n", encoding="utf-8")
        return p

    def image(self, name, data):
        (self.root/name).write_bytes(data)
        return hashlib.sha256(data).hexdigest()

    def test_valid(self):
        a = self.image("a.pgm", b"P2\n1 1\n255\n0\n")
        b = self.image("b.pgm", b"P2\n1 1\n255\n255\n")
        r = mod.audit(self.manifest([
            ["d1","train","limpio","a.pgm",a,"a","synthetic"],
            ["d2","test","ruido","b.pgm",b,"b","synthetic"]]))
        self.assertEqual(r["filas"], 2)
        self.assertEqual(r["documentos_por_particion"]["test"], 1)

    def test_leakage(self):
        a = self.image("a.pgm", b"P2\n1 1\n255\n0\n")
        with self.assertRaisesRegex(ValueError, "contenido repetido"):
            mod.audit(self.manifest([
                ["d1","train","s","a.pgm",a,"a","synthetic"],
                ["d2","test","s","a.pgm",a,"a","synthetic"]]))
        with self.assertRaisesRegex(ValueError, "documento en varias"):
            mod.audit(self.manifest([
                ["d1","train","s","a.pgm",a,"a","synthetic"],
                ["d1","test","s","a.pgm",a,"a","synthetic"]]))

    def test_hash_and_path(self):
        self.image("a.pgm", b"x")
        with self.assertRaisesRegex(ValueError, "SHA-256"):
            mod.audit(self.manifest([["d","test","s","a.pgm","0"*64,"x","synthetic"]]))
        with self.assertRaisesRegex(ValueError, "fuera"):
            mod.audit(self.manifest([["d","test","s","../a.pgm","0"*64,"x","synthetic"]]))

if __name__ == "__main__":
    unittest.main()
