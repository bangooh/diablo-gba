"""Exercise CL2 coverage without any proprietary graphics or game archive."""
from pathlib import Path
import struct
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'game-source/tools'))
try:
    import numpy as np
    from extract_assets import cl2_frames
    from pack_gba_assets import tile_bytes
    from warrior_coverage import restore_coverage, sample
except ModuleNotFoundError as exc:
    if exc.name not in ('PIL', 'numpy'):
        raise
    np = None


@unittest.skipIf(np is None, 'Install the asset tooling dependencies')
class WarriorCoverage(unittest.TestCase):
    def test_skip_literal_and_fill(self):
        # 16 x 2, bottom-up. The nearest-neighbor sampler selects odd columns
        # of the first encoded row. Include opaque 1 to catch marker collisions.
        row = bytes([2, 252, 5, 0, 0, 1, 187, 0, 254, 7, 3, 4])
        frame = struct.pack('<H', 10) + bytes(8) + row + bytes([16])
        group = struct.pack('<III', 1, 12, 12 + len(frame)) + frame
        cl2 = struct.pack('<8I', *([32] * 8)) + group
        colors = cl2_frames(cl2, 16)[0][0]
        coverage = cl2_frames(cl2, 16, opaque_zero=1)[0][0]
        values, solid = sample(colors), sample(coverage) != 0
        expected = np.zeros((64, 64), np.uint8)
        expected[-1, 28:36] = [0, 13, 1, 13, 13, 3, 0, 0]
        before = expected.copy()
        before[before == 13] = 0
        def pack(a):
            from PIL import Image
            return tile_bytes(Image.frombytes('P', (64, 64), a.tobytes()), 4)
        restored, count = restore_coverage(pack(before), values, solid, 13)
        self.assertEqual((restored, count), (pack(expected), 3))
        self.assertEqual(restore_coverage(restored, values, solid, 13), (restored, 0))
        with self.assertRaises(ValueError):
            restore_coverage(restored, values, solid, 0)
        with self.assertRaises(ValueError):
            restore_coverage(bytes(2048), values, solid, 13)


if __name__ == '__main__':
    unittest.main()
