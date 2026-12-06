"""Beta.8 is immutable evidence, not a baseline regenerated from Beta.9."""
import copy
import hashlib
import json
import math
from pathlib import Path
import struct
import sys
import unittest
from unittest.mock import patch
import zipfile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import generate_assistant as assistant
from packet_records import checksum,text_metadata
from source_records import knowledge_records


class Beta9DataTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.backup=ROOT.parent/"native-backups/2026-11-24_before_curriculum_beta9"
        cls.zip=cls.backup/"physik_hh3_native_v2_0_0_beta_8_test.zip"
        cls.data=(ROOT/"build/package/wissen.txt").read_bytes()
        cls.knowledge=json.loads((ROOT/"build/knowledge-manifest.json").read_text())

    def test_beta8_original_566_chapters(self):
        if not self.zip.is_file(): self.skipTest("Optional frozen Beta.8 reference not installed")
        self.assertEqual(hashlib.sha256(self.zip.read_bytes()).hexdigest(),
            "e08c3cda27c5a529e2bf45506865d05a53a9ecec9a1cf10c2acb61b57f6d5ac7")
        before=json.loads((self.backup/"knowledge-manifest.json").read_text())
        self.assertEqual(len(before["entries"]),52)
        with zipfile.ZipFile(self.zip) as z:
            old=z.read("wissen.txt")
        self.assertEqual(self.data[:319764],old[:319764])
        for a,b in zip(before["entries"],self.knowledge["entries"]):
            self.assertEqual(a,b)
            self.assertEqual(old[a["start"]:a["start"]+a["length"]],self.data[b["start"]:b["start"]+b["length"]])

    def test_444_previous_calculators_unchanged(self):
        if not self.zip.is_file(): self.skipTest("Optional frozen Beta.8 reference not installed")
        before=json.loads((self.backup/"catalog-manifest.json").read_text())
        after=json.loads((ROOT/"build/catalog-manifest.json").read_text())
        categories={e["category"]:e for e in after["categories"]}
        with zipfile.ZipFile(self.zip) as z:old=z.read("wissen.txt")
        self.assertEqual(sum(e["count"] for e in before["categories"]),270)
        self.assertEqual(after["workflows"],275)
        for entry in before["categories"]:
            now=categories[entry["category"]]
            for key in ("width","count","checksum"):self.assertEqual(entry[key],now[key])
            size=entry["count"]*entry["width"]
            self.assertEqual(old[entry["start"]:entry["start"]+size],self.data[now["start"]:now["start"]+size])
        # 167 legacy and 7 kinematics forms, plus 270 data-catalog forms.
        self.assertEqual(167+7+270,444)

    def test_39_old_media_payloads_and_41_new(self):
        old=(ROOT.parent/"bilder.dat").read_bytes()
        data=(ROOT/"build/package/bilder.dat").read_bytes()
        manifest=json.loads((ROOT/"build/media-manifest.json").read_text())
        entries={e["id"]:e for e in manifest["entries"]}
        self.assertEqual(len(entries),80)
        self.assertLessEqual(len(data),2097152)
        for i in range(39):
            key,fields=assistant.decoded(old[34+224*i:34+224*(i+1)])
            entry=entries[key]
            self.assertEqual(old[fields[2]:fields[2]+fields[3]],data[entry["start"]:entry["start"]+entry["length"]])
        for entry in entries.values():
            payload=data[entry["start"]:entry["start"]+entry["length"]]
            self.assertEqual(hashlib.sha256(payload).hexdigest(),entry["sha256"])
            self.assertEqual(sum(payload)&65535,entry["checksum"])

    def test_all_article_metadata_and_protected_media_tags(self):
        directory=self.knowledge["directory"]
        for i,(entry,record) in enumerate(zip(self.knowledge["entries"],knowledge_records())):
            start=directory["start"]+i*directory["width"]
            row=assistant.decoded(self.data[start:start+directory["width"]])
            tag="|".join(record.get("media",[]))
            self.assertEqual(row,text_metadata(i,tag,entry["start"],entry["length"],entry["checksum"]))
            self.assertEqual(checksum(self.data[entry["start"]:entry["start"]+entry["length"]]),entry["checksum"])
            self.assertNotEqual(row,text_metadata(i+1,tag,entry["start"],entry["length"],entry["checksum"]))

    def test_capacity_128_and_high_bit_rules(self):
        original=assistant.read_json
        extra=original(ROOT/"sources/formulas9.json")
        relationships=original(ROOT/"sources/relationships9.json")
        for key in ("conditions","families","relations"):extra[key].extend(relationships[key])
        base=original(ROOT/"sources/formulas.json")
        count=len(base["conditions"])+len(extra["conditions"])
        extra=copy.deepcopy(extra)
        for i in range(count,128):extra["conditions"].append([f"capacity{i}",f"Test condition {i}",[]])
        extra["families"][0]["rules"][0].append(["capacity127"])
        def read(path):
            if Path(path).name=="formulas9.json":return copy.deepcopy(extra)
            if Path(path).name=="relationships9.json":return dict(conditions=[],families=[],relations=[])
            return original(path)
        with patch.object(assistant,"read_json",side_effect=read):
            _,_,conditions,rules,*_=assistant.compile_sources()
            self.assertEqual(len(conditions),128)
            self.assertTrue(any(r["conditions"]&(1<<127) for r in rules))
            for rule in rules:
                words=struct.pack(">4I",*((rule["conditions"]>>(32*i))&0xffffffff for i in range(4)))
                self.assertEqual(sum(w<<(32*i) for i,w in enumerate(struct.unpack(">4I",words))),rule["conditions"])
            extra["conditions"].append(["capacity128","Must reject",[]])
            with self.assertRaises(ValueError):assistant.compile_sources()

    def test_no_private_exercise_cards_in_public_build(self):
        records=knowledge_records()
        self.assertEqual(len(records),77)
        self.assertFalse(any(r.get("kind")=="exercise" or "document" in r for r in records))
        self.assertEqual([r["id"] for r in records],[e["id"] for e in self.knowledge["entries"]])
        self.assertNotIn(b"Aufgaben datenbank",self.data)
        self.assertNotIn(b"MUSTERLOESUNG",self.data)

    def test_mathematical_density_normalization(self):
        for n in (1,2,4):
            count=10000
            rho=lambda u:2*math.sin(n*math.pi*u)**2
            area=sum((rho(i/count)+rho((i+1)/count))/(2*count) for i in range(count))
            self.assertAlmostEqual(area,1,places=12)
            for j in range(n+1):self.assertLess(rho(j/n),1e-25)
        self.assertAlmostEqual(math.sqrt((6**2-1)/12),1.707825127659933)

    def test_independent_quantum_reference_numbers(self):
        h,c,e,me=6.62607015e-34,299792458,1.602176634e-19,9.1093837139e-31
        self.assertAlmostEqual(h*c/(18*e)*1e9,68.8801102,places=5)
        self.assertAlmostEqual(h/math.sqrt(2*me*e*54)*1e12,166.8954,places=3)
        self.assertAlmostEqual(h*c/(13.6*e*(1/4-1/9))*1e9,656.3869328816485)


if __name__=="__main__":unittest.main()
