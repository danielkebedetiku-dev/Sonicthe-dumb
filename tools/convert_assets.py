import os
import math
from PIL import Image

ASSETS_DIR = "assets"
CD_DIR = "cd"
SPRITE_HEADER_OUT = "src/sprites_auto.h"
LEVEL_HEADER_OUT = "src/level_auto.h"

SATURN_TRANS = (255, 0, 255)
FRAME_W = 48
FRAME_H = 48
TILE_SIZE = 16

SPRITE_FILES = {
    "S_IDLE.PNG": "SPRITE_IDLE",
    "S_WALK.PNG": "SPRITE_WALK",
    "S_RUN.PNG":  "SPRITE_RUN",
    "S_ROLL.PNG": "SPRITE_ROLL",
    "S_DASH.PNG": "SPRITE_SPINDASH",
    "S_DUCK.PNG": "SPRITE_CROUCH",
    "S_PEEL.PNG": "SPRITE_PEELOUT",
    "S_SKID.PNG": "SPRITE_SKID",
    "S_SPRG.PNG": "SPRITE_SPRING",
    "S_LOOP.PNG": "SPRITE_LOOP",
    "S_PUSH.PNG": "SPRITE_PUSH",
    "S_LEDG.PNG": "SPRITE_LEDGE",
    "S_DEAD.PNG": "SPRITE_DEAD",
}

def is_same_color(c1, c2, tol=10):
    return abs(c1[0] - c2[0]) <= tol and abs(c1[1] - c2[1]) <= tol and abs(c1[2] - c2[2]) <= tol

def extract_grid_boxes(img_path):
    img = Image.open(img_path).convert("RGBA")
    w, h = img.size
    pixels = img.load()
    outer_bg = pixels[0, 0][:3]
    has_alpha = any(pixels[x, y][3] < 128 for y in range(h) for x in range(w))

    row_has_content = []
    for y in range(h):
        active = False
        for x in range(w):
            r, g, b, a = pixels[x, y]
            is_bg = (a < 128) if has_alpha else is_same_color((r, g, b), outer_bg)
            if not is_bg:
                active = True
                break
        row_has_content.append(active)

    y_ranges = []
    in_seg, start_y = False, 0
    for y, act in enumerate(row_has_content):
        if act and not in_seg:
            start_y, in_seg = y, True
        elif not act and in_seg:
            if y - start_y >= 12:
                y_ranges.append((start_y, y))
            in_seg = False
    if in_seg and (h - start_y >= 12):
        y_ranges.append((start_y, h))

    frames = []
    for sy, ey in y_ranges:
        col_has_content = []
        for x in range(w):
            active = False
            for y in range(sy, ey):
                r, g, b, a = pixels[x, y]
                is_bg = (a < 128) if has_alpha else is_same_color((r, g, b), outer_bg)
                if not is_bg:
                    active = True
                    break
            col_has_content.append(active)

        x_ranges = []
        in_seg, start_x = False, 0
        for x, act in enumerate(col_has_content):
            if act and not in_seg:
                start_x, in_seg = x, True
            elif not act and in_seg:
                if x - start_x >= 12:
                    x_ranges.append((start_x, x))
                in_seg = False
        if in_seg and (w - start_x >= 12):
            x_ranges.append((start_x, w))

        for sx, ex in x_ranges:
            box_w = ex - sx
            box_h = ey - sy
            box_bg = pixels[sx + 1, sy + 1][:3] if box_w > 2 and box_h > 2 else outer_bg
            border_color = pixels[sx, sy][:3]

            frame = Image.new("RGB", (FRAME_W, FRAME_H), SATURN_TRANS)
            f_pix = frame.load()
            offset_x = (FRAME_W - box_w) // 2
            offset_y = (FRAME_H - box_h) // 2

            for bx in range(box_w):
                for by in range(box_h):
                    dest_x = offset_x + bx
                    dest_y = offset_y + by
                    if 0 <= dest_x < FRAME_W and 0 <= dest_y < FRAME_H:
                        r, g, b, a = pixels[sx + bx, sy + by]
                        is_border = (bx == 0 or bx == box_w - 1 or by == 0 or by == box_h - 1) and is_same_color((r, g, b), border_color)
                        is_box_bg = (a < 128) if has_alpha else is_same_color((r, g, b), box_bg)
                        if not is_border and not is_box_bg:
                            if (r, g, b) == SATURN_TRANS:
                                r = 254
                            f_pix[dest_x, dest_y] = (r, g, b)
            frames.append(frame)
    return frames

def process_sprites():
    header_lines = [
        "#ifndef SPRITES_AUTO_H",
        "#define SPRITES_AUTO_H",
        "",
        f"#define SONIC_FRAME_W {FRAME_W}",
        f"#define SONIC_FRAME_H {FRAME_H}",
        ""
    ]

    for filename, const_name in SPRITE_FILES.items():
        actual_path = None
        if os.path.exists(ASSETS_DIR):
            for f in os.listdir(ASSETS_DIR):
                if f.upper() == filename:
                    actual_path = os.path.join(ASSETS_DIR, f)
                    break

        tga_name = filename.replace(".PNG", ".TGA")
        out_path = os.path.join(CD_DIR, tga_name)

        if actual_path:
            frames = extract_grid_boxes(actual_path)
            count = max(1, len(frames))
            sheet = Image.new("RGB", (FRAME_W * count, FRAME_H), SATURN_TRANS)
            for i, fr in enumerate(frames):
                sheet.paste(fr, (i * FRAME_W, 0))
            sheet.save(out_path, format="TGA")
            header_lines.append(f'#define {const_name}_FILE "{tga_name}"')
            header_lines.append(f'#define {const_name}_FRAMES {count}')
        else:
            sheet = Image.new("RGB", (FRAME_W, FRAME_H), SATURN_TRANS)
            sheet.save(out_path, format="TGA")
            header_lines.append(f'#define {const_name}_FILE "{tga_name}"')
            header_lines.append(f'#define {const_name}_FRAMES 1')

    header_lines.extend(["", "#endif"])
    with open(SPRITE_HEADER_OUT, "w") as f:
        f.write("\n".join(header_lines))

def process_map():
    map_path = None
    if os.path.exists(ASSETS_DIR):
        for f in os.listdir(ASSETS_DIR):
            if f.upper() in ("MAP_SLZ.PNG", "STARLIGHT ZONE.PNG"):
                map_path = os.path.join(ASSETS_DIR, f)
                break

    if not map_path:
        # Fallback om kartbilden inte hittas ännu
        with open(LEVEL_HEADER_OUT, "w") as f:
            f.write("#ifndef LEVEL_AUTO_H\n#define LEVEL_AUTO_H\n#define LEVEL_HAS_MAP 0\n#endif\n")
        return

    img = Image.open(map_path).convert("RGBA")
    w, h = img.size
    cols = w // TILE_SIZE
    rows = h // TILE_SIZE
    pixels = img.load()
    bg_color = pixels[0, 0][:3]
    has_alpha = any(pixels[x, y][3] < 128 for y in range(min(h, 64)) for x in range(min(w, 64)))

    unique_tiles = []
    tile_hashes = {}
    grid = [[0 for _ in range(cols)] for _ in range(rows)]

    # Tile 0 är alltid tom luft
    empty_tile = Image.new("RGB", (TILE_SIZE, TILE_SIZE), SATURN_TRANS)
    unique_tiles.append(empty_tile)
    tile_hashes[empty_tile.tobytes()] = 0

    for r in range(rows):
        for c in range(cols):
            tile = Image.new("RGB", (TILE_SIZE, TILE_SIZE), SATURN_TRANS)
            t_pix = tile.load()
            for tx in range(TILE_SIZE):
                for ty in range(TILE_SIZE):
                    pr, pg, pb, pa = pixels[c * TILE_SIZE + tx, r * TILE_SIZE + ty]
                    is_bg = (pa < 128) if has_alpha else is_same_color((pr, pg, pb), bg_color, tol=15)
                    if not is_bg:
                        if (pr, pg, pb) == SATURN_TRANS:
                            pr = 254
                        t_pix[tx, ty] = (pr, pg, pb)

            t_bytes = tile.tobytes()
            if t_bytes not in tile_hashes:
                # Begränsa till max 1024 unika tiles för att spara Saturn VRAM
                if len(unique_tiles) < 1024:
                    tile_hashes[t_bytes] = len(unique_tiles)
                    unique_tiles.append(tile)
                else:
                    tile_hashes[t_bytes] = 1
            grid[r][c] = tile_hashes[t_bytes]

    # Spara tileset som en lång TGA-remsa
    tileset_img = Image.new("RGB", (TILE_SIZE * len(unique_tiles), TILE_SIZE), SATURN_TRANS)
    for idx, t_img in enumerate(unique_tiles):
        tileset_img.paste(t_img, (idx * TILE_SIZE, 0))
    tileset_img.save(os.path.join(CD_DIR, "TILESET.TGA"), format="TGA")

    # Beräkna automatiska höjdkartor och markvinklar för varje unik tile
    heights_c = []
    angles_c = []
    for t_img in unique_tiles:
        tp = t_img.load()
        col_heights = []
        for x in range(TILE_SIZE):
            h_val = 0
            for y in range(TILE_SIZE):
                if tp[x, y] != SATURN_TRANS:
                    h_val = TILE_SIZE - y
                    break
            col_heights.append(h_val)
        heights_c.append("{" + ",".join(str(v) for v in col_heights) + "}")

        # Beräkna lutning mellan vänster och höger sida av tilen
        left_h = next((v for v in col_heights if v > 0), 0)
        right_h = next((v for v in reversed(col_heights) if v > 0), 0)
        if left_h == 0 and right_h == 0:
            ang = 0
        else:
            rad = math.atan2(right_h - left_h, TILE_SIZE)
            ang = int((rad / (2 * math.pi)) * 256) & 0xFF
        angles_c.append(str(ang))

    lines = [
        "#ifndef LEVEL_AUTO_H",
        "#define LEVEL_AUTO_H",
        "#define LEVEL_HAS_MAP 1",
        f"#define MAP_COLS {cols}",
        f"#define MAP_ROWS {rows}",
        f"#define NUM_UNIQUE_TILES {len(unique_tiles)}",
        "",
        "static const unsigned char auto_tile_heights[NUM_UNIQUE_TILES][16] = {",
        "    " + ",\n    ".join(heights_c),
        "};",
        "",
        "static const unsigned char auto_tile_angles[NUM_UNIQUE_TILES] = {",
        "    " + ", ".join(angles_c),
        "};",
        "",
        "static const unsigned short auto_level_grid[MAP_ROWS][MAP_COLS] = {"
    ]
    for r in range(rows):
        lines.append("    {" + ",".join(str(v) for v in grid[r]) + "},")
    lines.extend(["};", "", "#endif"])

    with open(LEVEL_HEADER_OUT, "w") as f:
        f.write("\n".join(lines))

def main():
    os.makedirs(CD_DIR, exist_ok=True)
    process_sprites()
    process_map()

if __name__ == "__main__":
    main()
