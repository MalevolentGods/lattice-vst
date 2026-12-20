import csv
from collections import Counter
from pathlib import Path
import unittest

BASE = Path(__file__).resolve().parents[2] / 'tests/fixtures/reference'


class Fixtures(unittest.TestCase):
    def test_masks(self):
        for file, count, totals in [('map', 672, [4, 5, 6, 2, 3, 3]),
                                    ('euclidean', 105, [70, 63, 60, 35, 21, 15])]:
            with (BASE / (file + '.csv')).open() as src:
                rows = list(csv.DictReader(src))
            self.assertEqual(len(rows), count)
            if file == 'map':
                groups = Counter((r['x'], r['y'], r['density']) for r in rows)
                self.assertEqual(set(groups.values()), {32})
                rows = [r for r in rows if r['x'] == r['y'] == r['density'] == '128']
            self.assertEqual([sum((int(r['mask']) >> i) & 1 for r in rows)
                              for i in range(6)], totals)


if __name__ == '__main__':
    unittest.main()
