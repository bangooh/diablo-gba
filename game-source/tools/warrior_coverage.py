"""Preserve CL2 skip runs while restoring painted palette-zero pixels."""
import numpy as np
from PIL import Image


def sample(image):
    """Use the same anchor, sample grid and tile order as pack_player_armor."""
    canvas = Image.new('P', (128, 128))
    canvas.paste(image, ((128 - image.width) // 2, 128 - image.height))
    small = canvas.resize((64, 64), Image.Resampling.NEAREST)
    values = np.frombuffer(small.tobytes(), np.uint8)
    return values.reshape(8, 8, 8, 8).transpose(0, 2, 1, 3).reshape(-1)


def restore_coverage(original, native, solid, black_slot, lut=None, oldlut=None):
    """Keep existing colors unless a new skin palette is explicitly requested."""
    if not 1 <= black_slot <= 15:
        raise ValueError('Opaque black needs a nonzero 4bpp palette entry')
    packed = np.frombuffer(original, np.uint8)
    previous = np.stack((packed & 15, packed >> 4), axis=1).reshape(-1)
    if np.any((previous != 0) & ~solid) or np.any((native != 0) & (previous == 0)):
        raise ValueError('Original frame does not match the CL2 coverage')
    if lut is None:
        pixels = previous.copy()
    else:
        if not np.array_equal(previous, np.take(oldlut, native)):
            raise ValueError('Unexpected source palette mapping')
        pixels = np.asarray(lut, dtype=np.uint8)[native]
    missing = solid & (pixels == 0)
    pixels[missing] = black_slot
    if not np.array_equal(pixels != 0, solid):
        raise ValueError('Transparency changed outside painted CL2 runs')
    return (pixels[::2] | (pixels[1::2] << 4)).tobytes(), int(missing.sum())
