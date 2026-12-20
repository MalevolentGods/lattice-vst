import tempfile
import unittest
from pathlib import Path
from prepare import verify, check_config, ALLOWED


class InputTests(unittest.TestCase):
    def test_codec_policy(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            config = path / 'config.h'
            components = path / 'config_components.h'
            entries = ''.join(f'#define CONFIG_{name.upper()}_{kind.upper()} 1\n'
                              for kind, names in ALLOWED.items() for name in names.split(','))
            config.write_text('#define FFMPEG_LICENSE "LGPL version 3 or later"\n')
            components.write_text(entries)
            check_config(path)
            for bad in ['NETWORK', 'FILE_PROTOCOL', 'ALAC_DECODER', 'AAC_DECODER',
                        'AAC_PARSER', 'AAC_DEMUXER', 'MOV_DEMUXER', 'GPL', 'LIBX264']:
                with self.subTest(bad), self.assertRaises(ValueError):
                    components.write_text(entries + f'#define CONFIG_{bad} 1\n')
                    check_config(path)

    def test_input_drift(self):
        with tempfile.TemporaryDirectory() as folder:
            file = Path(folder) / 'input'
            file.write_bytes(b'changed')
            with self.assertRaises(ValueError):
                verify(file, '0' * 64)


if __name__ == '__main__':
    unittest.main()
