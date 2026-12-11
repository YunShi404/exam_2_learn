from PIL import Image, ImageDraw, ImageFilter
import numpy as np

SRC = r"C:\Users\30547\AppData\Local\Temp\codex-clipboard-862c3633-adf2-48ff-8437-9054227ed69b.png"
OUT = r"D:\STMproject\exam_2_learn\character_rolled_eyes_v3.png"
CROP = r"D:\STMproject\exam_2_learn\character_rolled_eyes_face_v3.png"
S = 4
SHIFT = 14

src = Image.open(SRC).convert("RGB")
w, h = src.size
hi = src.resize((w * S, h * S), Image.Resampling.LANCZOS)
orig = np.array(hi).astype(np.float32)
base = orig.copy()

eyes = [
    {
        "poly": [(1181, 433), (1187, 428), (1195, 424), (1204, 424), (1212, 428),
                 (1223, 438), (1223, 443), (1217, 450), (1207, 454), (1197, 450),
                 (1188, 444), (1182, 438)],
        "iris": (1203.5, 439.0, 20.0, 15.5),
        "pupil_box": (1197, 437, 1209, 451),
        "bbox": (1175, 415, 1232, 462),
        "rain": ((1205, 405), (1218, 468)),
    },
    {
        "poly": [(1297, 431), (1301, 419), (1308, 414), (1317, 412), (1327, 415),
                 (1335, 424), (1341, 432), (1341, 437), (1336, 446), (1328, 450),
                 (1318, 451), (1308, 445), (1300, 438)],
        "iris": (1318.5, 432.5, 22.0, 18.0),
        "pupil_box": (1313, 430, 1324, 444),
        "bbox": (1290, 405, 1349, 459),
        "rain": ((1314, 393), (1330, 471)),
    },
]

def polygon_mask(points):
    m = Image.new("L", (w * S, h * S), 0)
    ImageDraw.Draw(m).polygon([(x * S, y * S) for x, y in points], fill=255)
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

for eye in eyes:
    eye_mask = polygon_mask(eye["poly"])
    inner_mask = np.array(Image.fromarray((eye_mask * 255).astype(np.uint8)).filter(
        ImageFilter.MinFilter(2 * S + 1))) > 127
    ellipse = ellipse_mask(*eye["iris"]) & inner_mask

    x0, y0, x1, y1 = [v * S for v in eye["bbox"]]
    yy, xx = np.mgrid[y0:y1, x0:x1]
    rgb = orig[y0:y1, x0:x1]
    inside = inner_mask[y0:y1, x0:x1]
    ell = ellipse[y0:y1, x0:x1]

    mx = rgb.max(axis=2)
    mn = rgb.min(axis=2)
    sat = (mx - mn) / np.maximum(mx, 1.0)
    val = mx / 255.0

    # Segment colored iris and dark pupil; do not carry pale sclera with the iris.
    iris = ell & ((sat > 0.20) & (val > 0.20) | (val < 0.40))
    iris &= ~((sat < 0.10) & (val > 0.60))
    px0, py0, px1, py1 = eye["pupil_box"]
    iris |= ell & (xx >= px0 * S) & (xx < px1 * S) & (yy >= py0 * S) & (yy < py1 * S)

    # Keep the repair color sourced from the true sclera around the iris.
    near_iris = dilate(iris, 2)
    sclera = inside & (~near_iris)
    sclera_px = sclera & (val > 0.52) & (sat < 0.34)

    row_colors = np.zeros_like(rgb)
    last = np.array([198, 199, 201], dtype=np.float32)
    for row in range(rgb.shape[0]):
        vals = rgb[row][sclera_px[row]]
        if len(vals) >= 8:
            last = np.median(vals, axis=0)
        row_colors[row, :, :] = last

    yn = np.clip((yy - y0) / max(1, (y1 - y0 - 1)), 0, 1)
    shadow = np.stack([4 * yn, -8 * yn, -10 * yn], axis=2)
    texture = rng.normal(0, 1.2, (y1 - y0, x1 - x0, 1))
    fill = np.clip(row_colors + shadow + texture, 0, 255)

    region = orig[y0:y1, x0:x1].copy()
    clear = iris
    region[clear] = fill[clear]

    src_y = yy + SHIFT * S
    valid_y = src_y < h * S
    shifted_iris = np.zeros_like(inside)
    shifted_iris[valid_y] = iris[src_y[valid_y] - y0, xx[valid_y] - x0]
    paste = shifted_iris & inside
    sy = np.clip(src_y, 0, h * S - 1)
    region[paste] = orig[sy[paste], xx[paste]]

    # Re-establish the rain streak that passes in front of the eye.
    line_mask_img = Image.new("L", ((x1 - x0), (y1 - y0)), 0)
    ImageDraw.Draw(line_mask_img).line(
        ((eye["rain"][0][0] * S - x0), (eye["rain"][0][1] * S - y0),
         (eye["rain"][1][0] * S - x0), (eye["rain"][1][1] * S - y0)),
        fill=255, width=4 * S)
    line_mask = np.array(line_mask_img) > 127
    rain_px = line_mask & (mx > 205) & (sat < 0.18)
    rain_px = dilate(rain_px, 1)
    region[rain_px] = rgb[rain_px]

    # Feather the repaired color only inside formerly colored pixels.
    softened = np.array(Image.fromarray(
        np.clip(region, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2)))
    blend = clear & (~paste)
    region[blend] = region[blend] * 0.55 + softened[blend] * 0.45

    base[y0:y1, x0:x1] = region

out = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8)).resize((w, h), Image.Resampling.LANCZOS)
out.save(OUT, quality=96, subsampling=0)
out.crop((1080, 300, 1430, 720)).resize((1050, 1260), Image.Resampling.LANCZOS).save(CROP)
print(OUT)
