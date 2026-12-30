import os
from PIL import Image

ASSETS_DIR = "assets"
CD_DIR = "cd"
HEADER_OUT = "src/sprites_auto.h"

# Sega Saturns transparenta färg (Magenta)
SATURN_TRANS = (255, 0, 255)
FRAME_W = 48
FRAME_H = 48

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

    # Bakgrundsfärg (utsidan av rutblocken)
    outer_bg = pixels[0, 0][:3]
    has_alpha = any(pixels[x, y][3] < 128 for y in range(h) for x in range(w))

    # 1. Hitta rader (Y-intervall) som innehåller rutblock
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

    # 2. Hitta kolumner (X-intervall = varje rutblock) inom varje rad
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

        # 3. Extrahera varje enskilt rutblock och ta bort rutans egen bakgrundsfärg
        for sx, ex in x_ranges:
            box_w = ex - sx
            box_h = ey - sy

            # Färgen i rutblockets eget hörn är rutans bakgrundsfärg (t.ex. grön/blå)
            box_bg = pixels[sx + 1, sy + 1][:3] if box_w > 2 and box_h > 2 else outer_bg
            border_color = pixels[sx, sy][:3]

            frame = Image.new("RGB", (FRAME_W, FRAME_H), SATURN_TRANS)
            f_pix = frame.load()

            # Centrera rutblocket i 48x48-rutan
            offset_x = (FRAME_W - box_w) // 2
            offset_y = (FRAME_H - box_h) // 2

            for bx in range(box_w):
                for by in range(box_h):
                    dest_x = offset_x + bx
                    dest_y = offset_y + by
                    if 0 <= dest_x < FRAME_W and 0 <= dest_y < FRAME_H:
                        r, g, b, a = pixels[sx + bx, sy + by]
                        # Hoppa över ytterkantens ram och rutblockets bakgrundsfärg
                        is_border = (bx == 0 or bx == box_w - 1 or by == 0 or by == box_h - 1) and is_same_color((r, g, b), border_color)
                        is_box_bg = (a < 128) if has_alpha else is_same_color((r, g, b), box_bg)

                        if not is_border and not is_box_bg:
                            if (r, g, b) == SATURN_TRANS:
                                r = 254
                            f_pix[dest_x, dest_y] = (r, g, b)

            frames.append(frame)

    return frames

def main():
    os.makedirs(CD_DIR, exist_ok=True)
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

    header_lines.append("")
    header_lines.append("#endif")

    with open(HEADER_OUT, "w") as f:
        f.write("\n".join(header_lines))

if __name__ == "__main__":
    main()
