"""Independent byte, coverage and frozen Beta.6 checks for the assistant."""
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from generate_assistant import compile_sources, decoded
from runtime_notes import records, MARKED


def fnv(data):
    h = 2166136261
    for b in data:
        h = (h ^ b) * 16777619 & 0xffffffff
    return h


class AssistantDataTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = (ROOT / "build/package/wissen.txt").read_bytes()
        cls.manifest = json.loads((ROOT / "build/assistant-manifest.json").read_text())
        cls.navigation = json.loads((ROOT / "build/navigation-manifest.json").read_text())
        cls.knowledge = json.loads((ROOT / "build/knowledge-manifest.json").read_text())
        cls.baseline = ROOT.parent / "native-backups/2026-11-23_before_assistant_beta7"

    def test_all_frozen_articles_and_media_survive(self):
        path = self.baseline / "physik_hh3_native_v2_0_0_beta_6_test.zip"
        if not path.is_file(): self.skipTest("Optional frozen Beta.6 reference not installed")
        self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),
            "bd74a29f2a28cd79fa46b37c3255fae029d2ff1728ec05f0ca0c548f915b9e27")
        with zipfile.ZipFile(path) as z:
            frozen = z.read("wissen.txt")
            self.assertEqual(self.data[:319764], frozen[:319764])
            old=z.read("bilder.dat")
            media=json.loads((ROOT/"build/media-manifest.json").read_text())
            current=(ROOT/"build/package/bilder.dat").read_bytes()
            entries={e["id"]:e for e in media["entries"]}
            for i in range(39):
                key,fields=decoded(old[34+224*i:34+224*(i+1)])
                entry=entries[key]
                self.assertEqual(old[fields[2]:fields[2]+fields[3]],current[entry["start"]:entry["start"]+entry["length"]])
            native = json.loads((self.baseline / "knowledge.json").read_text())
            self.assertEqual(len(native), 32)
            for entry, source in zip(self.knowledge["entries"][:32], native):
                body = (source["title"] + "\n\n" + source["text"] + "\n").encode("ascii")
                self.assertEqual(self.data[entry["start"]:entry["start"]+entry["length"]], body)
                self.assertEqual(frozen[entry["start"]:entry["start"]+entry["length"]], body)

    def test_all_254_old_native_calculator_records_byte_identical(self):
        if not self.baseline.is_dir(): self.skipTest("Optional frozen Beta.6 reference not installed")
        with zipfile.ZipFile(self.baseline / "native_beta6_sources.zip") as sources:
            name = next(n for n in sources.namelist() if n.endswith("src/catalog_index.inc"))
            index = sources.read(name).decode("ascii")
        current = json.loads((ROOT / "build/catalog-manifest.json").read_text())
        entries = {e["category"]: e for e in current["categories"]}
        with zipfile.ZipFile(self.baseline / "physik_hh3_native_v2_0_0_beta_6_test.zip") as z:
            old = z.read("wissen.txt")
        count = 0
        for category, start, size, width, crc in re.findall(r'\{"([^"]+)",(\d+),(\d+),(\d+),(\d+)u\}', index):
            start, size, width, crc = map(int, (start, size, width, crc))
            new = entries[category]
            self.assertEqual((size, width, crc), (new["count"], new["width"], new["checksum"]))
            self.assertEqual(old[start:start+size*width], self.data[new["start"]:new["start"]+size*width])
            count += size
        self.assertEqual(count, 254)
        self.assertEqual(current["workflows"], 275)

    def test_binary_graph_exact_source_and_explicit_coverage(self):
        source, quantities, conditions, rules, classes, coverage, _ = compile_sources()
        m = self.manifest
        self.assertEqual(m["quantities"], [list(q) for q in quantities])
        self.assertEqual(m["conditions"], [list(c) for c in conditions])
        self.assertEqual(m["rules"], json.loads(json.dumps(rules)))
        block = self.data[m["rule_start"]:]
        self.assertEqual(len(block), len(rules)*36)
        self.assertEqual(fnv(block), m["rule_checksum"])
        for i, rule in enumerate(rules):
            output, count, reserved, *tail = struct.unpack_from(">HBB8H4I", block, i*36)
            self.assertEqual((output, count, reserved), (rule["output"], len(rule["inputs"]), 0))
            self.assertEqual(tail[:8], rule["inputs"]+[65535]*(8-count))
            self.assertEqual(sum(w<<(32*j) for j,w in enumerate(tail[8:])), rule["conditions"])
        self.assertLessEqual(len(conditions), 128)
        self.assertGreater(len(conditions),64)
        from source_records import knowledge_records
        records=knowledge_records()
        self.assertEqual(set(coverage) | set(classes),
            {f"legacy:{i}" for i in range(146,514)} | {f"native:{r['id']}" for r in records if r.get("kind")!="exercise"})
        self.assertFalse(set(coverage) & set(classes))
        self.assertEqual(self.navigation["unique"], 514+len(records))
        self.assertEqual([s["unique"] for s in self.navigation["mode_stats"]],
                         [201+sum(r.get("kind")=="exercise" for r in records),445,445,445])
        self.assertTrue(source["families"])

    def test_fixed_records_checksums_and_indices(self):
        for name, table in self.manifest["tables"].items():
            start, count, width = (table[k] for k in ("start", "count", "width"))
            block = self.data[start:start+count*width]
            self.assertEqual(fnv(block), table["checksum"])
            rows = [decoded(block[i*width:(i+1)*width]) for i in range(count)]
            if name == "Quantities":
                self.assertEqual(rows, [tuple(q) for q in self.manifest["quantities"]])
                self.assertEqual([q[1].casefold() for q in rows], sorted(q[1].casefold() for q in rows))
                self.assertEqual(sum(q[3] for q in rows), 6)
            if name == "Conditions":
                self.assertEqual([(row[0],sum(w<<(32*j) for j,w in enumerate(row[1:]))) for row in rows],
                                 [tuple(c) for c in self.manifest["conditions"]])
            if name == "Details":
                self.assertEqual(rows, [tuple(r["detail"]) for r in self.manifest["rules"]])

    def test_inequalities_and_types_do_not_invent_equalities(self):
        m = self.manifest
        ids = {q[0]: i for i, q in enumerate(m["quantities"])}
        for a,b in [("photon.lambda","particle.lambda"),("unc.sv","unc.svmin"),
                    ("lc.Q","lc.Qmax"),("field.Phi","field.PhiClosed")]:
            self.assertNotEqual(ids[a], ids[b])
        self.assertTrue(any(r["output"]==ids["atom.threshold"] for r in m["rules"]))
        self.assertFalse(any(r["output"]==ids["atom.before"] for r in m["rules"]))
        for chapter in (434,436,474,475):
            self.assertEqual(m["classifications"]["legacy:"+str(chapter)][0], "procedure")
            self.assertFalse(any(chapter in r["refs"] for r in m["rules"]))
        for r in m["rules"]:
            if 482 in r["refs"]:
                self.assertEqual(set(r["inputs"]), {ids["lc."+q] for q in ("omega","Qmax","t","phase0")})
            if 511 in r["refs"]:
                self.assertEqual(set(r["inputs"]), {ids["osc."+q] for q in ("E","D","x")})

    def test_runtime_notes_exact_literals_and_integrity(self):
        notes = records()
        entries = self.knowledge["notes"]["entries"]
        self.assertGreater(sum(map(len, notes)), 20000)
        self.assertEqual(len(notes), len(entries))
        for raw, entry in zip(notes, entries):
            block = self.data[entry["start"]:entry["start"]+entry["length"]]
            self.assertEqual(block, raw)
            self.assertEqual(fnv(block), entry["checksum"])
        self.assertEqual(hashlib.sha256(b"\0".join(notes)).hexdigest()[:24], self.knowledge["notes"]["identity"])

    def test_existing_math_source_only_text_storage_changed(self):
        if not self.baseline.is_dir(): self.skipTest("Optional frozen Beta.6 reference not installed")
        signatures = {
            "const std::string& message){error=message;return false;}":
                "const char* message){error=message;return false;}",
            "const std::string& text){error=text;return false;}":
                "const char* text){error=text;return false;}",
            "const std::string& text){b.error=text;return false;}":
                "const char* text){b.error=text;return false;}",
        }
        with zipfile.ZipFile(self.baseline / "native_beta6_sources.zip") as z:
            for module in ("mechanics", "fields", "optics", "analysis", "simulation"):
                filename = "src/" + module + ".cpp"
                name = next(n for n in z.namelist() if n.endswith(filename))
                old = z.read(name).decode("ascii").replace("\r\n", "\n")
                new = (ROOT / filename).read_text(encoding="ascii")
                new = MARKED.sub(lambda m: m[2], new)
                new = new.replace('#ifdef PHYSIK_DATA_CATALOG\nbool bad(std::string& e,const std::string& message){e=message;return false;}\n#endif\n', '')
                for after, before in signatures.items():
                    new = new.replace(after, before)
                if module=="optics":
                    # New operators precede the old switch; every old branch is identical.
                    self.assertEqual(new[new.index("  case Angle:"):],old[old.index("  case Angle:"):])
                    old_specs={line.split('"')[1]:line.rstrip(',') for line in old.splitlines() if line.startswith(' {"O_')}
                    new_specs={line.split('"')[1]:line.rstrip(',') for line in new.splitlines() if line.startswith(' {"O_')}
                    self.assertEqual(len(old_specs),71)
                    self.assertEqual({key:new_specs[key] for key in old_specs},old_specs)
                    continue
                self.assertEqual(new, old, module + " numerical implementation changed")

    def test_all_50_pdf_rows_and_added_card_links(self):
        pdf = json.loads((ROOT / "sources/pdf7.json").read_text())
        self.assertEqual([r[0] for r in pdf["audit"]], list(range(1,51)))
        self.assertEqual(len(pdf["cards"]),20)
        for _, _, _, refs, _ in pdf["audit"]:
            self.assertLessEqual(set(refs), set(self.navigation["unique_refs"]))
        for card in pdf["cards"]:
            for mode in ("ByTopic", "Alphabet"):
                self.assertIn("native:"+card["id"], self.navigation["modes"][mode]["unique_refs"])


if __name__ == "__main__":
    unittest.main()
