# the pause menu, the abandon dialog and the help frames of MC1 (port only) from MC2: the sprites of HSPRD0-0 (the
# day set, the fixed PNGs of enhancedassets/MC2 where there are some, else the original data with PALD-0) and the
# texts of the MC2 language files, to enhancedassets/MC1 (the port reads them without MC2)
#   python export_mc2_menu.py <MC2 DATA directory>
import os
import struct
import sys

from PIL import Image

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
FIXED = os.path.join(ROOT, 'enhancedassets', 'MC2', 'graphics', 'fixed', 'menu', 'DAY')
LANGUAGES = os.path.join(ROOT, 'enhancedassets', 'MC2', 'languages')
OUT_GRAPHICS = os.path.join(ROOT, 'enhancedassets', 'MC1', 'graphics', 'menu')
OUT_LANGUAGES = os.path.join(ROOT, 'enhancedassets', 'MC1', 'languages')

# the sprite of HSPRD0-0 -> the name in MC1
SPRITES = {
    168: 'row_left', 169: 'row_middle', 170: 'row_right',
    171: 'frame_corner', 172: 'frame_side', 173: 'frame_top',
    174: 'pause_save', 175: 'pause_load', 176: 'pause_sound', 177: 'pause_music', 178: 'pause_options',
    257: 'button_ok', 258: 'button_cancel',
}

# the MC1 language (settings + 97h: 0 English, 1 French, 2 German, 3 Italian) -> the MC2 file (L2 English, L1
# French, L3 German, L5 Italian)
LANGUAGE_FILES = {'e': 'L2.TXT', 'f': 'L1.TXT', 'g': 'L3.TXT', 'i': 'L5.TXT'}
STRINGS_OFFSET = 4785  # the first string of the L files
# the key in MC1 -> the MC2 string
STRINGS = {
    'abandon': 2, 'load': 423, 'save': 424, 'paused': 425, 'music': 426, 'sound': 427, 'options': 428, 'failed': 429,
}


def decode_sprite(data, offset, width, height, palette):
    # the rows: a signed byte < 0 skips, > 0 copies, 0 ends the row
    image = Image.new('RGBA', (width, height), (0, 0, 0, 0))
    pixels = image.load()
    at = offset
    for y in range(height):
        x = 0
        while True:
            count = struct.unpack_from('b', data, at)[0]
            at += 1
            if count == 0:
                break
            if count < 0:
                x -= count
                continue
            for _ in range(count):
                index = data[at]
                at += 1
                if x < width:
                    r, g, b = palette[index * 3:index * 3 + 3]
                    pixels[x, y] = (r * 255 // 63, g * 255 // 63, b * 255 // 63, 255)
                x += 1
    return image


def export_sprites(data_dir):
    tab = open(os.path.join(data_dir, 'HSPRD0-0.TAB'), 'rb').read()
    dat = open(os.path.join(data_dir, 'HSPRD0-0.DAT'), 'rb').read()
    palette = open(os.path.join(data_dir, 'PALD-0.DAT'), 'rb').read()
    os.makedirs(OUT_GRAPHICS, exist_ok=True)
    for index, name in SPRITES.items():
        offset, width, height = struct.unpack_from('<IBB', tab, index * 6)
        fixed = os.path.join(FIXED, 'HSPRD0-0.DAT_%d.png' % index)
        if os.path.exists(fixed):
            image = Image.open(fixed).convert('RGBA')
            source = 'fixed'
        else:
            image = decode_sprite(dat, offset, width, height, palette)
            source = 'HSPRD0-0'
        image.save(os.path.join(OUT_GRAPHICS, name + '.png'))
        print('%3d %-14s %3dx%-3d %s' % (index, name, image.size[0], image.size[1], source))


def export_strings():
    os.makedirs(OUT_LANGUAGES, exist_ok=True)
    for letter, file in LANGUAGE_FILES.items():
        strings = open(os.path.join(LANGUAGES, file), 'rb').read()[STRINGS_OFFSET:].split(b'\0')
        lines = [b'# the texts of the pause menu (MC2 ' + file.encode() + b', cp437): key=text']
        for key, index in STRINGS.items():
            lines.append(key.encode() + b'=' + strings[index])
        open(os.path.join(OUT_LANGUAGES, 'menu_%s.txt' % letter), 'wb').write(b'\n'.join(lines) + b'\n')
        print(letter, file, [strings[i].decode('cp437') for i in STRINGS.values()])


if __name__ == '__main__':
    export_sprites(sys.argv[1] if len(sys.argv) > 1 else 'C:/prenos/AWE32EmuData/cdrom/mc2iso/DATA')
    export_strings()
