import tarfile
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

import package
from release import check_version, stage_assets, add_build_records


class Versions(unittest.TestCase):
    def test_release(self):
        self.assertEqual(check_version('v1.2.3', '1.2.3', '1.2.3'), '1.2.3')

    def test_mismatch(self):
        for tag, cz, cmake in [('v1.2.3', '1.2.4', '1.2.3'), ('v1.2.3', '1.2.3', '1.2.4'),
                               ('v1.2.3-rc1', '1.2.3-rc1', '1.2.3-rc1'),
                               ('v01.2.3', '01.2.3', '01.2.3')]:
            with self.subTest(tag=tag), self.assertRaises(ValueError):
                check_version(tag, cz, cmake)


class ReleaseAssets(unittest.TestCase):
    def setUp(self):
        tmp = TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.out = self.root / 'assets'
        self.names = []
        for target, extension in [('macos-arm64', '.tar.gz'), ('windows-x64', '.zip')]:
            base = 'Lattice-v1.2.3-' + target
            folder = self.root / base
            folder.mkdir()
            names = [base + extension, base + '-source.tar.gz']
            for name in names:
                (folder / name).write_text(name)
            (folder / 'SHA256SUMS').write_text(package.sums(folder, names), newline='\r\n')
            self.names.extend(names)
        self.source = folder / names[1]

    def test_windows_resource_with_objects(self):
        folder = self.root / 'CMakeFiles/Lattice.dir'
        folder.mkdir(parents=True)
        for name in ('Lattice.rc.res', 'Processor.cpp.obj', 'unused.pdb'):
            (folder / name).write_bytes(b'test')
        path = self.root / 'records.tar'
        with tarfile.open(path, 'w') as tar:
            add_build_records(tar, self.root)
        with tarfile.open(path) as tar:
            self.assertCountEqual(tar.getnames(), [
                'records/build/CMakeFiles/Lattice.dir/Lattice.rc.res',
                'records/build/CMakeFiles/Lattice.dir/Processor.cpp.obj'])

    def test_combined_manifest(self):
        stage_assets('v1.2.3', self.root, self.out)
        self.assertEqual(sorted(p.name for p in self.out.iterdir()), sorted(self.names + ['SHA256SUMS']))
        self.assertEqual((self.out / 'SHA256SUMS').read_text(), package.sums(self.out, self.names))

    def test_missing_source(self):
        self.source.unlink()
        with self.assertRaises(FileNotFoundError):
            stage_assets('v1.2.3', self.root, self.out)
        self.assertFalse(self.out.exists())

    def test_changed_source(self):
        self.source.write_text('changed')
        with self.assertRaises(ValueError):
            stage_assets('v1.2.3', self.root, self.out)
        self.assertFalse(self.out.exists())


if __name__ == '__main__':
    unittest.main()
