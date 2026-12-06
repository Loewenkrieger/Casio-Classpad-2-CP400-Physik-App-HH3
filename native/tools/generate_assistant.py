"""Compile explicitly reviewed dependencies, not equations parsed from prose."""
import hashlib
import json
import struct
from pathlib import Path
from generate_navigation import ROOT, canonical, checksum, encoded, load_legacy, read_json, require, write_changed
from source_records import knowledge_records, pdf_source, extend_navigation


def decoded(data):
    cursor = 0
    def value():
        nonlocal cursor
        kind = chr(data[cursor])
        end = data.index(b":", cursor + 1)
        count = int(data[cursor + 1:end])
        cursor = end + 1
        if kind == "i":
            return count
        if kind == "s":
            raw = data[cursor:cursor + count]
            cursor += count
            return raw.decode("ascii")
        require(kind == "t", "Unknown record type")
        return tuple(value() for _ in range(count))
    result = value()
    require(not data[cursor:].strip(), "Trailing catalog record data")
    return result


def compile_sources():
    source = read_json(ROOT / "sources/formulas.json")
    extra=read_json(ROOT/"sources/formulas9.json")
    relationships=read_json(ROOT/"sources/relationships9.json")
    for key in ("conditions","families","relations"):extra[key].extend(relationships[key])
    source["conditions"].extend(extra["conditions"])
    source["families"].extend(extra["families"])
    source["relations"]=extra["relations"]
    for family_id,out,inputs,ref in extra.get("aliases",[]):
        matches=[r for f in source["families"] if f["id"]==family_id for r in f["rules"] if r[0]==out and r[1]==inputs]
        require(matches,"Alias does not match a reviewed rule")
        for row in matches:
            refs=row[2] if isinstance(row[2],list) else [row[2]]
            row[2]=refs+[ref] if ref not in refs else refs
    nav = extend_navigation(read_json(ROOT / "sources/navigation.json"))
    records = knowledge_records()
    native = {r["id"]: i for i, r in enumerate(records)}
    titles, bodies, _, _ = load_legacy()
    import sys
    from support import load_app
    legacy_calcs = list(load_app()["CALCS"])
    calc_ids = {c[5] for c in legacy_calcs}
    calc_ids.update(("KIN_STATE", "KIN_T_X", "KIN_T_V", "KIN_A_V", "KIN_A_X", "KIN_V0_X", "KIN_A_DX"))
    exported = (ROOT / "build/catalog-records.bin").read_bytes()
    require(exported.startswith(b"PCNATIVE1\n"), "Bad catalog export")
    cursor = len(b"PCNATIVE1\n")
    while cursor < len(exported):
        size = struct.unpack_from(">I", exported, cursor)[0]
        cursor += 4 + size
        size = struct.unpack_from(">I", exported, cursor)[0]
        cursor += 4
        calc_ids.add(decoded(exported[cursor:cursor + size])[4])
        cursor += size
    simple = {"".join(c[1].split()): c[5] for c in legacy_calcs}
    cond_ids = {c[0]: i for i, c in enumerate(source["conditions"])}
    require(len(cond_ids) == len(source["conditions"]) <= 128, "Invalid condition count")
    conditions = []
    for key, name, excludes in source["conditions"]:
        mask = sum(1 << cond_ids[x] for x in excludes)
        conditions.append((name, mask))
        for other in excludes:
            require(key in source["conditions"][cond_ids[other]][2], "Asymmetric conditions")
    quantities, rules, coverage = {}, [], {}
    for family in source["families"]:
        for key, (display, unit) in family["q"].items():
            label = nav["quantities"].get(display, display)
            require(" - " in label, f"Unknown quantity label: {family['id']}.{key}: {label}")
            identity = family["id"] + "." + key
            require(identity not in quantities, "Duplicate semantic quantity")
            quantities[identity] = (identity, label + " | " + family["label"], unit, 0)
    for key, name, unit in [("c", "c - Lichtgeschwindigkeit (Vakuum)", "m/s"),
                           ("h", "h - Planck-Konstante", "J*s"),
                           ("e", "e - Elementarladung", "C"),
                           ("me", "m_e - Elektronen-Ruhemasse", "kg"),
                           ("eps0", "epsilon0 - Elektrische Feldkonstante", "F/m"),
                           ("mu0", "mu0 - Magnetische Feldkonstante", "H/m")]:
        quantities["const." + key] = ("const." + key, name, unit, 1)
    ordered = sorted(quantities.values(), key=lambda q: (q[1].casefold(), q[0]))
    indices = {q[0]: i for i, q in enumerate(ordered)}
    require(len(ordered) <= 1024, "Quantity budget exceeded")
    grouping=read_json(ROOT/"sources/quantity_groups.json")
    require(grouping["reviewed_quantities"]==len(ordered),"Review new quantities before grouping")
    grouped=set();group_ids=set()
    for group in grouping["groups"]:
        require(group["id"] not in group_ids and group["label"].endswith(", alle Arten"),"Invalid general label/ID")
        group_ids.add(group["id"])
        require(len(group["members"])>=2,"General group needs alternatives")
        for key in group["members"]:
            require(key in indices and not quantities[key][3] and key not in grouped,"Invalid or overlapping group member: "+key)
            require(quantities[key][2]==group["unit"] or {quantities[key][2],group["unit"]}<={"","1"},"Incompatible group unit: "+key)
            grouped.add(key)
    individual=grouping["individual"]
    require(len(individual)==len(set(individual)) and not grouped&set(individual),"Duplicate individual review")
    require(grouped|set(individual)=={q[0] for q in ordered if not q[3]},"Incomplete quantity review")
    source["grouping"]=grouping
    for family in source["families"]:
        def full(key):
            return key if "." in key else family["id"] + "." + key
        for row in family["rules"]:
            out, inputs, refs = row[:3]
            inputs = [full(q) for q in inputs.split()]
            out = full(out)
            require(out in indices and set(inputs) <= set(indices), f"Unknown dependency {out}: {inputs}")
            require(out not in inputs and len(inputs) == len(set(inputs)) <= 8, f"Invalid dependencies: {out}")
            refs = refs if isinstance(refs, list) else [refs]
            primary = refs[0]
            if isinstance(primary, int):
                require(146 <= primary < 514, "Only formula chapters may form rules")
                formula = bodies[primary].split("Formel:\n", 1)[1].split("\n\n", 1)[0]
                ref_kind, target = 0, primary
                note = bodies[primary].split("Rechnen:\n", 1)[-1].strip()
            else:
                require(primary.startswith("native:") and primary[7:] in native, "Invalid native reference")
                ref_kind, target = 1, native[primary[7:]]
                card = next((c for c in pdf_source()["cards"] if c["id"] == primary[7:]), None)
                if card:
                    formula, note = card["formula"], card["note"]
                else:
                    require(len(row) > 4 and row[4], "Native theory needs an explicit equation")
                    formula = row[4]
                    note = records[target]["text"].split("GRENZEN\n", 1)[-1].split("\n\n", 1)[0]
            formula = row[4] if len(row) > 4 and row[4] else formula
            calc = row[3] if len(row) > 3 else simple.get("".join(formula.split()), "")
            require(not calc or calc in calc_ids, f"Unknown calculator {calc}")
            flags = set(family.get("conditions", [])) | set(row[5] if len(row) > 5 else [])
            require(flags <= set(cond_ids), "Unknown condition")
            mask = sum(1 << cond_ids[x] for x in flags)
            require(all(not (mask & conditions[i][1]) for i in range(len(conditions)) if mask & (1 << i)),
                    f"Contradictory rule {out}")
            rules.append(dict(output=indices[out], inputs=[indices[q] for q in inputs], conditions=mask,
                detail=(formula.strip(), ref_kind, target, calc, note), refs=refs))
            for ref in refs:
                identity = f"legacy:{ref}" if isinstance(ref, int) else ref
                coverage.setdefault(identity, []).append(len(rules)-1)
    classifications = {"legacy:" + key: value for key, value in source["nonalgebraic"].items()}
    for record in records:
        if record.get("kind")=="exercise":continue
        if "native:" + record["id"] not in coverage:
            classifications["native:" + record["id"]] = ["procedure", "Modell/Versuch oder mehrparametriges Verfahren; keine eindeutige skalare Umkehrung."]
    for card in pdf_source()["cards"]:
        key = "native:" + card["id"]
        if key not in coverage:
            classifications[key] = ["relation", card["note"]]
    expected = {f"legacy:{i}" for i in range(146, 514)} | {"native:" + r["id"] for r in records if r.get("kind")!="exercise"}
    require(set(coverage) | set(classifications) == expected,
            f"Formula coverage mismatch: missing {expected-set(coverage)-set(classifications)}")
    require(not set(coverage) & set(classifications), "Rule also declared non-algebraic")
    return source, ordered, conditions, rules, classifications, coverage, calc_ids


def main():
    source, quantities, conditions, rules, classes, coverage, calc_ids = compile_sources()
    nav = read_json(ROOT / "build/navigation-manifest.json")
    path = ROOT / "build/package/wissen.txt"
    prefix = path.read_bytes()[:nav["total_bytes"]]
    require(len(prefix) == nav["total_bytes"], "Navigation prefix truncated")
    identity = hashlib.sha256(canonical(dict(source=source, pdf=pdf_source(),
        prefix_sha256=hashlib.sha256(prefix).hexdigest()))).hexdigest()[:24]
    marker = f"PCASSIST11 {identity}\n".encode("ascii")
    output = bytearray(prefix + marker)
    manifest = dict(identity=identity, offset=len(prefix), quantities=quantities,
        conditions=conditions, rules=rules, classifications=classes, coverage=coverage, tables={})
    header = ["// Generated by tools/generate_assistant.py; do not edit.",
        f"inline constexpr uint32_t assistantOffset={len(prefix)};",
        "inline constexpr const char* assistantMarker=" + json.dumps(marker.decode("ascii")) + ";"]
    letters = []
    for i, q in enumerate(quantities):
        initial = q[1][0].upper()
        if not letters or letters[-1][0] != initial:
            letters.append([initial, i, 1])
        else:
            letters[-1][2] += 1
    indices={q[0]:i for i,q in enumerate(quantities)}
    relation_rows=[]
    native={r["id"]:i for i,r in enumerate(knowledge_records())}
    for ref,keys,formula,note in source["relations"]:
        kind,key=ref.split(":",1)
        require((kind=="native" and key in native) or (kind=="legacy" and key.isdigit() and 146<=int(key)<514),"Invalid relation reference")
        require(keys and set(keys)<=set(indices),f"Invalid relation quantities in {ref}: {set(keys)-set(indices)}")
        relation_rows.append((formula,1 if kind=="native" else 0,native[key] if kind=="native" else int(key),note,tuple(indices[k] for k in keys)))
    manifest["relations"]=relation_rows
    group_rows=[(g["id"],g["label"],g["unit"],tuple(indices[key] for key in g["members"]))
        for g in sorted(source["grouping"]["groups"],key=lambda g:(g["label"].casefold(),g["id"]))]
    manifest["groups"]=group_rows
    stored_conditions = [(name, *((mask >> (32*i)) & 0xffffffff for i in range(4))) for name, mask in conditions]
    for name, values in [("Quantities", quantities), ("Conditions", stored_conditions),
                         ("Letters", letters), ("Details", [r["detail"] for r in rules]),("Relations",relation_rows),("Groups",group_rows)]:
        rows = [encoded(tuple(v)) for v in values]
        width = max(map(len, rows))
        block = b"".join(row.ljust(width, b" ") for row in rows)
        require(len(block) <= 1048576 and width <= 2048, f"Table too large: {name}")
        start, crc = len(output), checksum(block)
        manifest["tables"][name] = dict(start=start, count=len(rows), width=width, checksum=crc)
        header.extend([f"inline constexpr Table assistant{name}{{0,{len(rows)},{start},{width}}};",
                       f"inline constexpr uint32_t assistant{name}Checksum={crc}u;"])
        output.extend(block)
    block = bytearray()
    for rule in rules:
        inputs = rule["inputs"]
        block.extend(struct.pack(">HBB8H4I", rule["output"], len(inputs), 0,
            *(inputs + [65535]*(8-len(inputs))),
            *((rule["conditions"] >> (32*i)) & 0xffffffff for i in range(4))))
    require(len(block) <= 131072, "Rule graph exceeds read budget")
    manifest["rule_start"] = len(output)
    manifest["rule_checksum"] = checksum(block)
    header.extend([f"inline constexpr uint32_t assistantRuleStart={len(output)};",
        f"inline constexpr uint32_t assistantRuleCount={len(rules)};",
        f"inline constexpr uint32_t assistantRuleChecksum={checksum(block)}u;"])
    header.append("inline constexpr uint16_t assistantConstants[]={" +
        ",".join(str(i) for i, q in enumerate(quantities) if q[3]) + "};")
    output.extend(block)
    manifest["total_bytes"] = len(output)
    write_changed(path, output)
    write_changed(ROOT / "src/assistant_index.inc", ("\n".join(header)+"\n").encode("ascii"))
    write_changed(ROOT / "build/assistant-manifest.json", (json.dumps(manifest, indent=2)+"\n").encode("ascii"))
    audit = pdf_source()["audit"]
    require([r[0] for r in audit] == list(range(1, 51)), "PDF audit needs exactly 50 entries")
    known = set(nav["unique_refs"])
    legacy_titles = load_legacy()[0]
    native_titles = {r["id"]: r["title"] for r in knowledge_records()}
    def card_name(ref):
        kind, key = ref.split(":", 1)
        title = legacy_titles[int(key)] if kind == "legacy" else native_titles[key]
        return title.replace("|", "/") + " (`" + ref + "`)"
    report = ["# PDF-Abgleich Beta.7", "", "Quelle: Formelsammlung_Quantenphysik_Atomphysik.pdf, zwei Seiten.",
        "Die PDF selbst gehoert nicht zum Geraetepaket.", "", "| Nr. | Beziehung | Status | Karten | Rechner |", "|---|---|---|---|---|"]
    for number, formula, status, refs, calc in audit:
        require(set(refs) <= known, f"PDF {number}: unknown chapter")
        require(not calc or calc in calc_ids, f"PDF {number}: unknown calculator {calc}")
        status = {"existing": "vorhanden", "equivalent": "gleichwertig", "added": "ergaenzt"}[status]
        report.append(f"| {number:02} | `{formula}` | {status} | {'; '.join(map(card_name, refs))} | {calc or '-'} |")
    write_changed(ROOT / "dist/PDF_FORMELABGLEICH_BETA7.md", ("\n".join(report)+"\n").encode("ascii"))
    print(f"PASS ASSISTANT DATA: {len(quantities)} typed quantities; {len(rules)} rules; {len(conditions)} conditions; 50 PDF entries; {len(output)} bytes")


if __name__ == "__main__":
    main()
