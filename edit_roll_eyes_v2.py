from PIL import Image, ImageDraw, ImageFilter
import numpy as np

SRC = r"C:\Users\30547\AppData\Local\Temp\codex-clipboard-862c3633-adf2-48ff-8437-9054227ed69b.png"
OUT = r"D:\STMproject\exam_2_learn\character_rolled_eyes_v2.png"
CROP = r"D:\STMproject\exam_2_learn\character_rolled_eyes_face_v2.png"
S = 4
SHIFT = 14

src = Image.open(SRC).convert("RGB")
w, h = src.size
hi = src.resize((w * S, h * S), Image.Resampling.LANCZOS)
base = np.array(hi).astype(np.float32)

eyes = [
    {
        "poly": [(1181, 433), (1187, 428), (1195, 424), (1204, 424), (1212, 428),
                 (1223, 438), (1223, 443), (1217, 450), (1207, 454), (1197, 450),
                 (1188, 444), (1182, 438)],
        "iris": (1203.5, 439.0, 20.0, 15.5),
        "bbox": (1175, 415, 1232, 462),
        "rain": ((1205, 405), (1218, 468)),
    },
    {
        "poly": [(1297, 431), (1301, 419), (1308, 414), (1317, 412), (1327, 415),
                 (1335, 424), (1341, 432), (1341, 437), (1336, 446), (1328, 450),
                 (1318, 451), (1308, 445), (1300, 438)],
        "iris": (1318.5, 432.5, 22.0, 18.0),
        "bbox": (1290, 405, 1349, 459),
        "rain": ((1314, 393), (1330, 471)),
    },
]

def polygon_mask(points):
    m = Image.new("L", (w * S, h * S), 0)
    d = ImageDraw.Draw(m)
    d.polygon([(x * S, y * S) for x, y in points], fill=255)
    return np.array(m) > 127

def ellipse_mask(cx, cy, rx, ry):
    yy, xx = np.ogrid[:h * S, :w * S]
    return ((xx - cx * S) / (rx * S)) ** 2 + ((yy - cy * S) / (ry * S)) ** 2 <= 1.0

def dilate(mask, n=1):
    out = mask.copy()
    for _ in range(n):
        p = out.copy()
        out[1:, :] |= p[:-1, :]
        out[:-1, :] |= p[1:, :]
        out[:, 1:] |= p[:, :-1]
        out[:, :-1] |= p[:, 1:]
    return out

rng = np.random.default_rng(20261207)
orig = base.copy()

for eye in eyes:
    eye_mask = polygon_mask(eye["poly"])
    iris_mask = ellipse_mask(*eye["iris"]) & eye_mask
    x0, y0, x1, y1 = [v * S for v in eye["bbox"]]
    yy, xx = np.mgrid[y0:y1, x0:x1]

    rgb = base[y0:y1, x0:x1]
    inside = eye_mask[y0:y1, x0:x1]
    iris = iris_mask[y0:y1, x0:x1]
    sclera = inside & (~iris)
    mx = rgb.max(axis=2)
    mn = rgb.min(axis=2)
    sat = (mx - mn) / np.maximum(mx, 1.0)
    sclera_px = sclera & (mx > 155) & (sat < 0.32)

    # Row-wise sclera color, using the surrounding white/cream texture as the source.
    row_colors = np.zeros_like(rgb)
    last = None
    for row in range(rgb.shape[0]):
        vals = rgb[row][sclera_px[row]]
        if len(vals) >= 8:
            med = np.median(vals, axis=0)
            last = med
        else:
            med = last if last is not None else np.array([231, 225, 211], dtype=np.float32)
        row_colors[row, :, :] = med
    if last is None:
        row_colors[:] = np.array([231, 225, 211], dtype=np.float32)

    # Gentle warm shadow toward the lower eyelid, plus a tiny painterly variation.
    yn = np.clip((yy - y0) / max(1, (y1 - y0 - 1)), 0, 1)
    shadow = np.stack([-5 * yn, -10 * yn, -14 * yn], axis=2)
    texture = rng.normal(0, 1.1, (y1 - y0, x1 - x0, 1))
    fill = np.clip(row_colors + shadow + texture, 0, 255)

    # Clear the old iris, then paste the original iris one shift upward.
    clear = iris
    region = orig[y0:y1, x0:x1].copy()
    region[clear] = fill[clear]

    # Copy source pixels from lower rows so the iris rolls upward behind the upper lid.
    shifted_iris = np.zeros_like(inside)
    src_y = yy + SHIFT * S
    valid_y = src_y < h * S
    shifted_iris[valid_y] = iris_mask[src_y[valid_y], xx[valid_y]]
    paste = shifted_iris & inside
    sy = np.clip(src_y, 0, h * S - 1)
    region[paste] = orig[sy[paste], xx[paste]]

    # Restore the bright rain streak over the touched area.
    line_mask_img = Image.new("L", ((x1 - x0), (y1 - y0)), 0)
    d = ImageDraw.Draw(line_mask_img)
    (ax, ay), (bx, by) = eye["rain"]
    d.line(((ax * S - x0), (ay * S - y0), (bx * S - x0), (by * S - y0)), fill=255, width=4 * S)
    line_mask = np.array(line_mask_img) > 127
    mm = rgb.max(axis=2)
    nn = rgb.min(axis=2)
    rain_px = line_mask & (mm > 205) & ((mm - nn) / np.maximum(mm, 1.0) < 0.18)
    rain_px = dilate(rain_px, 1)
    region[rain_px] = rgb[rain_px]

    # Soften only the new sclera transition, leaving all original linework crisp.
    region_img = Image.fromarray(np.clip(region, 0, 255).astype(np.uint8))
    softened = np.array(region_img.filter(ImageFilter.GaussianBlur(1.0)))
    blend = clear & (~paste) & (~rain_px)
    region[blend] = (region[blend] * 0.72 + softened[blend] * 0.28)

    base[y0:y1, x0:x1] = region

out = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8)).resize((w, h), Image.Resampling.LANCZOS)
out.save(OUT, quality=96, subsampling=0)
out.crop((1080, 300, 1430, 720)).resize((1050, 1260), Image.Resampling.LANCZOS).save(CROP)
print(OUT)


