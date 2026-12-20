"""ROM installer safety tests — synthetic data only, no historical ROM required."""
import tempfile
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'outils'))
import installer_roms as installer


class TestROMSetup(unittest.TestCase):
    def test_wrong_rom_never_writes(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            tutor = root / 'wrong.bin'
            basic = root / 'wrongbasic.bin'
            tutor.write_bytes(bytes(16384))
            basic.write_bytes(bytes(2966))
            with self.assertRaises(ValueError):
                installer.prepare(root, tutor, None, None, basic)
            self.assertFalse((root / 'MEX68K').exists())

    def test_split_crc_rejects(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / 'wrong.bin'
            p.write_bytes(bytes(8192))
            with self.assertRaises(ValueError):
                installer.split_tutor(p, p)

    def test_write_and_never_overwrite_different(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            with patch.object(installer, 'read_image', side_effect=[b'synthetic-tutor', b'synthetic-basic']):
                files = installer.prepare(root, Path('tutor.bin'), None, None, Path('basic.bin'))
            self.assertFalse((root / 'MEX68K').exists())
            installer.install(files, root)
            p = root / 'MEX68K/rom/tutor13.bin'
            self.assertEqual(p.read_bytes(), b'synthetic-tutor')
            with patch.object(installer, 'read_image', side_effect=[b'different', b'synthetic-basic']):
                with self.assertRaises(ValueError):
                    installer.prepare(root, Path('tutor.bin'), None, None, Path('basic.bin'))
            self.assertEqual(p.read_bytes(), b'synthetic-tutor')

    def test_readback_and_identical_existing(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            for _ in range(2):
                with patch.object(installer, 'read_image', side_effect=[b't', b'b']):
                    files = installer.prepare(root, Path('tutor.bin'), None, None, Path('basic.bin'))
                installer.install(files, root)
            self.assertEqual((root / 'MEX68K/basic/tbi12.bin').read_bytes(), b'b')


if __name__ == '__main__':
    unittest.main()
