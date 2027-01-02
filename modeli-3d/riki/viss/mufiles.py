"""The client's picture files: .OZJ is a JPEG after its own first 24 bytes, .OZT a 32 bit TGA after 4 bytes."""
import io, os, struct
import numpy as np
from PIL import Image


def read(path):
    with open(path, 'rb') as f:
        d = f.read()
    im = Image.open(io.BytesIO(d[24:] if path.lower().endswith('.ozj') else d[4:]))
    im.load()
    return im


def write(im, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if path.lower().endswith('.ozj'):
        f = io.BytesIO()
        im.convert('RGB').save(f, 'JPEG', quality=88)
        d = f.getvalue()[:24] + f.getvalue()
    else:       # plain, bottom row first: the client takes no other kind
        a = np.asarray(im.convert('RGBA'))[::-1, :, [2, 1, 0, 3]]
        d = b'\0' * 4 + struct.pack('<3B5x4H2B', 0, 0, 2, 0, 0, im.width, im.height, 32, 8) + a.tobytes()
    with open(path, 'wb') as f:
        f.write(d)
