"""Draws the pictures of the further pages of the language book of Magic Carpet (SelectLanguage_4F3F0_4F730):
the flags of the languages the original does not have and the bookmarks to the next and the previous page.

    python language_book.py [output folder, default ../../languages]

Everything is drawn here, nothing is taken from the game. The flags have the size and the slope of the frames of
langspr.dat (73x34 on the left page, 66x33 on the right one), the bookmarks the size of the one of the game (23x27)
and its shadow around.
"""
import os
import sys

from PIL import Image, ImageDraw

SCALE = 8  # drawn larger, then averaged

RED, WHITE, BLUE, YELLOW = (150, 30, 18), (205, 205, 180), (26, 22, 88), (205, 180, 20)
FLAT_BLUE = (40, 40, 104)  # the palette of the screen has no blue between, the light of the page would make stripes


def stripes(draw, w, h, *rows):
    y = 0
    for part, color in rows:
        draw.rectangle((0, round(y * h), w, round((y + part) * h)), fill=color)
        y += part


def spain(draw, w, h):
    stripes(draw, w, h, (.25, RED), (.5, YELLOW), (.25, RED))
    # the coat of arms, as much as fits: a shield between two pillars, a crown
    x, y, u = w * .34, h * .5, h / 29
    for side in (-6.2, 6.2):
        draw.rectangle((x + side * u - .7 * u, y - 4 * u, x + side * u + .7 * u, y + 4 * u), fill=(190, 185, 165))
        draw.rectangle((x + side * u - 1.2 * u, y + 3.2 * u, x + side * u + 1.2 * u, y + 4.2 * u), fill=(120, 60, 20))
    draw.pieslice((x - 4 * u, y - 1.5 * u, x + 4 * u, y + 5.5 * u), 0, 180, fill=(140, 40, 25))
    draw.rectangle((x - 4 * u, y - 3.5 * u, x + 4 * u, y + 2 * u), fill=(140, 40, 25))
    draw.rectangle((x, y - 3.5 * u, x + 4 * u, y - .3 * u), fill=(190, 185, 165))
    draw.rectangle((x - 4 * u, y - .3 * u, x, y + 2.6 * u), fill=(170, 120, 20))
    draw.rectangle((x - 3 * u, y - 6 * u, x + 3 * u, y - 3.9 * u), fill=(140, 85, 20))


def sweden(draw, w, h):
    draw.rectangle((0, 0, w, h), fill=FLAT_BLUE)
    draw.rectangle((w * 5 / 16, 0, w * 7 / 16, h), fill=YELLOW)
    draw.rectangle((0, h * .4, w, h * .6), fill=YELLOW)


def czech(draw, w, h):
    stripes(draw, w, h, (.5, WHITE), (.5, RED))
    draw.polygon(((0, 0), (w * .5, h * .5), (0, h)), fill=BLUE)


def poland(draw, w, h):
    stripes(draw, w, h, (.5, WHITE), (.5, RED))


def flag(paint, right):
    """a flag on the paper: the slope and the light of the page of the book"""
    w, h = (66, 33) if right else (73, 34)
    height = 29
    flat = Image.new('RGB', (w * SCALE, height * SCALE))
    paint(ImageDraw.Draw(flat), flat.width, flat.height)
    big = Image.new('RGBA', (w * SCALE, h * SCALE))
    source, target = flat.load(), big.load()
    for x in range(int(1.4 * SCALE), int((w - 1.4) * SCALE)):
        t = x / (w * SCALE)
        top = (1.2 + 1.9 * t) if right else (3.8 - 2.8 * t)
        # the left page is lighter to the middle of the book, the right one darker there
        light = (.80 + .35 * min(1, t * 5) ** .5 * (1 - .12 * t)) if right else (.86 + .16 * t)
        for y in range(height * SCALE):
            color = source[x, y]
            target[x, int(top * SCALE) + y] = (color if color == FLAT_BLUE else tuple(min(255, int(c * light)) for c in color)) + (255,)
    return big.resize((w, h), Image.BOX)


MARGIN = (3, 4, 0, 3)  # the shadow around a bookmark: left, top, right, bottom


# the bookmarks: the edge and the middle of the face, the left and the right edge, the ring and the arrow (colors of
# the palette of the screen: no dithering inside, only the edges blended)
BOOKMARK = ((56, 60, 28), (72, 80, 36), (44, 48, 28), (48, 52, 24), (174, 129, 16), (194, 182, 52))


def bookmark(direction, colors=BOOKMARK):
    """a bookmark as the one of the game (an ornament in a ring, the shadow on the paper) in another color, its ornament
    an arrow to the next (1) or previous (-1) page"""
    w, h = 23, 27
    dark, light, left_edge, right_edge, ring, shape = colors
    face = Image.new('RGB', (w, h))
    for y in range(h):
        for x in range(w):
            # darker to the edges, more to the left one
            t = min(1, x / 5, (w - 1 - x) / 2.5, y / 3, (h - 1 - y) / 3)
            face.putpixel((x, y), tuple(round(a + (b - a) * t) for a, b in zip(dark, light)))
    s = SCALE
    layer = Image.new('L', (w * SCALE, h * SCALE))
    ImageDraw.Draw(layer).ellipse((3 * s, 3.6 * s, 20 * s, 23.4 * s), outline=255, width=int(1.25 * s))
    face.paste(ring, (0, 0), layer.resize((w, h), Image.BOX))
    cx, cy = 11.5, 13.5
    points = ((-5.2, -2), (-.4, -2), (-.4, -6), (5.6, 0), (-.4, 6), (-.4, 2), (-5.2, 2))
    # the arrow in the color of the ring, the lighter one over it a bit smaller and higher: the shade at its edges
    for color, size, up in ((ring, 1, 0), (shape, .86, .45)):
        layer = Image.new('L', (w * SCALE, h * SCALE))
        ImageDraw.Draw(layer).polygon([((cx + direction * (x * size + (1 - size) * 1.2)) * s, (cy + y * size - up) * s)
                                       for x, y in points], fill=255)
        face.paste(color, (0, 0), layer.resize((w, h), Image.BOX))
    # the dark edges
    for y in range(h):
        for x in range(w):
            if x == 0 and y > 1 or y == h - 1:
                face.putpixel((x, y), left_edge)
            elif x == w - 1:
                face.putpixel((x, y), right_edge)
    left, top, right, bottom = MARGIN
    picture = Image.new('RGBA', (left + w + right, top + h + bottom))
    # the part of the light the shadow takes, by the distance from the edge
    side, under = (.36, .18, .05), (.38, .22, .09)
    for y in range(picture.height):
        for x in range(picture.width):
            dx, dy = left - x, y - (top + h) + 1
            up = top - y
            shade = 0
            if dy > 0:
                shade = under[dy - 1] * (1 if dx <= 0 else (.8, .45, .15)[dx - 1])
            elif up > 0:
                # over the corner only
                far = abs(x - left + 1) if x >= left - 1 else (left - 1 - x) * 1.6
                shade = max(0, .40 - .055 * up * up / 2 - .075 * far)
            elif dx > 0:
                shade = side[dx - 1]
            picture.putpixel((x, y), (10, 8, 0, round(255 * shade)))
    picture.paste(face, (left, top))
    return picture


def main():
    folder = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'languages')
    os.makedirs(folder, exist_ok=True)
    for name, paint, right in (('es', spain, False), ('sv', sweden, False), ('cs', czech, True), ('pl', poland, True)):
        flag(paint, right).save(os.path.join(folder, 'flag_%s.png' % name))
    bookmark(1).save(os.path.join(folder, 'bookmark_next.png'))
    bookmark(-1).save(os.path.join(folder, 'bookmark_previous.png'))


if __name__ == '__main__':
    main()
