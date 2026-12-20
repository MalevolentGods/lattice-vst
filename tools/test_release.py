import unittest
from release import check_version


class Versions(unittest.TestCase):
    def test_release(self):
        self.assertEqual(check_version('v1.2.3', '1.2.3', '1.2.3'), '1.2.3')

    def test_mismatch(self):
        for tag, cz, cmake in [('v1.2.3', '1.2.4', '1.2.3'), ('v1.2.3', '1.2.3', '1.2.4'),
                               ('v1.2.3-rc1', '1.2.3-rc1', '1.2.3-rc1'),
                               ('v01.2.3', '01.2.3', '01.2.3')]:
            with self.subTest(tag=tag), self.assertRaises(ValueError):
                check_version(tag, cz, cmake)


if __name__ == '__main__':
    unittest.main()
