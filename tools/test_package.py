import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

import package


class PackageTest(unittest.TestCase):
    def test_pair_integrity(self):
        with TemporaryDirectory() as d:
            root = Path(d)
            for name in ('source.tar.gz', 'mac.tar.gz'):
                (root / name).write_bytes(name.encode())
            package.checksums(root)
            package.verify_pair(root)
            (root / 'mac.tar.gz').write_bytes(b'changed')
            with self.assertRaises(ValueError):
                package.verify_pair(root)
            (root / 'mac.tar.gz').unlink()
            with self.assertRaises(ValueError):
                package.checksums(root)

    def test_audio_notices(self):
        with TemporaryDirectory() as d:
            root = Path(d)
            package.notices(root)
            for lib in ('dr_mp3', 'dr_flac', 'dr_wav', 'miniaudio'):
                text = (root / 'licenses/audio' / (lib + '.txt')).read_text()
                self.assertIn('MIT No Attribution', text)
                self.assertIn('David Reid', text)

    def test_manifest(self):
        with TemporaryDirectory() as d:
            root = Path(d)
            (root / 'file').write_bytes(b'one')
            a = package.fingerprint(root, [Path('file')])
            (root / 'file').write_bytes(b'two')
            self.assertNotEqual(a, package.fingerprint(root, [Path('file')]))


if __name__ == '__main__':
    unittest.main()
