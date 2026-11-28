"""Check sourced Oceania competition data against an existing Gold database."""
import argparse
import json
from collections import defaultdict
from pathlib import Path

from build_worlds import DB, i32, norm, read, txt


def audit(database, associations, league, continental):
    nations = [txt(row[4:55]) for row in database.tables[4]]
    domestic = defaultdict(set)
    for row in database.tables[0]:
        country = i32(row, 83)
        if 0 <= country < len(nations):
            name, short_name = txt(row[4:55]), txt(row[56:82])
            for alias in (name, short_name):
                if alias:
                    domestic[(nations[country], norm(alias))].add(name)

    resolved, missing, ambiguous, reserves = {}, [], {}, {}
    names = set()
    for club in league['participants']:
        label = club['name']
        if norm(label) in names:
            raise ValueError(f'Duplicate participant: {label}')
        names.add(norm(label))
        matches = sorted(domestic[(league['nation'], norm(club.get('gold_name', label)))])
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

    qualifiers = continental['qualifying']
    finals = [club for group in continental['groups'].values() for club in group]
    if {club['nation'] for club in qualifiers + finals} != set(associations['members']):
        raise ValueError('Continental selections do not cover the OFC members')
    overlap = {club['name'] for club in qualifiers} & {club['name'] for club in finals}
    if overlap != {continental['qualifying_winner']}:
        raise ValueError('Expected the qualifying winner in the group stage')
    continental_clubs = {}
    for club in qualifiers + finals:
        nation, label = club['nation'], club['name']
        matches = domestic[(nation, norm(club.get('gold_name', label)))]
        continental_clubs[nation] = {'source_club': label, 'gold_matches': sorted(matches)}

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
        'ofc_2026_representatives': continental_clubs,
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('database', type=Path, help='Gold Data directory or world ZIP')
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[2] / 'packaging' / 'oceania'
    associations = json.loads((source / 'associations.json').read_text(encoding='utf-8'))
    league = json.loads((source / 'new-zealand-2026.json').read_text(encoding='utf-8'))
    continental = json.loads((source / 'ofc-champions-league-2026.json').read_text(encoding='utf-8'))
    print(json.dumps(audit(DB(read(args.database)), associations, league, continental), indent=2, ensure_ascii=False))
