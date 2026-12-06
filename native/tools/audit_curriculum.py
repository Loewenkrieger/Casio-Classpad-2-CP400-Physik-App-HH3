"""Human-readable audit of explicit Beta.9 rules, never prose-derived equations."""
import json
from pathlib import Path
from generate_assistant import compile_sources
from source_records import curriculum_source
from packet_records import write_changed

ROOT=Path(__file__).resolve().parents[1]


def main():
    source,quantities,conditions,rules,classes,coverage,_=compile_sources()
    lines=["# Beta.9 - Formelabgleich","",
        "Explizite Rechenrichtungen, typisierte Groessen und Modellvoraussetzungen.",
        "Definitionsgleichungen, Ungleichungen und Verfahren stehen getrennt unter Weitere Beziehungen.",""]
    audit=[]
    for article in curriculum_source()["articles"]:
        ref="native:"+article["id"]
        selected=coverage.get(ref,[])
        related=[row for row in source["relations"] if row[0]==ref]
        assert selected or related or ref in classes,ref+": no rule or explicit classification"
        lines += ["## "+article["title"],"",
            "| Ergebnis | Benoetigte Angaben | Gleichung | Voraussetzungen | Rechner |",
            "|---|---|---|---|---|"]
        entries=[]
        for index in selected:
            rule=rules[index]
            out=quantities[rule["output"]][1]
            inputs=[quantities[i][1] for i in rule["inputs"]]
            flags=[conditions[i][0] for i in range(len(conditions)) if rule["conditions"]&(1<<i)]
            formula,_,_,calculator,note=rule["detail"]
            clean=lambda s:s.replace("|","/").replace("\n"," ")
            lines.append("| "+" | ".join(map(clean,[out,", ".join(inputs),formula,"; ".join(flags),calculator or "-"]))+" |")
            entries.append(dict(output=out,inputs=inputs,formula=formula,conditions=flags,calculator=calculator,note=note))
        if not selected:lines.append("| - | - | Keine eindeutige skalare Rechenrichtung | Definition/Verfahren/Modell | - |")
        lines.append("")
        for _,_,formula,note in related:lines += ["Weitere Beziehung: "+formula,"",note,""]
        if ref in classes:lines += ["Einordnung: "+"; ".join(classes[ref]),""]
        audit.append(dict(article=article["id"],title=article["title"],rules=entries,
            relations=related,classification=classes.get(ref)))
    write_changed(ROOT/"build/BETA9_FORMELABGLEICH.md",("\n".join(lines)+"\n").encode("ascii"))
    write_changed(ROOT/"build/beta9-formula-audit.json",(json.dumps(audit,indent=2)+"\n").encode("ascii"))
    print(f"PASS FORMULA AUDIT: {len(audit)} extension cards; {len(rules)} explicit rules; {len(conditions)}/128 model conditions")


if __name__=="__main__":main()
