import tempfile
import unittest
from pathlib import Path
from prepare import verify, LOCK


class InputTests(unittest.TestCase):
    def test_audio_inputs(self):
        files = LOCK['files']
        self.assertFalse(any('ffmpeg' in name for name in files))
        for lib in ('dr_wav', 'dr_mp3', 'dr_flac', 'miniaudio'):
            entry = files[f'audio/{lib}.h']
            self.assertEqual(entry['license'], 'MIT-0')
            self.assertRegex(entry['url'], r'/[0-9a-f]{40}/')
            self.assertRegex(entry['sha256'], r'^[0-9a-f]{64}$')

    def test_input_drift(self):
        with tempfile.TemporaryDirectory() as folder:
            file = Path(folder) / 'input'
            file.write_bytes(b'changed')
            with self.assertRaises(ValueError):
                verify(file, '0' * 64)


if __name__ == '__main__':
    unittest.main()
