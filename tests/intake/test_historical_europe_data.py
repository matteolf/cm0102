"""Factual checks for the two editions surrounding the user's 1988 example."""
import json
from pathlib import Path
p=Path(__file__).resolve().parents[2]/'packaging/historical-europe/entrants-research.json'
d=json.loads(p.read_text());assert d['runtime_ready'] is False
seasons={r['season_start']:{c['competition']:c['entrants'] for c in r['competitions']} for r in d['seasons']}
assert [len(seasons[1987][c]) for c in ('champions_cup','cup_winners_cup','uefa_cup')]==[32,33,64]
assert [len(seasons[1988][c]) for c in ('champions_cup','cup_winners_cup','uefa_cup')]==[31,33,64]
assert any(r['club']=='AC Milan' for r in seasons[1987]['uefa_cup'])
assert any(r['club']=='AC Milan' for r in seasons[1988]['champions_cup'])
assert any(r['club']=='Atalanta' for r in seasons[1987]['cup_winners_cup'])
assert any(r['club']=='UC Sampdoria' for r in seasons[1988]['cup_winners_cup'])
assert all(r['source_country']!='Eng' for cups in seasons.values() for teams in cups.values() for r in teams)
psv=next(r for r in seasons[1988]['champions_cup'] if r['club']=='PSV (Eindhoven)')
assert psv['entry_stage']=='Second Round' and psv['bye_from_stage']=='First Round'
print('PASS historical entrants, competition changes, English exclusion and holder bye; runtime integration pending')
