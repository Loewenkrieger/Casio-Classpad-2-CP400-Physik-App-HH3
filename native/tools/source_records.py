"""Shared, explicit Beta.7 additions; legacy records retain their order."""
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def pdf_source():
    return json.loads((ROOT / "sources/pdf7.json").read_text(encoding="ascii"))


def curriculum_source():
    return json.loads((ROOT / "sources/curriculum9.json").read_text(encoding="ascii"))


def relationship_source():
    return json.loads((ROOT/"sources/relationships9.json").read_text(encoding="ascii"))


def knowledge_records():
    records = json.loads((ROOT / "sources/knowledge.json").read_text(encoding="ascii"))
    for card in pdf_source()["cards"]:
        records.append(dict(id=card["id"], title=card["title"], group=card["group"],
            quantities=card["targets"], kind=card.get("kind", "formula"), media=[],
            text="Formel:\n" + card["formula"] + "\n\nEinheiten:\n" + card["units"] +
                 "\n\nGeltung und typische Fehler:\n" + card["note"]))
    records.extend(curriculum_source()["articles"])
    relations=relationship_source()
    for record in records:
        if record["id"] in relations["article_text"]:record["text"]+="\n\n"+relations["article_text"][record["id"]]
        record["quantities"].extend(q for q in relations["article_quantities"].get(record["id"],[]) if q not in record["quantities"])
    if any(record.get("kind") == "exercise" for record in records):
        raise ValueError("Exercise cards are not part of the public edition")
    return records


def extend_navigation(source):
    pdf = pdf_source()
    source["quantities"].update(pdf["quantities"])
    for card in pdf["cards"]:
        source["articles"]["native:" + card["id"]] = dict(topics=card["topics"],
            quantities=card["targets"], group=card["group"])
    curriculum=curriculum_source()
    source["quantities"].update(curriculum["quantities"])
    relations=relationship_source()
    source["quantities"].update(relations["quantities"])
    for card in curriculum["articles"]:
        source["articles"]["native:"+card["id"]]=dict(topics=card["topics"],
            quantities=card["quantities"],group=card["group"])
        source["articles"]["native:"+card["id"]]["quantities"].extend(
            q for q in relations["article_quantities"].get(card["id"],[]) if q not in card["quantities"])
    return source
