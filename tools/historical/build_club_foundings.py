#!/usr/bin/env python3
"""Join a pinned CC0 Wikidata club export to named clubs in Gold's database archives."""
import argparse
from collections import defaultdict
import csv
import datetime as dt
import json
from pathlib import Path
import re
import struct
import unicodedata
from urllib.parse import unquote, urlsplit

from build_career_timeline import calendar_season
from build_worlds import i32, read, txt

SOURCE = "https://github.com/Tristan-Hotham/football-origins/blob/a71e7d25666a4dffddc1726eb0f5741d480d046d/data/clubs.csv"
LABEL_SOURCE = "https://github.com/florentfougeres/OpenFootballBase-Data/blob/17b61d2618c463016fd24f270e0206a2e9befd35/data/source/clubs_football.csv"
COUNTRY_CODES = {"NIR": "NIR", "WAL": "WAL", "SCO": "SCT", "HOL": "NLD", "GER": "DEU",
                 "SUI": "CHE", "AUT": "AUT", "CRO": "HRV", "NED": "NLD", "DEN": "DNK",
                 "POR": "PRT", "SLO": "SVN", "SVK": "SVK", "SWE": "SWE", "BUL": "BGR",
                 "RSA": "ZAF", "KOR": "KOR", "GRE": "GRC", "CHI": "CHL", "PAR": "PRY",
                 "URU": "URY", "CRC": "CRI", "MEX": "MEX", "JPN": "JPN", "ALG": "DZA"}
CLUB_WORDS = {"ac", "afc", "as", "cf", "fc", "fk", "if", "ks", "sc", "sk", "sv", "uafc"}
KNOWN_IDS = {
    ("ITA", "inter"): "Q631", ("ITA", "internazionale"): "Q631",
    ("ITA", "milan"): "Q1543", ("ITA", "acmilan"): "Q1543",
    ("ESP", "barcelona"): "Q7156", ("ESP", "fcbarcelona"): "Q7156",
    ("ITA", "roma"): "Q2739", ("ITA", "asroma"): "Q2739",
    ("ITA", "lazio"): "Q2609", ("ITA", "sslazio"): "Q2609",
    ("ITA", "napoli"): "Q2641", ("ITA", "sscnapoli"): "Q2641",
}
OFFICIAL_DATES = {
    ("ITA", "atalanta"): (19071017, "https://www.atalanta.it/news/117-anni-di-atalanta"),
    ("ITA", "atalantabc"): (19071017, "https://www.atalanta.it/news/117-anni-di-atalanta"),
    ("ITA", "torino"): (19061203, "https://www.torinofc.it/storia/la-fondazione"),
    ("ITA", "torinofc"): (19061203, "https://www.torinofc.it/storia/la-fondazione"),
    ("ITA", "torinocalcio"): (19061203, "https://www.torinofc.it/storia/la-fondazione"),
    ("ARG", "bocajuniors"): (19050403, "https://www.bocajuniors.com.ar/club/estatuto"),
    ("ARG", "cabocajuniors"): (19050403, "https://www.bocajuniors.com.ar/club/estatuto"),
}


def words(name):
    name = unicodedata.normalize("NFKD", name.casefold().replace(".", ""))
    return re.findall(r"[a-z0-9]+", "".join(c for c in name if not unicodedata.combining(c)))


def normalized(name, strip_club_words=False):
    tokens = words(name)
    if strip_club_words:
        while tokens and tokens[0] in CLUB_WORDS:
            tokens.pop(0)
        while tokens and tokens[-1] in CLUB_WORDS:
            tokens.pop()
    return "".join(tokens)


def archive_clubs(path, include_short=False):
    files = read(path)
    index = files["index.dat"]
    tables = {}
    for entry in range(8, 1482, 67):
        table, count, offset, _ = struct.unpack_from("<4i", index, entry + 51)
        if table in (0, 4):
            data = files[txt(index[entry:entry + 51]).lower()]
            size = 581 if table == 0 else 290
            tables[table] = [data[i:i + size] for i in range(offset, offset + count * size, size)]
    for club in tables[0]:
        nation = i32(club, 83)
        if 0 <= nation < len(tables[4]):
            country = tables[4][nation]
            identity = (txt(club[4:55]), txt(country[83:87]), txt(country[4:55]))
            yield (*identity, txt(club[56:82])) if include_short else identity


def date(row, nation, alternate):
    if row["flag"]:
        return None
    primary_year = row["founded"]
    precision_source = row["wikidata"]
    try:
        if row["founded_date"]:
            exact = dt.date.fromisoformat(row["founded_date"])
            if 1857 <= exact.year <= 2026 and str(exact.year) == primary_year:
                return exact, precision_source, True
            return None
        if alternate:
            alternate_year = alternate.split("-", 1)[0]
            if not primary_year or alternate_year == primary_year:
                if len(alternate) == 10:
                    exact = dt.date.fromisoformat(alternate)
                    if 1857 <= exact.year <= 2026:
                        return exact, precision_source + " / OpenFootballBase", True
                if not primary_year:
                    primary_year = alternate_year
                    precision_source += " / OpenFootballBase"
        year = int(primary_year)
        if 1857 <= year <= 2026:
            return dt.date(year, 1 if calendar_season(nation, year) else 7, 1), precision_source, False
    except ValueError:
        pass
    return None


def dissolution(row, founding):
    value = row.get("dissolved", "")
    if re.fullmatch(r"[0-9]{4}", value):
        year = int(value)
        return year if founding.year <= year <= 2026 else 0
    if re.fullmatch(r"[0-9]{4}-[0-9]{2}-[0-9]{2}", value):
        try:
            end = dt.date.fromisoformat(value)
        except ValueError:
            return 0
        if founding <= end <= dt.date(2026, 12, 31):
            return int(end.strftime("%Y%m%d"))
    return 0


def quote(text):
    return '"' + "".join(chr(b) if 32 <= b < 127 and chr(b) not in '"\\' else f"\\{b:03o}"
                         for b in text.encode("cp1252")) + '"'


def build(source, labels, archives, output, additions=None):
    with source.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    by_id = {row["wikidata"]: row for row in rows}
    club_labels = defaultdict(set)
    other_dates = defaultdict(set)
    if labels:
        with labels.open(encoding="utf-8", newline="") as stream:
            for row in csv.DictReader(stream):
                names = [row["nom_local"], row["nom_anglais"]]
                for field in ("wikipedia_en_url", "wikipedia_local_url"):
                    names.append(unquote(urlsplit(row[field]).path.rsplit("/", 1)[-1]).replace("_", " "))
                club_labels[row["wikidata"]].update(name for name in names if name)
                value = row["date_creation"]
                if re.fullmatch(r"\d{4}(?:-\d{2}(?:-\d{2})?)?", value):
                    other_dates[row["wikidata"]].add(value)
    by_country = defaultdict(list)
    by_label = defaultdict(list)
    for row in rows:
        if row["country_code"] and row["name"]:
            by_country[row["country_code"]].append(row)
            by_label[normalized(row["country"])].append(row)
    clubs = defaultdict(dict)
    for archive in archives:
        for name, code, nation in archive_clubs(archive):
            if name and code and nation:
                clubs[name][code] = nation

    result = []
    indexes = {}
    for name, code, nation in ((name, code, nation) for name, nations in clubs.items()
                               for code, nation in nations.items() if "\ufffd" not in name):
        index_key = (code, nation)
        if index_key not in indexes:
            candidates = by_label[normalized(nation)] or by_country[COUNTRY_CODES.get(code, code)]
            exact, aliases = defaultdict(list), defaultdict(list)
            extra = defaultdict(dict)
            for row in candidates:
                exact[normalized(row["name"])].append(row)
                aliases[normalized(row["name"], True)].append(row)
                for label in club_labels[row["wikidata"]]:
                    extra[normalized(label)][row["wikidata"]] = row
            indexes[index_key] = exact, aliases, extra
        exact, aliases, extra = indexes[index_key]
        key = normalized(name)
        alias = normalized(name, True)
        official = OFFICIAL_DATES.get((code, key))
        if official:
            when, reference = official
            result.append((name, code, when, 0, reference, True))
            continue
        known = KNOWN_IDS.get((code, key))
        matches = [by_id[known]] if known else exact[key] or list(extra[key].values()) or (aliases[alias] if len(alias) >= 5 else [])
        if len(matches) != 1:
            continue
        match = matches[0]
        if len(words(name)) == 1 and len(key) < 5 and not known:
            continue
        alternatives = other_dates[match["wikidata"]]
        information = date(match, nation, next(iter(alternatives)) if len(alternatives) == 1 else None)
        if not information:
            continue
        when, reference, exact = information
        result.append((name, code, int(when.strftime("%Y%m%d")), dissolution(match, when), reference, exact))

    if additions:
        extra = json.loads(additions.read_text())["new_clubs"]
        pairs = {(row[0], row[1]) for row in result}
        for entry in extra:
            name, code = entry["name"],entry["nation_code"]
            if (name,code) in pairs:
                raise ValueError(f"duplicate club data: {name} ({code})")
            founded = int(entry["founding"].replace("-", ""))
            result.append((name,code,founded,entry["dissolved"] or 0,entry["wikidata"],
                           entry["founding_precision"] == "day"))
            pairs.add((name,code))
    # The provincial updater installs this club through the extra-club registry.
    result = [row for row in result if row[:2] != ("Intercomunale Monsummano", "ITA")]
    result.append(("Intercomunale Monsummano", "ITA", 19210701, 0,
                   "https://www.monsummanocalcio.it/", False))
    result.sort(key=lambda row: (row[0].encode("cp1252"), row[1]))
    with output.open("w", encoding="ascii", newline="\n") as out:
        out.write(f"/* Wikidata CC0 snapshot: {SOURCE}\n"
                  f" * Alternate labels and dates: {LABEL_SOURCE if labels else 'none'}\n"
                  f" * {len(result)} Gold club name/country pairs with a unique source match.\n"
                  " * End dates: YYYY (year only), YYYYMMDD (day), or 0 (unrecorded). */\n")
        for name, code, when, end, entity, exact in result:
            precision = "exact" if exact else "season start"
            out.write(f"{{{quote(name)}, {quote(code)}, {when}u, {end}u}}, /* {entity}, {precision} */\n")
    print(f"{len(result)} matched names, {sum(bool(row[3]) for row in result)} with dissolution dates")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("archives", type=Path, nargs="+")
    parser.add_argument("--labels", type=Path)
    parser.add_argument("--additions", type=Path)
    args = parser.parse_args()
    build(args.source, args.labels, args.archives, args.output, args.additions)
