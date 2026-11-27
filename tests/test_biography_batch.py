import json
import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/historical'))
try:
 from research_biography_batch import cached_pages
 from research_early_additions import extract
except ImportError:
 cached_pages=extract=None

@unittest.skipIf(cached_pages is None,'Research-only dependency mwparserfromhell is not installed')
class BiographyBatch(unittest.TestCase):
 def page(self):
  raw='''{{Infobox football biography
| name = Example Player
| birth_date = {{birth date|1900|2|3}}
| position = Defender
| years1 = 1918–1934
| clubs1 = Example FC
}}
Example Player was an English professional football defender.'''
  return {'pageid':1,'title':'Example Player','revisions':[{'revid':2,'slots':{'main':{'content':raw}}}]}
 def test_display_wrapping_retains_complete_pages_and_holds_truncation(self):
  page=json.dumps(self.page());text='L0: {"batchcomplete":true,"query":{"pages":['+page[:120]+'\nL1: '+page[120:]+',{"pageid":2,"title":"Truncated'
  rows=list(cached_pages(text))
  self.assertEqual(rows[0],(self.page(),None));self.assertEqual(rows[1],(None,'TRUNCATED_PAGE'))
 def test_birth_conflict_is_held(self):
  p,error=extract(self.page(),{'Example Player':{'births':{('1900-02-04',10)}}},max_first_year=1980)
  self.assertIsNone(p);self.assertEqual(error,'INDEPENDENT_BIRTH_CONFLICT')
 def test_extended_cohort_keeps_documented_career(self):
  p,error=extract(self.page(),{},max_first_year=1980)
  self.assertIsNone(error);self.assertEqual(p['birth_date'],'1900-02-03');self.assertEqual(p['nation'],'England')
  self.assertEqual(p['latest_observed_year'],1934);self.assertEqual(p['playing_end_year'],0)
  self.assertEqual(extract(self.page(),{})[1],'OUTSIDE_EARLY_1900_COHORT')
if __name__=='__main__':unittest.main()
