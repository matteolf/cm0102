"""Regression: empty normalized club names blocked biography transfer dates."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'tools/historical'))
from build_career_timeline import career_club_options,biography_interval
clubs={'':{('AFC','Holland'),('Deportivo de La Coruña','Spain')},
       'milan':{('AC Milan','Italy')},'ajax':{('Ajax','Holland')}}
assert career_club_options(clubs,'AC Milan')=={('AC Milan','Italy')}
assert career_club_options(clubs,'Ajax')=={('Ajax','Holland')}
assert not career_club_options(clubs,'FC')
clubs['milan'].add(('Milan','Other country'))
assert len(career_club_options(clubs,'AC Milan'))==2
print('PASS empty aliases excluded; real club ambiguities retained')

# Prepared packages must agree with the chosen January date on both sides of
# the real 1987 move. No simulated season is replayed in this data test.
import zipfile
root=Path(__file__).resolve().parents[2]
for relative in ['packaging/historical-careers/careers.tsv.zip',
                 'packaging/early-football-1900-1910/HistoricalCareers/careers.tsv.zip']:
    with zipfile.ZipFile(root/relative) as archive:
        with archive.open('careers.tsv') as f:
            rows=[line.decode('cp1252').rstrip().split('\t') for line in f if line.startswith(b'Marco van Basten\t')]
        with archive.open('careers.tsv') as f:
            camarda=[line.rstrip().split(b'\t') for line in f if line.startswith(b'Francesco Camarda\t2008\t69\tItaly\t')]
        assert {r[6] for r in camarda if r[4]<=b'20220101'<r[5]}=={b'AC Milan'}, relative
    for date,club in [(19870101,'Ajax'),(19880101,'AC Milan'),(19890101,'AC Milan')]:
        assert {r[6] for r in rows if int(r[4])<=date<int(r[5])}=={club}
print('PASS initial-date club affiliation in both prepared packages')

assert biography_interval({'start':1987,'end':1995,'start_date':'1987-06-15'},'Italy')==(19870615,19950701)
assert biography_interval({'start':1987,'end':1995},'Italy')==(19870701,19950701)
print('PASS exact recorded transfer dates take precedence; annual precision stays explicit')
