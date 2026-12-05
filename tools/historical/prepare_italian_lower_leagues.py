#!/usr/bin/env python3
"""Prepare a test database with official Italian lower-league groups and audit club identities."""
import argparse
import json
import shutil
import tempfile
from collections import defaultdict
from pathlib import Path

from add_oceania_associates import assign_division, new_club, put_name, remap_national_club_ids
from build_worlds import DB, i32, norm, put, read, txt

CATALOG = Path(__file__).resolve().parents[2] / "packaging/lower-leagues/italy/serie-d-2026.json"


def prepare(db, catalog):
    groups = catalog["groups"]
    youth = "squad_aliases" in catalog
    if youth:
        squad_aliases = catalog["squad_aliases"]
        clubs = {norm(squad_aliases.get(team, team)): squad_aliases.get(team, team)
                 for group in groups.values() for team in group["teams"]}
        groups = {"clubs": sorted(clubs.values())}
    names = [name for group in groups.values() for name in group]
    sizes = None if youth else catalog["clubs_per_group"]
    if not groups or (not youth and any(
        len(clubs) != (sizes[group] if isinstance(sizes, dict) else sizes)
        for group, clubs in groups.items()
    )):
        raise ValueError("The group sizes must match the federation edition")
    if len({norm(name) for name in names}) != len(names):
        raise ValueError("Duplicate participant in the federation list")

    nation = next(i32(row) for row in db.tables[4] if txt(row[4:55]) == catalog["country"])
    domestic, national = db.tables[0], db.tables[1]
    clubs = [row for row in domestic if i32(row, 83) == nation]
    by_name = defaultdict(dict)
    for row in clubs:
        for label in (txt(row[4:55]), txt(row[56:82])):
            by_name[norm(label)][i32(row)] = row

    aliases = catalog.get("aliases", {})
    affiliates = catalog.get("affiliates", {})
    disputed = catalog.get("review", {})
    reserves = catalog.get("reserve_teams", {})
    if not (aliases.keys() | affiliates.keys() | disputed.keys() | reserves.keys()) <= set(names):
        raise ValueError("Club annotations must refer to a participant")
    template = next(row for row in clubs if i32(row, 87) < 0)
    plans = []
    used = set()
    for group, participants in groups.items():
        for name in participants:
            matches = by_name[norm(name)] | by_name[norm(aliases.get(name, name))]
            if name in disputed or len(matches) > 1:
                state, row = "identity_review", None
            elif matches:
                row = next(iter(matches.values()))
                if i32(row) in used:
                    raise ValueError(f"More than one participant maps to {txt(row[4:55])}")
                used.add(i32(row))
                state = "existing"
            else:
                state, row = "created", None
            plans.append((group, name, state, row))

    added = sum(state == "created" for _, _, state, _ in plans)
    first = len(domestic)
    if any(i32(row) != i for i, row in enumerate(domestic + national)):
        raise ValueError("Expected contiguous club IDs with national sides following domestic sides")
    remap = {i32(row): i32(row) + added for row in national}
    remap_national_club_ids(db, remap)
    for row in national:
        put(row, 0, remap[i32(row)])

    report = []
    for group in groups:
        members = {}
        for entry_group, name, state, row in plans:
            if group != entry_group:
                continue
            if state == "created":
                short = name[:25].rstrip()
                row = new_club(template, len(domestic), nation, short)
                put_name(row, 4, 51, name)
                domestic.append(row)
            if row is not None:
                if name in affiliates:
                    put_name(row, 4, 51, name)
                    put_name(row, 56, 26, name)
                members[name] = row
            report.append({
                "group": group, "federation_name": name, "state": state,
                "club_id": i32(row) if row is not None else None,
                "database_name": txt(row[4:55]) if row is not None else None,
                "note": affiliates.get(name, disputed.get(name)),
            })
        if not youth:
            division = f"{catalog['database_name']} Group {group}"
            short = f"{catalog['short_name']}/{group}"
            assign_division(db, nation, division, short, members, members)

    if len(domestic) != first + added:
        raise ValueError("Unexpected number of added clubs")
    result = {"season": catalog["season"], "source": catalog["source"],
              "competition": catalog["competition"], "clubs": report}
    if youth:
        result["groups"] = catalog["groups"]
        club_ids = {norm(entry["federation_name"]): entry["club_id"] for entry in report}
        result["squad_club_ids"] = {
            team: club_ids[norm(squad_aliases.get(team, team))]
            for group in catalog["groups"].values()
            for team in group["teams"]
        }
    if reserves:
        result["reserve_teams"] = reserves
    return result


def prepare_cup(catalog, senior_clubs):
    """Resolve cup entrants against the senior catalogues, including reserve sides."""
    groups = catalog["first_round"]["groups"]
    entrants = [name for members in groups.values() for name in members]
    if len({norm(name) for name in entrants}) != len(entrants):
        raise ValueError(f"{catalog['competition']}: duplicate cup entrant")
    resolved = {}
    for name in entrants:
        candidates = senior_clubs.get((catalog["season"], norm(name)), ())
        if len(candidates) != 1:
            raise ValueError(f"{catalog['competition']}: expected one senior club for {name}")
        resolved[name] = next(iter(candidates))
    if len(set(resolved.values())) != len(resolved):
        raise ValueError(f"{catalog['competition']}: multiple entrants map to one club")
    return {**catalog, "club_ids": resolved}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--catalog", type=Path, action="append")
    parser.add_argument("--cup", type=Path, action="append", default=[],
                        help="Resolve a cup catalogue against the imported senior clubs")
    parser.add_argument("base", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    destination = args.destination
    if destination.exists():
        parser.error("destination must be a new directory")
    db = DB(read(args.base))
    reports = [prepare(db, json.loads(path.read_text(encoding="utf-8")))
               for path in (args.catalog or [CATALOG])]
    senior_entries = {}
    senior_clubs = defaultdict(set)
    for entry in reports:
        if "groups" in entry:  # Youth reports inventory clubs without assigning a senior division.
            continue
        for club in entry["clubs"]:
            club_id = club["club_id"]
            if club_id is None:
                continue
            division = entry["competition"], club["group"]
            previous = senior_entries.setdefault(club_id, division)
            if previous != division:
                raise ValueError(f"{club['database_name']} is assigned to {previous} and {division}")
            senior_clubs[entry["season"], norm(club["federation_name"])].add(club_id)
    cups = [prepare_cup(json.loads(path.read_text(encoding="utf-8")), senior_clubs)
            for path in args.cup]
    report = reports[0] if len(reports) == 1 and not cups else {"catalogs": reports}
    if cups:
        report["cups"] = cups
    destination.parent.mkdir(parents=True, exist_ok=True)
    staged = Path(tempfile.mkdtemp(prefix=f".{destination.name}-", dir=destination.parent))
    try:
        for name, contents in db.output().items():
            (staged / name).write_bytes(contents)
        (staged / "lower-leagues-report.json").write_text(
            json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
        )
        staged.rename(destination)
    finally:
        if staged.exists():
            shutil.rmtree(staged)


if __name__ == "__main__":
    main()
