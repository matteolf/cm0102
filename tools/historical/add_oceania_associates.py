#!/usr/bin/env python3
"""Add Kiribati, Tuvalu and sourced clubs to a copy of a Gold database."""
import argparse
import json
import struct
from pathlib import Path

from build_worlds import DB, i32, put, read, txt

NATIONS = (
    ("Kiribati", "KIR", "I-Kiribati"),
    ("Tuvalu", "TUV", "Tuvaluan"),
)
CATALOG = Path(__file__).resolve().parents[2] / "packaging" / "oceania"


def put_name(row, offset, size, value):
    value = value.encode("cp1252")
    if len(value) >= size:
        raise ValueError(f"Name exceeds the database field size: {value!r}")
    row[offset:offset + size] = value.ljust(size, b"\0")


def club_names():
    kiribati = json.loads((CATALOG / "kiribati-seasons.json").read_text())["seasons"]["2026"]
    tuvalu = json.loads((CATALOG / "tuvalu-seasons.json").read_text())["seasons"]["2021"]
    return {
        "Kiribati": kiribati["championship"]["participants"] + kiribati["promotion"]["participants"],
        "Tuvalu": tuvalu["participants"],
    }


def remap_national_club_ids(db, remap):
    offsets = {
        0: (179, 183, 187),
        1: (179, 183, 187),
        6: (36, 57, 97, 101, 105, 109, 113, 117),
        17: (10,),
        19: (10, 14, 18, 22),
        20: (10, 14, 18, 22),
        22: (4, 8, 12, 16, 20, 24),
    }
    for table, fields in offsets.items():
        for row in db.tables.get(table, ()):
            if table == 6 and len(row) != 157:
                raise ValueError("This database uses an unsupported staff layout")
            for field in fields:
                old = i32(row, field)
                if old in remap:
                    put(row, field, remap[old])


def new_club(template, club_id, nation_id, name):
    club = bytearray(template)
    put(club, 0, club_id)
    put_name(club, 4, 51, name)
    put_name(club, 56, 26, name)
    put(club, 83, nation_id)
    for field in (87, 91, 96, 105, 110, *range(155, 475, 4), 475, *range(480, 560, 4)):
        put(club, field, -1)
    club[95] = 255
    club[479] = club[580] = 0
    return club


def append_associates(db):
    nations = db.tables[4]
    sides = db.tables[1]
    domestic = db.tables[0]
    existing = {txt(row[4:55]): i for i, row in enumerate(nations)}
    missing = [entry for entry in NATIONS if entry[0] not in existing]
    if not missing:
        return
    if len(missing) != len(NATIONS):
        raise ValueError("Use a Gold base with both associates absent, or both already present")
    count = len(nations)
    club_count = len(domestic)
    if len(sides) != 2 * count or any(
        i32(row, 0) != club_count + i or i32(row, 83) != i % count
        for i, row in enumerate(sides)
    ):
        raise ValueError("Unexpected senior and under-21 national club ordering")

    template_id = existing["American Samoa"]
    nation_template = nations[template_id]
    side_templates = sides[template_id], sides[count + template_id]
    club_template = next(row for row in domestic if i32(row, 83) == template_id)
    sourced_clubs = club_names()
    new_domestic = sum(len(sourced_clubs[name]) for name, _, _ in missing)
    new_first = club_count + new_domestic
    new_count = count + len(missing)
    remap = {
        club_count + i: new_first + (i // count) * new_count + i % count
        for i in range(2 * count)
    }
    remap_national_club_ids(db, remap)
    for i, row in enumerate(sides):
        put(row, 0, remap[club_count + i])

    additions = [[], []]
    for name, code, adjective in missing:
        nation_id = len(nations)
        row = bytearray(nation_template)
        put(row, 0, nation_id)
        put_name(row, 4, 51, name)
        put_name(row, 56, 26, name)
        put_name(row, 83, 4, code)
        put_name(row, 87, 26, adjective)
        for field in (122, 128, 272, 276, 280):
            put(row, field, -1)
        row[284] = 0
        nations.append(row)

        for block, template in enumerate(side_templates):
            side = bytearray(template)
            put(side, 0, new_first + block * new_count + nation_id)
            put_name(side, 4, 51, name)
            put_name(side, 56, 26, name)
            put(side, 83, nation_id)
            for field in (105, 110, *range(179, 191, 4), *range(191, 475, 4), 475, *range(480, 560, 4)):
                put(side, field, -1)
            additions[block].append(side)

        for club_name in sourced_clubs[name]:
            domestic.append(new_club(club_template, len(domestic), nation_id, club_name))

    sides[:] = sides[:count] + additions[0] + sides[count:] + additions[1]



def assign_tuvalu_division(db, year):
    catalog = json.loads((CATALOG / "tuvalu-seasons.json").read_text())
    season = catalog["seasons"].get(str(year), {})
    if season.get("format") != "single_round_robin" or not season.get("matchdays"):
        raise ValueError(f"No verified complete Tuvalu division configuration for {year}")
    nation = next(i for i, row in enumerate(db.tables[4]) if txt(row[4:55]) == catalog["nation"])
    clubs = [row for row in db.tables[0] if i32(row, 83) == nation]
    by_name = {txt(row[4:55]): row for row in clubs}
    if len(by_name) != len(clubs) or not set(season["participants"]).issubset(by_name):
        raise ValueError("Tuvalu season has missing or ambiguous clubs")
    name = catalog["competition"]
    assign_division(db, nation, name, "A-Division", by_name, season["participants"])


def assign_catalog_division(db, filename, short_name):
    catalog = json.loads((CATALOG / filename).read_text())
    nation = next(i for i, row in enumerate(db.tables[4]) if txt(row[4:55]) == catalog["nation"])
    clubs = {txt(row[4:55]): row for row in db.tables[0] if i32(row, 83) == nation}
    participants = []
    for item in catalog["participants"]:
        canonical = item["name"]
        alias = item.get("gold_name", canonical)
        if canonical != alias and canonical in clubs and alias in clubs:
            raise ValueError(f"Two Gold records for {canonical}")
        row = clubs.get(canonical, clubs.get(alias))
        if row is None:
            domestic, sides = db.tables[0], db.tables[1]
            new_id = len(domestic)
            remap = {i32(r): i32(r) + 1 for r in sides}
            remap_national_club_ids(db, remap)
            for side in sides:
                put(side, 0, remap[i32(side)])
            row = new_club(next(iter(clubs.values())), new_id, nation, canonical)
            domestic.append(row)
            clubs[canonical] = row
        put_name(row, 4, 51, canonical)
        put_name(row, 56, 26, canonical)
        participants.append(canonical)
    clubs = {txt(row[4:55]): row for row in clubs.values()}
    assign_division(db, nation, catalog["competition"], short_name, clubs, participants)


def assign_division(db, nation, name, short_name, by_name, participants):
    matches = [r for table in (12, 16) for r in db.tables[table] if txt(r[4:55]) == name]
    if len(matches) > 1 or (matches and i32(matches[0], 93) != nation):
        raise ValueError(f"Ambiguous competition record: {name}")
    if matches:
        division = i32(matches[0])
    else:
        # Like Gold's new-competition overlay, append to the competition
        # tail so every previously assigned tournament ID stays stable.
        division = len(db.tables[12]) + len(db.tables[16])
        row = bytearray(107)
        put(row, 0, division)
        put_name(row, 4, 52, name)
        put_name(row, 56, 27, short_name)
        put(row, 89, i32(db.tables[4][nation], 113))
        put(row, 93, nation)
        for offset in (97, 101):
            put(row, offset, -2)
        struct.pack_into("<h", row, 105, 1)
        db.tables[16].append(row)
    active = set(participants)
    for club_name, club in by_name.items():
        if club_name in active:
            put(club, 87, division)
        elif i32(club, 87) == division:
            put(club, 87, -1)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("destination", type=Path)
    parser.add_argument("--tuvalu-season", type=int, choices=(2021, 2023),
                        help="assign the documented Tuvalu A-Division roster for this edition")
    parser.add_argument("--cook-2023", action="store_true", help="assign the documented 2023 Cook Islands Round Cup")
    parser.add_argument("--fiji-2023", action="store_true", help="assign the documented 2023 Fiji Premier League")
    parser.add_argument("--solomon-2023", action="store_true", help="assign the documented 2023 Telekom S-League")
    parser.add_argument("--pacific-2023", action="store_true",
                        help="also assign the sourced Samoa, American Samoa and Papua New Guinea teams")
    args = parser.parse_args()
    if args.destination.exists():
        parser.error("destination must be a new directory")
    db = DB(read(args.base))
    append_associates(db)
    if args.tuvalu_season:
        assign_tuvalu_division(db, args.tuvalu_season)
    if args.cook_2023:
        assign_catalog_division(db, "cook-islands-2023.json", "Round Cup")
    if args.fiji_2023:
        assign_catalog_division(db, "fiji-2023.json", "Premier League")
    if args.solomon_2023:
        assign_catalog_division(db, "solomon-islands-2023.json", "S-League")
    if args.pacific_2023:
        for filename in ("samoa-2023.json", "papua-new-guinea-2023.json", "american-samoa-2023.json"):
            profile = json.loads((CATALOG / filename).read_text())
            assign_catalog_division(db, filename, profile["short_name"])
    files = db.output()
    args.destination.mkdir(parents=True)
    for name, data in files.items():
        (args.destination / name).write_bytes(data)


if __name__ == "__main__":
    main()
