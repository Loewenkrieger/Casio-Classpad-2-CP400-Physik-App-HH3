"""Reviewed general quantities and immutable Beta.10 physics content."""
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
import generate_assistant as generator
from runtime_notes import MARKED


class GeneralDataTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source=generator.read_json(ROOT/"sources/quantity_groups.json")
        cls.manifest=generator.read_json(ROOT/"build/assistant-manifest.json")
        cls.raw=(ROOT/"build/package/wissen.txt").read_bytes()
        cls.baseline=ROOT.parent/"native-backups/2026-11-25_before_general_beta11"

    def test_every_quantity_reviewed_and_no_overlap(self):
        _,quantities,*_=generator.compile_sources()
        expected={q[0] for q in quantities if not q[3]}
        groups=self.source["groups"]
        members=[key for g in groups for key in g["members"]]
        self.assertEqual(len(quantities),622)
        self.assertEqual(len(groups),61)
        self.assertEqual(len(members),len(set(members)))
        self.assertFalse(set(members)&set(self.source["individual"]))
        self.assertEqual(set(members)|set(self.source["individual"]),expected)
        kinds={g["id"]:set(g["members"]) for g in groups}
        self.assertGreaterEqual(len(kinds["frequency"]),16)
        self.assertFalse(kinds["frequency"]&kinds["frequency_width"])
        self.assertNotIn("lc.quality",kinds["charge"])
        self.assertNotIn("photon.meq",kinds["mass"])
        self.assertFalse(kinds["current"]&kinds["intensity"])
        self.assertFalse(kinds["temperature"]&kinds["period"])

    def test_groups_encoded_with_protected_indices(self):
        table=self.manifest["tables"]["Groups"]
        rows=[]
        for i in range(table["count"]):
            begin=table["start"]+i*table["width"]
            rows.append(generator.decoded(self.raw[begin:begin+table["width"]]))
        self.assertEqual([r[1] for r in rows],sorted((r[1] for r in rows),key=str.casefold))
        self.assertEqual(len(rows),len(self.source["groups"]))
        ids=[q[0] for q in self.manifest["quantities"]]
        definitions={g["id"]:g for g in self.source["groups"]}
        for key,label,unit,members in rows:
            self.assertEqual([ids[i] for i in members],definitions[key]["members"])
            self.assertEqual((label,unit),(definitions[key]["label"],definitions[key]["unit"]))

    def test_invalid_reviews_rejected(self):
        original=generator.read_json
        for kind in ("overlap","constant","missing","unit","duplicate","unknown"):
            value=copy.deepcopy(self.source)
            if kind=="overlap":value["groups"][1]["members"].append(value["groups"][0]["members"][0])
            if kind=="constant":value["groups"][0]["members"].append("const.c")
            if kind=="missing":value["individual"].pop()
            if kind=="unit":value["groups"][0]["unit"]="kg"
            if kind=="duplicate":value["groups"][1]["id"]=value["groups"][0]["id"]
            if kind=="unknown":value["groups"][0]["members"].append("unknown.quantity")
            with self.subTest(kind=kind),patch.object(generator,"read_json",side_effect=lambda p:copy.deepcopy(value) if Path(p).name=="quantity_groups.json" else original(p)):
                with self.assertRaises(ValueError):generator.compile_sources()

    def test_original_beta10_rules_quantities_and_knowledge(self):
        archive=self.baseline/"physik_hh3_native_v2_0_0_beta_10_test.zip"
        if not archive.is_file(): self.skipTest("Optional frozen Beta.10 reference not installed")
        self.assertEqual(hashlib.sha256(archive.read_bytes()).hexdigest(),"be0e43c2309337535f6fa31c03aa61cfc6388420378f6c9b9091ea296e5e93fa")
        with zipfile.ZipFile(archive) as z:
            before=z.read("wissen.txt")
        knowledge=generator.read_json(ROOT/"build/knowledge-manifest.json")
        adapted={"b9_beats","b9_pulse","b9_davisson","b9_radial","b9_neon","b9_xray_lines"}
        adapted_refs={(1,i) for i,entry in enumerate(knowledge["entries"]) if entry["id"] in adapted}
        with zipfile.ZipFile(self.baseline/"native_beta10_sources.zip") as z:
            read=lambda suffix:z.read(next(n for n in z.namelist() if n.endswith(suffix))).decode("ascii").replace("\r\n","\n")
            index=read("src/assistant_index.inc")
            for name in ("Quantities","Conditions","Letters"):
                _,count,start,width=map(int,re.search(r"Table assistant"+name+r"\{(\d+),(\d+),(\d+),(\d+)\}",index).groups())
                new=self.manifest["tables"][name]
                self.assertEqual((count,width),(new["count"],new["width"]))
                self.assertEqual(before[start:start+count*width],self.raw[new["start"]:new["start"]+count*width])
            for name,note in (("Details",4),("Relations",3)):
                _,count,start,width=map(int,re.search(r"Table assistant"+name+r"\{(\d+),(\d+),(\d+),(\d+)\}",index).groups())
                current=self.manifest["tables"][name]
                self.assertEqual(count,current["count"])
                for i in range(count):
                    begin=current["start"]+i*current["width"]
                    old=generator.decoded(before[start+i*width:start+(i+1)*width])
                    now=generator.decoded(self.raw[begin:begin+current["width"]])
                    if old[1:3] in adapted_refs:
                        self.assertEqual(now[:note]+now[note+1:],old[:note]+old[note+1:])
                    else:
                        self.assertEqual(now,old)
            old_start=int(re.search(r"assistantRuleStart=(\d+)",index)[1])
            count=int(re.search(r"assistantRuleCount=(\d+)",index)[1])
            self.assertEqual(count,580)
            new_start=self.manifest["rule_start"]
            self.assertEqual(before[old_start:old_start+count*36],self.raw[new_start:new_start+count*36])
            old_kin=read("src/kinematics.cpp")
            new_kin=(ROOT/"src/kinematics.cpp").read_text(encoding="ascii")
            new_kin=MARKED.sub(lambda match:match[2],new_kin)
            new_kin=new_kin.replace('bool fail(std::string& error,const std::string& message)','bool fail(std::string& error,const char* message)')
            new_kin=new_kin.replace('#include "catalog_data.hpp"\n','')
            new_kin=new_kin.replace('#ifdef PHYSIK_DATA_CATALOG\n  return dataKinematics();\n#else\n','').replace('  return catalog;\n#endif','  return catalog;')
            remove_units=lambda text,name:re.sub(r"std::vector<Unit> "+name+r"\([^\n]+\)\{.*?\n\}\n", "",text,flags=re.S)
            old_kin=remove_units(old_kin,"kinematicsUnits")
            new_kin=remove_units(new_kin,"kinematicsUnits")
            old_kin=re.sub(r"\n{3,}","\n\n",old_kin);new_kin=re.sub(r"\n{3,}","\n\n",new_kin)
            self.assertEqual(new_kin,old_kin,"Kinematics math and metadata unchanged")
            old_calc=read("src/calculator.cpp")
            new_calc=MARKED.sub(lambda match:match[2],(ROOT/"src/calculator.cpp").read_text(encoding="ascii"))
            old_calc=remove_units(old_calc,"unitOptions")
            new_calc=remove_units(new_calc,"unitOptions").replace('#include "extensions.hpp"\n','')
            self.assertEqual(re.sub(r"\n{3,}","\n\n",new_calc),re.sub(r"\n{3,}","\n\n",old_calc),"Calculator math unchanged; unit tables independently checked against Beta.11")
        for entry in knowledge["entries"]:
            if entry["id"] in adapted:
                continue  # These examples differ in the public edition.
            start,end=entry["start"],entry["start"]+entry["length"]
            self.assertIn(self.raw[start:end],before)

    def test_seven_moved_calculator_records(self):
        import io
        from generate_catalog import sized
        catalog=generator.read_json(ROOT/"build/catalog-manifest.json")
        table=catalog["kinematics"]
        stream=io.BytesIO((ROOT/"build/kinematics-records.bin").read_bytes())
        self.assertEqual(stream.read(9),b"PCNKIN11\n")
        for i in range(7):
            expected=sized(stream);begin=table["start"]+i*table["width"]
            self.assertEqual(self.raw[begin:begin+table["width"]].rstrip(),expected)
        self.assertEqual(stream.read(),b"")


if __name__=="__main__":unittest.main()
