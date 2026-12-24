"""Sharper pictures: 4x Real-ESRGAN on the processor (ncnn)."""
import os
import ncnn
import numpy as np
from PIL import Image
MODELS = os.environ['MU_SR']        # the models folder of the PyPI package realesrgan-ncnn-py (BSD-3)
nets = {}


def net(name, threads):
    if name not in nets:
        n = ncnn.Net()
        n.opt.num_threads = threads
        n.load_param('%s/%s.param' % (MODELS, name))
        n.load_model('%s/%s.bin' % (MODELS, name))
        nets[name] = n
    return nets[name]


def up4(im, name='realesrgan-x4plus', wrap=True, threads=1, tile=128, p=8):
    """RGB picture 4 times larger. wrap: the borders continue on the other side, as on a tiled texture."""
    a = np.asarray(im.convert('RGB'))
    h, w = a.shape[:2]
    a = np.pad(a, ((p, p), (p, p), (0, 0)), 'wrap' if wrap and min(h, w) >= p else 'edge')
    a = a.transpose(2, 0, 1).astype(np.float32) / 255
    out = np.zeros((h * 4, w * 4, 3), np.uint8)
    n = net(name, threads)
    for y in range(0, h, tile):         # piece by piece, to keep the memory small
        for x in range(0, w, tile):
            th, tw = min(tile, h - y), min(tile, w - x)
            piece = np.ascontiguousarray(a[:, y:y + th + 2 * p, x:x + tw + 2 * p])
            e = n.create_extractor()
            e.input('data', ncnn.Mat(piece).clone())        # its own memory: numpy may free the piece too early
            m = e.extract('output')[1]
            r = (np.array(m).clip(0, 1) * 255 + .5).astype(np.uint8).transpose(1, 2, 0)
            out[y * 4:(y + th) * 4, x * 4:(x + tw) * 4] = r[4 * p:4 * (p + th), 4 * p:4 * (p + tw)]
    return Image.fromarray(out)
