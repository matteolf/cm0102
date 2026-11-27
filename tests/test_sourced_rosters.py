import importlib.util
import json
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('sourced_rosters', ROOT / 'tools/historical/extract_sourced_rosters.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


class SourcedRosters(unittest.TestCase):
    def extract(self, text, olympic=False):
        title = 'Football_at_the_1928_Summer_Olympics_squads' if olympic else '1930_FIFA_World_Cup_squads'
        with tempfile.TemporaryDirectory() as directory:
            p = Path(directory) / 'source.json'
            p.write_text(json.dumps({'content': [{'type': 'text', 'text': 'https://en.wikipedia.org/wiki/' + title + '\n' + text}]}))
            return module.extract([p])

    def test_blank_lines_preserve_country_and_position_codes(self):
        rows, held = self.extract('L10: ## Italy\nL11:\nL12:  | 2DF | Test Player | (1900-02-28)28 February 1900 | 3 | Bologna')
        self.assertEqual((len(rows), len(held)), (1, 0))
        self.assertEqual((rows[0]['nation'], rows[0]['roles'], rows[0]['caps']), ('Italy', 'DC/DR/DL', 3))

    def test_missing_section_does_not_inherit_nationality(self):
        rows, held = self.extract('L10: ## Italy\nL50:  | 2DF | Test Player | (1900-02-28)28 February 1900 | 3 | Bologna')
        self.assertEqual((len(rows), len(held)), (0, 1))

    def test_invalid_source_birthday_is_held(self):
        rows, held = self.extract('L10: ## Italy\nL11:  | 2DF | Test Player | (1900-02-30)30 February 1900 | 3 | Bologna')
        self.assertEqual(len(rows), 0)
        self.assertEqual(held[0]['reason'], 'invalid_source_birth_date')

    def test_olympic_appearances_are_not_senior_caps(self):
        rows, held = self.extract('L10: ## Italy\nL11:  | 2DF | Test Player | (1900-02-28)28 February 1900 | 3 | Bologna', True)
        self.assertEqual(rows[0]['caps'], 0)


if __name__ == '__main__':
    unittest.main()
