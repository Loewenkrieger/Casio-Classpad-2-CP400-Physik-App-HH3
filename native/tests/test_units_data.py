"""Unit factors, all calculator inputs, packet integrity and frozen Beta.11 lists."""
import copy
import hashlib
import json
from pathlib import Path
import re
import sys
import unittest
from unittest.mock import patch
import zipfile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import unit_records
from generate_assistant import decoded
from packet_records import checksum


class UnitDataTests(unittest.TestCase):
    def test_all_449_inputs_and_defaults(self):
        report=unit_records.audit()
        self.assertEqual(report["calculators"],449)
        self.assertEqual((report["families"],report["choices"]),(37,138))
        names={w["id"] for w in report["workflows"]}
        self.assertTrue({"FIT_F2","FIT_FN","FIT_L2","FIT_LN"}<=names)
        self.assertTrue(all(w["parameters"] for w in report["workflows"]))

    def test_packet_rows_and_scales_equal_source(self):
        data=(ROOT/"build/package/wissen.txt").read_bytes()
        manifest=json.loads((ROOT/"build/catalog-manifest.json").read_text())["units"]
        self.assertEqual(unit_records.validate(data,manifest["offset"],manifest),manifest["total_bytes"])
        source={f["base"]:f["options"] for f in unit_records.source()["families"]}
        for family in manifest["families"]:
            rows=[]
            for i in range(family["count"]):
                begin=family["start"]+i*family["width"]
                name,factor=decoded(data[begin:begin+family["width"]]);rows.append([name,float(factor)])
            self.assertEqual(rows,source[family["base"]])
        self.assertEqual(dict(source["m"])["pm"],1e-12)
        self.assertEqual(dict(source["J"])["eV"],1.602176634e-19)
        self.assertEqual(dict(source["m^2"])["cm^2"],1e-4)
        self.assertEqual(dict(source["m^3"])["cm^3"],1e-6)
        self.assertNotIn("Hz",dict(source["rad/s"]))
        self.assertEqual(source["1"],[["1",1]])

    def test_frozen_lists_not_regenerated_from_new_catalog(self):
        backup=ROOT.parent/"native-backups/2026-11-25_before_units_beta12"
        old=backup/"physik_hh3_native_v2_0_0_beta_11_test.zip"
        if not old.is_file(): self.skipTest("Optional frozen Beta.11 reference not installed")
        self.assertEqual(hashlib.sha256(old.read_bytes()).hexdigest(),"241183fd43265b48040032a234e2f2efb719c04e6f82286e784166f1ac627f62")
        fixture=(ROOT/"tests/units_beta11.hpp").read_text(encoding="ascii")
        with zipfile.ZipFile(backup/"native_beta11_sources.zip") as archive:
            for module,name in (("calculator","unitOptions"),("extensions","nativeUnits"),("kinematics","kinematicsUnits")):
                before=archive.read(next(n for n in archive.namelist() if n.endswith("src/"+module+".cpp"))).decode("ascii").replace("\r\n","\n")
                pattern=r"std::vector<Unit> "+name+r"\([^\n]+\)\{.*?\n\}"
                original=re.search(pattern,before,re.S)[0]
                self.assertEqual(re.search(pattern,fixture,re.S)[0],original)

    def test_bad_units_rejected(self):
        original=json.loads((ROOT/"sources/units.json").read_text())
        for kind in ("zero","negative","infinite","duplicate","no_base"):
            value=copy.deepcopy(original)
            row=value["families"][0]
            if kind=="zero":row["options"][0][1]=0
            if kind=="negative":row["options"][1][1]=-1
            if kind=="infinite":row["options"][1][1]=float("inf")
            if kind=="duplicate":row["options"].append(row["options"][0])
            if kind=="no_base":row["options"].pop(0)
            with self.subTest(kind=kind),patch.object(unit_records.json,"loads",return_value=value):
                with self.assertRaises(AssertionError):unit_records.source()

    def test_corrupt_unit_blocks_detected(self):
        raw=(ROOT/"build/package/wissen.txt").read_bytes()
        manifest=json.loads((ROOT/"build/catalog-manifest.json").read_text())["units"]
        for offset in (manifest["offset"],manifest["families"][0]["start"],manifest["directory"]["start"]):
            data=bytearray(raw);data[offset]^=1
            with self.subTest(offset=offset),self.assertRaises(AssertionError):unit_records.validate(data,manifest["offset"],manifest)
        for entry in manifest["families"]:
            begin,end=entry["start"],entry["start"]+entry["width"]*entry["count"]
            self.assertEqual(checksum(raw[begin:end]),entry["checksum"])


if __name__=="__main__":unittest.main()
