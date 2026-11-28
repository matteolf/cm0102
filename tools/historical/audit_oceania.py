"""Check sourced Oceania competition data against an existing Gold database."""
import argparse
import json
from collections import defaultdict
from pathlib import Path

from build_worlds import DB, i32, norm, read, txt


def audit(database, associations, league):
    nations = [txt(row[4:55]) for row in database.tables[4]]
    domestic = defaultdict(set)
    for row in database.tables[0]:
        country = i32(row, 83)
        if 0 <= country < len(nations) and nations[country] == league['nation']:
            name, short_name = txt(row[4:55]), txt(row[56:82])
            for alias in (name, short_name):
                if alias:
                    domestic[norm(alias)].add(name)

    resolved, missing, ambiguous, reserves = {}, [], {}, {}
    names = set()
    for club in league['participants']:
        label = club['name']
        if norm(label) in names:
            raise ValueError(f'Duplicate participant: {label}')
        names.add(norm(label))
        matches = sorted(domestic[norm(club.get('gold_name', label))])
        if len(matches) == 1:
            resolved[label] = matches[0]
        elif matches:
            ambiguous[label] = matches
        elif 'parent' in club:
            reserves[label] = club['parent']
        else:
            missing.append(label)
    if len(set(resolved.values())) != len(resolved):
        raise ValueError('Two participants resolve to the same Gold club')

    return {
        'competition': league['competition'],
        'edition': league['edition'],
        'members_in_gold': [n for n in associations['members'] if n in nations],
        'members_missing_in_gold': [n for n in associations['members'] if n not in nations],
        'associates_in_gold': [n for n in associations['associate_members'] if n in nations],
        'existing_clubs': resolved,
        'missing_clubs': missing,
        'missing_reserves': reserves,
        'ambiguous_clubs': ambiguous,
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('database', type=Path, help='Gold Data directory or world ZIP')
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[2] / 'packaging' / 'oceania'
    associations = json.loads((source / 'associations.json').read_text(encoding='utf-8'))
    league = json.loads((source / 'new-zealand-2026.json').read_text(encoding='utf-8'))
    print(json.dumps(audit(DB(read(args.database)), associations, league), indent=2, ensure_ascii=False))
