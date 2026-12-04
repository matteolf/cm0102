#!/usr/bin/env python3
"""Import the published FIFA roster snapshot and resolve native Gold identities."""
import argparse
import ast
from collections import Counter, defaultdict
import csv
import datetime as dt
import json
from pathlib import Path
import re
import struct
from zipfile import ZipFile

from build_club_foundings import COUNTRY_CODES, archive_clubs, normalized, date, dissolution, quote
from build_worlds import read, txt

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "packaging/scouting"
FIFA = "https://fdp.fifa.org/assetspublic/ce281/pdf/SquadLists-English.pdf"
SOURCE = "https://github.com/matyuschenko/fifa-wc2026-players/blob/f15404eb4687a7eb6d525a6c47e4ec808d258577/data/players.tsv"
WINDOW = (20260611, 20260720)
FIFA_TO_NATIVE = {
    "BIH": "BOS", "CRO": "CRO", "COD": "COD",
    "KSA": "KSA", "NED": "HOL", "SUI": "SUI", "GER": "GER",
}
NAME_ALIASES = {
    "Congo DR": "Democratic Republic of Congo", "Côte d'Ivoire": "Ivory Coast",
    "Korea Republic": "South Korea", "IR Iran": "Iran", "Czechia": "Czech Republic",
    "Cabo Verde": "Cape Verde Islands", "Türkiye": "Turkey", "USA": "United States",
}


def field(value):
    try:
        return bool(value) and len(value.encode("cp1252")) <= 50
    except UnicodeEncodeError:
        return False


def split_code(value):
    match = re.fullmatch(r"(.*) \(([A-Z]{3})\)", value.strip())
    return match.groups() if match else (value.strip(), "")


def parse():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("squads", type=Path)
    cli.add_argument("origins", type=Path)
    cli.add_argument("venues", type=Path)
    cli.add_argument("baseline", type=Path, help="Foundings registry before this batch")
    return cli.parse_args()


def build(squads, origins, venues, baseline):
    archive = ROOT / "downloads/Seasons/3.9.68.zip"
    known_clubs = defaultdict(set)
    countries = {}
    files = read(archive)
    idx = files["index.dat"]
    for entry in range(8, 1482, 67):
        table, count, off, _ = struct.unpack_from("<4i", idx, entry + 51)
        if table != 4:
            continue
        data = files[txt(idx[entry:entry+51]).lower()]
        for pos in range(off, off+count*290, 290):
            countries[txt(data[pos+83:pos+87])] = txt(data[pos+4:pos+55])

    archives = [archive, *sorted((ROOT / "packaging/historical-databases").glob("[0-9]*.zip")), *sorted((ROOT / "packaging/historical-worlds").glob("[0-9]*.zip"))]
    native_pairs={}
    for path in archives:
        for name, code, nation, short in archive_clubs(path,include_short=True):
            native_pairs[name,code]=nation
            for key in {normalized(name), normalized(name, True), normalized(short), normalized(short,True)}:
                if key:
                    known_clubs[code,key].add((name,nation))

    by_origins = defaultdict(dict)
    with venues.open(encoding="utf-8-sig", newline="") as stream:
        sites = {x["wikidata"]:x for x in csv.DictReader(stream)}
    source_rows = []
    with origins.open(encoding="utf-8", newline="") as stream:
        for row in csv.DictReader(stream):
            source_rows.append(row)
            for key in {normalized(row["name"]), normalized(row["name"], True)}:
                if len(key) >= 5:
                    by_origins[row["country_code"],key][row["wikidata"]]=row

    country_votes=defaultdict(Counter)
    for fact in source_rows:
        venue=sites.get(fact["wikidata"])
        if venue and venue["pays_iso"] and fact["country_code"]:
            country_votes[fact["country_code"]][venue["pays_iso"]]+=1
    venue_countries={"ENG":"GB","SCT":"GB","WLS":"GB","NIR":"GB"}
    for code,votes in country_votes.items():
        iso,count=votes.most_common(1)[0]
        if count>=5 and count*10>=sum(votes.values())*9:
            venue_countries.setdefault(code,iso)

    identities = defaultdict(set)
    with ZipFile(ROOT / "packaging/historical-careers/careers.tsv.zip") as archive, archive.open("careers.tsv") as stream:
        for raw in stream:
            if raw.startswith(b"#"):
                continue
            fields = raw.decode("cp1252", errors="replace").rstrip("\r\n").split("\t")
            if len(fields) == 8:
                name, year, day, country = fields[:4]
                if int(year) >= 1970:
                    identities[int(year),int(day),normalized(country)].add(name)

    clubs = {}
    registered = defaultdict(set)
    for line in baseline.read_text(encoding="ascii").splitlines():
        parts = re.match(r'^\{(".*?"), "([A-Z]{3})", .*?/\* (Q[0-9]+)\b',line)
        if not parts:
            continue
        name=ast.literal_eval(parts[1]).encode("latin1").decode("cp1252")
        code,qid=parts.group(2,3)
        country=native_pairs.get((name,code))
        if country:
            registered[qid,code].add((name,country))
    claimed = {qid for qid, _ in registered}
    for country, key in known_clubs:
        source_code=COUNTRY_CODES.get(country,country)
        matches=by_origins[source_code,key]
        if len(matches)==1:
            claimed.update(matches)
    codes_by_nation={name:code for code,name in countries.items()}
    for path in (ROOT / "packaging").glob("**/clubs.tsv"):
        for line in path.read_text(encoding="cp1252",errors="replace").splitlines()[1:]:
            v=line.split("\t")
            if len(v)==4 and v[2] in codes_by_nation:
                known_clubs[codes_by_nation[v[2]],normalized(v[0],True)].add((v[0],v[2]))

    def extra(fact, label, code):
        qid=fact["wikidata"]
        site=sites.get(qid)
        info=date(fact,countries[code],None)
        expected=venue_countries.get(fact["country_code"])
        if (not site or not expected or site["pays_iso"]!=expected or (int(fact["sitelinks"] or 0)>45 and int(fact["founded"] or 0)<2001) or site["categorie"] not in {"", "football masculin"} or not info or not field(label) or not field(site["ville"]) or
            len(site["ville"].encode("cp1252"))>25 or not field(site["stade"]) or
            re.search(r" (?:reserves?|[bu][ -]?[0-9]{0,2}|ii|iii)$",label,re.I)):
            return None
        if qid in claimed or any(known_clubs[code,key] for key in
            {normalized(label),normalized(label,True),normalized(site["nom_local"],True),
             normalized(site["nom_anglais"],True)} if key):
            return None
        founded,_,exact=info
        end=dissolution(fact,founded)
        entry=dict(name=label,nation=countries[code],nation_code=code,city=site["ville"],
                   stadium=site["stade"],founding=founded.isoformat(),
                   founding_precision="day" if exact else "year",dissolved=end or None,wikidata=qid)
        clubs[qid]=entry
        claimed.add(qid)
        for key in {normalized(label),normalized(label,True)}:
            known_clubs[code,key].add((label,countries[code]))
        return entry

    records = []
    playable = []
    with squads.open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            team, team_code = split_code(row["Team"])
            club, club_code = split_code(row["CLUB"])
            full = row["PLAYER NAME"]
            first, last = row["FIRST NAME(S)"], row["LAST NAME(S)"]
            birth = dt.datetime.strptime(row["DOB"], "%d/%m/%Y").date()
            position = row["POS"]
            record = {"name": full, "first": first, "last": last, "birth": birth.isoformat(),
                      "team": team, "team_code": team_code, "club": club, "club_code": club_code,
                      "position": position}
            if row["HEIGHT (CM)"].isdigit():
                record["height_cm"] = int(row["HEIGHT (CM)"])
            records.append(record)
            nation = countries.get(FIFA_TO_NATIVE.get(team_code,team_code), NAME_ALIASES.get(team))
            if not nation or not all(field(f) for f in (first,last)) or position not in {"GK","DF","MF","FW"}:
                continue
            code = FIFA_TO_NATIVE.get(club_code,club_code)
            key = normalized(club)
            fallback = normalized(club,True)
            candidates = known_clubs[code,key] or known_clubs[code,fallback]
            if len(candidates)==1:
                destination, country = next(iter(candidates))
            elif not candidates and code in countries and field(club) and len(fallback)>=5:
                # Add a new native club only when the FIFA label also identifies
                # a single documented association-football club in its country.
                external = COUNTRY_CODES.get(code, code)
                matches = by_origins[external,key] or by_origins[external,fallback]
                if len(matches)!=1:
                    continue
                fact=next(iter(matches.values()))
                mapped=registered[fact["wikidata"],code]
                if len(mapped)==1:
                    destination,country=next(iter(mapped))
                elif fact["dissolved"] or not extra(fact,club,code):
                    continue
                else:
                    destination,country=club,countries[code]
            else:
                continue
            if not field(destination):
                continue
            record["gold_club"]=destination
            day = (birth-dt.date(birth.year,1,1)).days
            prior = identities[birth.year,day,normalized(nation)]
            possible = {normalized(full),normalized(first+" "+last),normalized(row["NAME ON SHIRT"])}
            surname = normalized(last.split()[-1]) if last.split() else ""
            if any(normalized(p) in possible or (len(surname)>=4 and normalized(p).endswith(surname)) for p in prior):
                record["gold_intake"]="existing identity"
                continue
            record.update(gold_intake="add only", nation=nation, club_nation=country)
            playable.append(record)
    reverse={COUNTRY_CODES.get(code,code):code for code in countries}
    for fact in sorted(source_rows,key=lambda p:(-int(p["sitelinks"] or 0),p["wikidata"])):
        if len(clubs)>=400:
            break
        code=reverse.get(fact["country_code"])
        if code and fact["name"] and len(normalized(fact["name"],True))>=5:
            extra(fact,fact["name"],code)

    unique = {}
    for p in playable:
        key = (normalized(p["first"]+p["last"]),p["birth"],p["nation"])
        if key in unique:
            raise ValueError(f"duplicate roster identity: {key}")
        unique[key]=p
    output = {"competition":"FIFA World Cup 2026","source":FIFA,"transcription":SOURCE,
              "transcription_license":"CC BY 4.0","snapshot_window":WINDOW,
              "native_policy":"Tournament-window affiliations for unmatched identities only. Existing Gold profiles take precedence.",
              "team_sources": [
                  "https://github.com/Tristan-Hotham/football-origins/blob/a71e7d25666a4dffddc1726eb0f5741d480d046d/data/clubs.csv",
                  "https://github.com/florentfougeres/OpenFootballBase-Data/blob/17b61d2618c463016fd24f270e0206a2e9befd35/data/source/clubs_football.csv"
              ],
              "records":records,"new_clubs":sorted(clubs.values(),key=lambda x:x["name"])}
    (DATA / "world-cup-2026.json").write_text(json.dumps(output,indent=2,ensure_ascii=False)+"\n")
    new=output["new_clubs"]
    target=ROOT/"packaging/club-organizations"
    (target/"researched-clubs.tsv").write_text("GOLDEXTRACLUBS1\n"+"".join(
        f'{p["name"]}\t{p["name"][:25]}\t{p["nation"]}\t1000\n' for p in new),encoding="cp1252",newline="\n")
    (target/"researched-club-grounds.inc").write_text("/* Generated by build_world_cup_2026.py. */\n"+"".join(
        '{'+', '.join(quote(p[key]) for key in ("name","nation_code","city","stadium"))+'},\n'
        for p in new),encoding="ascii")
    print(len(records),"squad records;",len(playable),"add-only player profiles;",len(clubs),"modern club additions")
    print(Counter(p.get("gold_intake","club unresolved") for p in records))


if __name__ == "__main__":
    args = parse()
    build(args.squads,args.origins,args.venues,args.baseline)
