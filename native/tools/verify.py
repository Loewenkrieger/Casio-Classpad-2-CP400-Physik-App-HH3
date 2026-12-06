"""Validate and package the public native Beta.12 prerelease."""
import hashlib
import json
from pathlib import Path
import re
import shutil
import zipfile
from PIL import Image
from elf_layout import APP_START,APP_END,inspect_elf,startup_hooks
from generate_assistant import compile_sources,decoded
from generate_navigation import canonical
from source_records import knowledge_records,pdf_source
import unit_records

ROOT=Path(__file__).resolve().parents[1]
PROJECT=ROOT.parent
VERSION="2.0.0-beta.12"
NAMES=("physik.hh3","wissen.txt","bilder.dat")


def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()


def sources():
    result=hashlib.sha256()
    files=[ROOT/"Makefile",ROOT/"build.ps1",*ROOT.glob("src/*.*"),
        *ROOT.glob("tests/*.cpp"),*ROOT.glob("tests/*.hpp"),*ROOT.glob("tests/*.py"),
        *ROOT.glob("tools/*.py"),*ROOT.glob("tools/*.cpp"),*ROOT.glob("sources/*.json")]
    for path in sorted(files):
        result.update(path.relative_to(ROOT).as_posix().encode("ascii")+b"\0")
        result.update(path.read_bytes().replace(b"\r\n",b"\n"))
    return result.hexdigest()


def read(name):return json.loads((ROOT/"build"/(name+"-manifest.json")).read_text())


def tests():
    result={}
    suites=["host","sdk-file","calculator","kinematics","mechanics","fields","optics","analysis",
        "simulation","extensions","navigation","pdf","assistant","curriculum","discovery","general","units"]
    suites += ["compact-"+s for s in ("host","mechanics","fields","optics","analysis","simulation",
        "extensions","catalog","navigation","pdf","assistant","curriculum","discovery","general","units","calculator")]
    latest=max(p.stat().st_mtime for pattern in ("src/*.*","sources/*.json") for p in ROOT.glob(pattern))
    for suite in suites:
        path=ROOT/"dist"/(suite+"-tests.log")
        log=path.read_text(encoding="utf-8-sig")
        assert "PASS" in log and not re.search(r"FAIL|ERROR:|runtime error:|Sanitizer:",log),suite
        assert path.stat().st_mtime>=latest,"Stale test log: "+suite
        match=re.search(r"PASS(?: [A-Z_0-9]+)?: (\d+) checks",log,re.I)
        result[suite]=dict(passed=True,checks=int(match[1]) if match else None)
    for suite in ("navigation-data","assistant-data","beta9-data","groups-data","units-data","legacy-python"):
        path=ROOT/"dist"/(suite+"-tests.log")
        log=path.read_text(encoding="utf-8-sig")
        assert re.search(r"\bOK\b",log) and not re.search(r"FAILED|ERROR:",log),suite
        assert path.stat().st_mtime>=latest,"Stale data test: "+suite
        skipped=re.search(r"OK \(skipped=(\d+)\)",log)
        result[suite]=dict(passed=True,skipped=int(skipped[1]) if skipped else 0)
    return result


def main():
    checked=tests()
    knowledge,catalog,nav,assistant,media=(read(s) for s in ("knowledge","catalog","navigation","assistant","media"))
    records=knowledge_records()
    raw=(ROOT/"build/package/wissen.txt").read_bytes()
    pictures=(ROOT/"build/package/bilder.dat").read_bytes()
    binary=(ROOT/"dist/physik.hh3").read_bytes()
    units=unit_records.audit()
    assert (units["calculators"],units["families"],units["choices"])==(449,37,138)
    unit_marker=("PCUNITS12 "+catalog["units"]["identity"]+"\n").encode("ascii")
    assert raw[catalog["units"]["offset"]:].startswith(unit_marker) and unit_marker in binary
    unit_records.validate(raw,catalog["units"]["offset"],catalog["units"])
    assert all(label.encode("ascii") in binary for label in
        ("Zielgroesse suchen","Was kann ich berechnen?","Direkt berechenbar","Zuordnen als:","Einheit waehlen","SI: "))
    assert len(raw)==assistant["total_bytes"] and len(pictures)<=2097152
    assert digest(ROOT/"build/package/bilder.dat")==media["sha256"]
    assert len(records)==len(knowledge["entries"])==77
    assert not any(r.get("kind")=="exercise" or "document" in r for r in records)
    assert not any(term in raw or term in binary for term in
        (b"Aufgaben datenbank",b"MUSTERLOESUNG",b"01_Schule",b"IQB_Potentialtopf.pdf"))
    assert nav["unique"]==591
    assert [m["unique"] for m in nav["mode_stats"]]==[201,445,445,445]
    assert nav["alphabet_layout"]=="flat-quantities" and nav["roots"][:3]==[0,1,2]
    assert catalog["workflows"]==275 and len(catalog["categories"])==35
    assert nav["offset"]==catalog["total_bytes"] and assistant["offset"]==nav["total_bytes"]
    source,quantities,conditions,rules,classes,covered,_=compile_sources()
    identity=hashlib.sha256(canonical(dict(source=source,pdf=pdf_source(),
        prefix_sha256=hashlib.sha256(raw[:nav["total_bytes"]]).hexdigest()))).hexdigest()[:24]
    assert assistant["identity"]==identity
    assert 63<len(conditions)<=128 and len(quantities)<=1024
    assert len(assistant["rules"])==len(rules)
    assert set(covered)|set(classes)=={f"legacy:{i}" for i in range(146,514)}|{
        "native:"+r["id"] for r in records if r.get("kind")!="exercise"}
    for marker,start,manifest in (("KNEXT9",319764,knowledge),("PCCATALOG9",catalog["offset"],catalog),
            ("PCNAV4",nav["offset"],nav),("PCASSIST11",assistant["offset"],assistant)):
        text=(marker+" "+manifest["identity"]+"\n").encode("ascii")
        assert raw[start:].startswith(text),marker
        assert text in binary,"Binary/data package mismatch: "+marker
    assert media["marker"].encode("ascii") in binary,"Binary/media mismatch"
    image=inspect_elf(binary)
    assert image["notes"]["NAME"]=="Physik LK Native" and image["notes"]["VERSION"]==VERSION
    hooks=startup_hooks((ROOT/"dist/physik.elf").read_bytes(),image)
    footprint=max(s["vaddr"]+s["memory_bytes"] for s in image["loads"])-APP_START
    assert APP_END-APP_START==337920 and footprint<=337920
    assert raw[:319764]==(PROJECT/"wissen.txt").read_bytes()
    oldmedia=(PROJECT/"bilder.dat").read_bytes()
    assert len(media["entries"])==80
    newmedia={e["id"]:e for e in media["entries"]}
    for i in range(39):
        key,fields=decoded(oldmedia[34+224*i:34+224*(i+1)])
        entry=newmedia[key]
        assert pictures[entry["start"]:entry["start"]+entry["length"]]==oldmedia[fields[2]:fields[2]+fields[3]]
    assert len(assistant["groups"])==61 and len(quantities)==622 and len(rules)==580
    # Keep previous device directories and ZIPs untouched.
    target=ROOT/"dist/beta12-public"
    folder=target/"classpad"
    folder.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(ROOT/"dist/physik.hh3",folder/"physik.hh3")
    for name in NAMES[1:]:shutil.copyfile(ROOT/"build/package"/name,folder/name)
    assert {p.name for p in folder.iterdir()}==set(NAMES)
    output=target/"physik_hh3_native_v2_0_0_beta_12_public.zip"
    with zipfile.ZipFile(output,"w",zipfile.ZIP_DEFLATED) as archive:
        for name in NAMES:archive.write(folder/name,name)
    with zipfile.ZipFile(output) as archive:
        assert archive.testzip() is None and set(archive.namelist())==set(NAMES)
        for name in NAMES:assert archive.read(name)==(folder/name).read_bytes()
    manifest=dict(version=VERSION,stage="prerelease",edition="public",hardware_tested=False,
        source_sha256=sources(),home_menu=["Theorie","Formeln nach Themen","Formeln A-Z","Formelassistent","Physik-Rechner","Beenden"],
        assistant_modes=["Zielgroesse suchen","Was kann ich berechnen?"],
        program_bytes=footprint,program_limit=337920,startup_hooks=hooks,tests=checked,
        inventory=dict(chapters=514+len(records),native_articles=len(records),calculator_functions=449,
            media=len(media["entries"]),new_own_diagrams=41,alphabet_quantities=nav["alphabet_quantities"],
            assistant_rules=len(rules),model_conditions=len(conditions),general_groups=len(assistant["groups"]),
            reviewed_quantities=len(quantities),unit_families=units["families"],unit_options=units["choices"]),
        files={name:digest(folder/name) for name in NAMES},
        sdk_commit="1e483e395391d50d9bd2d21cee4beecc7589fb1c",
        toolchain_image="ghcr.io/classpaddev/hollyhock-3@sha256:4381a460f8b19411552ac30f2aba73da38d3aba535412a66c69f8528fe94b49a")
    (target/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="ascii")
    (target/"EINHEITENABGLEICH.json").write_text(json.dumps(units,indent=2)+"\n",encoding="ascii")
    sums=[digest(output)+"  "+output.name,digest(target/"manifest.json")+"  manifest.json"]
    (target/"SHA256SUMS.txt").write_text("\n".join(sums)+"\n",encoding="ascii")
    for path in (ROOT/"build/preview").glob("*.ppm"):
        with Image.open(path) as preview:preview.save(path.with_suffix(".png"))
    print(f"PASS BETA.12: {footprint}/337920 program bytes; 449 unit-audited calculators; pm and SI previews; three device files")
    print(output)


if __name__=="__main__":main()
