# The icon's one drawing: sixteen pads, four lit, on a dark tile. Run with a Python that has numpy; writes AppIcon-1024.png
import numpy as np, struct, zlib
S = 2048
y, x = np.mgrid[0:S, 0:S].astype(np.float32) / S
img = np.zeros((S, S, 4), np.float32)
def rounded(cx, cy, w, h, r):
    dx = np.maximum(np.abs(x - cx) - w / 2 + r, 0); dy = np.maximum(np.abs(y - cy) - h / 2 + r, 0)
    return np.hypot(dx, dy) <= r
def paint(mask, c):
    img[mask] = (*c, 1.0)
tile = rounded(.5, .5, .82, .82, .18)
paint(tile, (.12, .12, .14)); img[tile, :3] += ((.5 - y[tile]) * .12)[:, None]
for i in range(16):
    c = {0: (.93, .56, .12), 5: (.93, .56, .12), 10: (.86, .24, .18), 15: (.93, .56, .12)}.get(i, (.34, .35, .39))
    paint(rounded(.245 + .17 * (i % 4), .245 + .17 * (i // 4), .135, .135, .025), c)
a = img.reshape(1024, 2, 1024, 2, 4).mean((1, 3)); al = a[..., 3:]; a[..., :3] = np.where(al > 0, a[..., :3] / np.maximum(al, 1e-6), 0)
b = (np.clip(a, 0, 1) * 255 + .5).astype(np.uint8); raw = b''.join(b'\0' + r.tobytes() for r in b)
def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
open(__file__.rsplit('/', 1)[0] + '/AppIcon-1024.png', 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>2I5B', 1024, 1024, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))
