#!/usr/bin/env python3
"""Extract factual roster rows from saved, line-numbered research responses.

Never carry a nationality over a missing source section. Source gaps and rows
without a precise birthday or a documented position remain excluded.
"""
import argparse
import datetime as dt
import hashlib
import json
import re
from pathlib import Path

NATIONS = {'West Germany': 'Germany', 'Netherlands': 'Holland',
           'Soviet Union': 'Russia', 'Dutch East Indies': 'Indonesia',
           'United Arab Republic': 'Egypt'}
VALID = set(('Argentina|Chile|France|Mexico|Yugoslavia|Brazil|Bolivia|Uruguay|'
             'Romania|Peru|United States|Paraguay|Belgium|Italy|Hungary|Sweden|'
             'Czechoslovakia|Switzerland|Cuba|Germany|Poland|Norway|Holland|'
             'Indonesia|England|Scotland|Spain|Northern Ireland|Wales|Portugal|'
             'Russia|South Korea|Colombia|Bulgaria|North Korea|Israel|El Salvador|'
             'Morocco|Australia|Haiti|Zaire|Tunisia|Iran|Algeria|Cameroon|Honduras|'
             'Kuwait|New Zealand|Iraq|Canada|Denmark|Republic of Ireland|Egypt|'
             'Costa Rica|Saudi Arabia|Nigeria|Greece|South Africa|Japan|Croatia|'
             'Jamaica|Austria|Finland|Luxembourg|Egypt|Estonia|Latvia|Lithuania|Turkey').split('|'))
ROLES = {'GK': 'GK', 'DF': 'DC/DR/DL', 'MF': 'MC/DMC', 'FW': 'SC/AMC'}


def extract(paths):
    sources = {}
    for path in paths:
        obj = json.loads(path.read_text())
        for content in obj.get('content', []):
            for chunk in content.get('text', '').split('\n--------------------------------'):
                match = re.search(r'https://en.wikipedia.org/wiki/((\d{4})_FIFA_World_Cup_squads|Football_at_the_(\d{4})_Summer_Olympics_[^\s)]+)', chunk)
                if not match:
                    continue
                year = int(match[2] or match[3])
                url = 'https://en.wikipedia.org/wiki/' + match[1]
                lines = sources.setdefault((year, url), {})
                for number, value in re.findall(r'^L(\d+): ?(.*)$', chunk, re.M):
                    value = re.sub(r'【\d+†([^】]+)】', r'\1', value)
                    number = int(number)
                    if number not in lines or len(value) > len(lines[number]):
                        lines[number] = value
    rows, held = [], []
    for (year, url), lines in sorted(sources.items()):
        nation, previous = None, -100
        for number, value in sorted(lines.items()):
            if number - previous > 1:
                nation = None
            previous = number
            if value.startswith('##'):
                heading = value.lstrip('# ').strip()
                heading = NATIONS.get(heading, heading)
                nation = heading if heading in VALID else None
            cells = [c.strip() for c in value.split(' | ')]
            birth = re.search(r'\((\d{4}-\d{2}-\d{2})\)', value)
            if len(cells) < 5 or not birth:
                continue
            role = re.search(r'(GK|DF|MF|FW)', cells[1])
            name = re.sub(r'\s*\((?:c|captain)\)|\s*\[.*?\]', '', cells[2], flags=re.I).strip()
            if not nation or not role:
                held.append({'name': name, 'year': year, 'source_line': number,
                             'reason': 'nationality_section_or_position_not_in_contiguous_evidence'})
                continue
            try:
                dt.date.fromisoformat(birth[1])
            except ValueError:
                held.append({'name': name, 'year': year, 'source_line': number,
                             'reason': 'invalid_source_birth_date'})
                continue
            # Olympic tables sometimes put tournament appearances here instead.
            caps = cells[4] if len(cells) >= 6 and 'FIFA_World_Cup' in url else ''
            rows.append({'name': name, 'aliases': [name], 'birth_date': birth[1],
                         'nation': nation, 'roles': ROLES[role[1]], 'year': year,
                         'observed_club': cells[-1], 'caps': int(caps) if caps.isdigit() else 0,
                         'biography_source': url,
                         'source_title': f'{year} ' + ('Olympic football squads' if 'Olympics' in url else 'FIFA World Cup squads'),
                         'source_line': number, 'retrieved_on': '2026-11-27',
                         'source_row_sha256': hashlib.sha256(value.encode()).hexdigest()})
    return rows, held


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('cache', type=Path)
    p.add_argument('output', type=Path)
    p.add_argument('--club-decisions', type=Path)
    p.add_argument('--person-decisions', type=Path)
    p.add_argument('--additional-research', type=Path, action='append', default=[])
    args = p.parse_args()
    rows, held = extract(sorted(args.cache.glob('*.json')))
    if args.club_decisions:
        decisions = json.loads(args.club_decisions.read_text())
        for row in rows:
            decision = decisions.get(row['observed_club'])
            if decision:
                row['source_observed_club'] = row['observed_club']
                row['observed_club'] = decision['club']
                row['observed_club_nation'] = decision['nation']
                row['additional_sources'] = decision['sources']
    if args.person_decisions:
        decisions = json.loads(args.person_decisions.read_text())
        for row in rows:
            for decision in decisions:
                if (row['name'], row['birth_date']) != (decision['name'], decision['birth_date']):
                    continue
                row['aliases'] = sorted(set(row['aliases'] + decision.get('aliases', [])))
                row['additional_sources'] = sorted(set(row.get('additional_sources', []) + decision['sources']))
                if decision.get('hold_reason'):
                    row['hold_reason'] = decision['hold_reason']
    for source in args.additional_research:
        rows.extend(json.loads(source.read_text()))
    args.output.mkdir(parents=True, exist_ok=True)
    for name, data in [('research.json', rows), ('source-held.json', held)]:
        (args.output / name).write_text(json.dumps(data, ensure_ascii=False, indent=2) + '\n')
    print(f'{len(rows)} sourced observations; {len(held)} incomplete evidence rows held')
