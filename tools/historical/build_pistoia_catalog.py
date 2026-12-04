#!/usr/bin/env python3
"""Build a deduplicated Pistoia people and clubs index from sourced observations."""
from collections import defaultdict
import csv
import datetime as dt
import hashlib
import json
from pathlib import Path
import unicodedata
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "packaging/pistoia"
ARCHIVE = ROOT / "packaging/historical-careers/careers.tsv.zip"

# Exact Gold historical labels. Preserve predecessor labels as reported.
ARCHIVE_CLUBS = {
    "Pistoiese": "Pistoia", "US Pistoiese 1921": "Pistoia", "Pistoiese Calcio": "Pistoia",
    "Aglianese": "Agliana", "Aglianese Calcio 1923": "Agliana",
    "Artigianato e Industria Larcianese": "Larciano",
    "AD Valdinievole Montecatini": "Montecatini Terme", "Valdinievole Montecatini": "Montecatini Terme",
}


def key(name):
    return "".join(c for c in unicodedata.normalize("NFKD", name.casefold()) if c.isalnum())


def digest(path):
    sha = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            sha.update(chunk)
    return sha.hexdigest()


def read_table(path):
    with path.open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def build():
    people = {}
    by_year = defaultdict(set)
    by_name = defaultdict(set)
    clubs = {}
    def club_record(name, municipality):
        return clubs.setdefault(name, {"name": name, "municipality": municipality, "province": "PT", "nation": "Italy"})

    def add(identity, record):
        current = people.setdefault(identity, record | {"observations": []})
        by_name[key(record["name"])].add(identity)
        if record.get("birth_year"):
            by_year[key(record["name"]), record["birth_year"]].add(identity)
        return current

    with ZipFile(ARCHIVE) as archive, archive.open("careers.tsv") as stream:
        for row in stream:
            if row.startswith(b"#"):
                continue
            fields = row.decode("cp1252", errors="replace").rstrip("\r\n").split("\t")
            if len(fields)!=8 or fields[6] not in ARCHIVE_CLUBS or fields[7]!="Italy":
                continue
            name, year, day, nation, begin, end, club, _ = fields
            if len(name.split())<2 or "\ufffd" in name:
                continue
            try:
                birth = dt.date(int(year),1,1) + dt.timedelta(days=int(day))
                if birth.year!=int(year) or int(begin)>=int(end):
                    continue
            except ValueError:
                continue
            club_record(club, ARCHIVE_CLUBS[club])
            identity = ("historical", key(name), birth.isoformat(), key(nation))
            person = add(identity, {"name": name, "birth_year": birth.year, "birth_date": birth.isoformat(), "nation": nation})
            person["observations"].append({"club": club, "role": "player", "from": int(begin),
                                           "until_exclusive": int(end), "source": "gold-historical-careers"})

    rows = read_table(DATA / "roster-observations.tsv")
    for row in sorted(rows, key=lambda row: not row["birth_year"]):
        name, club = row["person"], row["club"]
        birth_year = int(row["birth_year"]) if row["birth_year"] else None
        club_record(club, row["municipality"])
        matches = (by_year[key(name),birth_year] if birth_year else by_name[key(name)])
        if len(matches)==1:
            person=people[next(iter(matches))]
        else:
            identity=("public",key(name),birth_year)
            person=add(identity, {"name":name,"birth_year":birth_year})
        person["observations"].append({"club":club,"role":row["role"],"source":row["source"]})

    clubs["Intercomunale Monsummano"].update({
        "founded_year": 1921,
        "activation_date": "1921-07-01",
        "original_name": "Unione Sportiva Monsummanese 1921",
        "renamed_year": 2007,
        "founding_source": "https://www.monsummanocalcio.it/",
        "ground": "Campo Strulli",
        "ground_source": "https://tuttelemaglie.it/calcio/toscana/pistoia/campi/",
    })

    for p in people.values():
        p["observations"] = [json.loads(v) for v in sorted({json.dumps(x,ensure_ascii=False,sort_keys=True) for x in p["observations"]})]
    records = sorted(people.values(),key=lambda x:(key(x["name"]),x["birth_year"] or 0,x.get("birth_date","")))
    summary = {"persons":len(records),"clubs":len(clubs),
               "with_public_roster_observation":sum(any(o["source"]!="gold-historical-careers" for o in p["observations"]) for p in records),
               "from_preexisting_career_archive":sum("birth_date" in p for p in records)}
    result={"scope":"Provincia di Pistoia. Persone associate a società con sede nella provincia.",
            "snapshot_policy":"Live Almanacco roster pages can display updated squads under an older season header. The page label is provenance; it is not interpreted as a dated transfer.",
            "sources":{"gold-historical-careers":{
                "path":str(ARCHIVE.relative_to(ROOT)),"sha256":digest(ARCHIVE)
            },"provincial_federation":"https://toscana.lnd.it/delegazioni/pistoia/"},
            "summary":summary,"clubs":sorted(clubs.values(),key=lambda x:key(x["name"])),"people":records}
    (DATA/"catalog.json").write_text(json.dumps(result,indent=2,ensure_ascii=False)+"\n",encoding="utf-8")
    print(summary)
    return records


if __name__=="__main__":
    build()
