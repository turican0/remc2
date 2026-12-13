import argparse, os, random, shutil, struct, subprocess, sys, tempfile, time

# mkregression.py <mc1|mc1hw> <levels...> [--frames 2000] [--every 100] [--input actions|idle]: the regression tests of
# MC1 / HW for remc2-regression-test (memimages/regressions-<game>/level<NNN>, NNN = level + 1): input.rec (the input
# of player 0, 10 bytes a frame) played in the original in dosbox-x-remc1 (branch mc1, REMC1_PLAY at 3C9D0), the state
# dumped every --every frames at 20FB0 (REMC1_DUMP_EVERY) and packed to reference.binz by remc2-regression-test
# --pack_mc1. --input actions: a random flight with all spells (the cheat commands 30), idle: no input. --as_game: the
# level as started from the menu (as dbxrecord.py --asgame; options.txt "-asgame" for the port). --slot <carpdd??.gam>:
# the saved game (slot.gam, the port -loadslot); with --as_game loaded after the menu is initialised, else the classic
# game (CARPET.EXE without -custom, as Tomas plays it) with the menu replaced (CLASSIC_SLOT_POKES). The original always
# runs with the fix of 360C0 / 36480 (fix_pokes, as the port).
TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(TOOLS, '..', '..'))
DBX = r'c:\prenos\dosbox-x-remc1\bin\x64\Release'
# --dump_from / --keep_dumps (main): the raw dumps of a window of frames instead of the reference
DUMP_FROM = 0
KEEP_DUMPS = None

# the addresses of the dumps (linear in DOSBox): the state pointer AE400 / AE3F0 holds 1F690 and the settings pointer
# AE408 / AE3F8 583A0 in both games; render: the 3D view (2A700 / 2A740), 'ret' written there by --no_render
GAMES = {
    'mc1': { 'exe': 'CARPET.EXE', 'play': '20D9D0,26C400', 'maps': (0x28A1E0, 0x29A1E0, 0x2BA1E0), 'render': 0x1FB700,
             'smooth': 0x2070C0, 'loadLevel': 0x2117A0, 'alloc': 0x2082C0, 'unmap': 0x212DD0, 'free': 0x41E80 },
    'mc1hw': { 'exe': 'HIDDEN.EXE', 'play': '20DD10,26C3F0', 'maps': (0x28A1D0, 0x29A1D0, 0x2BA1D0), 'render': 0x1FB740,
               'smooth': 0x207480, 'loadLevel': 0x211AE0, 'alloc': 0x208680, 'unmap': 0x213110, 'free': 0x421C0 },
}


def fix_pokes(game):
    # FIX OF THE ORIGINAL (as the port Mc1Terrain.cpp SmoothTileHeight_360C0_36480): 360C0 / 36480 checks the
    # corners -101h, -100h, -1, 0 of a tile as mapTerrainType[tile + corner] without the 16-bit wrap, so at the row 0
    # it reads the globals before the map (the sound driver, garbage); patched at the first 407A0 / 40AE0 (the level
    # load) to bx = tile + corner in 16 bits: the corner 0 first (ebx = tile), then sub bx,101h / inc bx / add bx,0FFh
    # in place of xor ebx,ebx + mov bx,ax, all 4 reads from the map (the order does not matter, any steep one returns)
    g = GAMES[game]
    at, code = g['smooth'], '%X' % g['loadLevel']
    disp = struct.pack('<I', g['maps'][0]).hex().upper()
    parts = [(at + o, b) for o, b in [(0x33, disp), (0x45, '6681EB0101'), (0x4C, disp), (0x5E, '6643909090'), (0x65, disp),
                                      (0x77, '6681C3FF00'), (0x7E, disp)]]
    # FIX OF THE ORIGINAL (as the port Mc1Entity.cpp AllocEntity_372C0_37680, MC2 removes them in ReleaseEntity_57F20):
    # with no free entity 372C0 / 37680 takes the last one of the reusable list (state+11F5h, filled by 37220 with the
    # flags 20400h), but the list stays after 37220 and its entity may be freed and created again as another one (a
    # balloon of the castle, taken alive: its index stays in the player data, the panel 22E50 divides by its 88h = 0);
    # 37307-37363 rewritten shorter (4 lists zeroed by edx, the top decremented in memory, pop ecx) with the check:
    # test [ebx+10h],20400h / jnz the take / dec top / jmp 372E0 (the next one, or none)
    state = struct.pack('<I', int(g['play'].split(',')[1], 16)).hex().upper()
    unmap = struct.pack('<i', g['unmap'] - (g['alloc'] + 0x8D)).hex().upper()
    parts.append((g['alloc'] + 0x47, '31D2' + ''.join('8990%s8E0000' % o for o in ('72', '76', '6E', '7A')) + 'A1' + state +
                  '8B90F1110000' + '83C40C' + '8B9C90F5110000' + 'F74310000402007508' + 'FF88F1110000' + 'EB99' +
                  '53' + 'E8' + unmap + 'A1' + state + 'C6434000' + 'FF88F1110000' + '59' + '90' * 6))
    # FIX OF THE ORIGINAL (as the port Mc1SceneryActions.cpp VolcanoAction_25EC0_25EC0): 25EC0 writes FAh to word_0x1A of
    # the previous volcano (state+24h), kept after it was freed; its entity may be a castle by then (the size FAh, 28FE0
    # reads past the build sprites); 25F98-25FC3 rewritten: imul ebp,eax,0A4h / lea eax,[edx+7463h] / lea edx,[eax+ebp] /
    # cmp edx,eax / jbe 25FC4 / cmp word [edx+40h],0203h (class 3 model 2) / je 25FC4 / mov word [edx+1Ah],0FAh
    parts.append((0x1F6F98, '69E8A4000000' + '8D8263740000' + '8D1428' + '39C2' + '7619' + '66817A400302' + '7411' +
                  '66C7421AFA00' + '90' * 11))
    # and the cloud of the previous volcano (state+26h) freed by 41E80 / 421C0, kept too: a castle freed without 47A70 (its
    # walls left, the owner keeps it in 32h); 2600E-2603C rewritten: imul ebp,eax,0A4h / add edx,7463h / lea eax,[edx+ebp] /
    # cmp eax,edx / jbe 2603D / cmp word [eax+40h],0203h / je 2603D / push eax / call 41E80 / add esp,4
    call = struct.pack('<i', g['free'] - 0x2602F).hex().upper()
    parts.append((0x1F700E, '69E8A4000000' + '81C263740000' + '8D042A' + '39D0' + '761C' + '668178400302' + '7414' +
                  '50' + 'E8' + call + '83C404' + '90' * 11))
    return ';'.join('%s,%X,%s' % (code, a, b) for a, b in parts)
# --as_game (as dbxrecord.py --asgame, the port -asgame), MC1 only: at the call of 34B40 (340D9) the start of -custom
# patched: jnz 34113 -> nop nop (InitMenu 4A980 called), jmp 3411A -> jmp 3411C (then the -custom start), push 2575D8
# (ftext) -> 257580 (etext) at 3411F; at the first 20FB0 the flags of -custom (settings 583A0 + 1, 100h: no level won
# check) cleared and the menu item byte_12CBCE 5 (results after a level)
AS_GAME_POKES = '2050D9,205113,9090;2050D9,20511A,EB00;2050D9,20511F,80752500;1F1FB0,583A1,00;1F1FB0,2EABCE,05'


def slot_pokes(path, code='20511C', game='mc1'):
    # 51AF0 at 3411C (after InitMenu): the names (settings 583A0 + 1Dh, 3Dh), the level (+ 11h), the progress of
    # player 0 (state 1F690 + 340Bh + 7CBh), 12CBD0 (HW 12CBC0), 12CBD1, newGame 9687C = 0, the 0Ch bytes of state + 2195h
    b01 = 0x2EABD0 if game == 'mc1' else 0x2EABC0
    data = open(path, 'rb').read()
    assert len(data) == 142 and struct.unpack_from('<i', data, 0)[0] == 4
    level, b0, b1 = struct.unpack_from('<i', data, 0x64)[0], data[0x80], data[0x81]
    parts = [(0x583BD, data[0x18:0x38]), (0x583DD, data[0x38:0x58]), (0x583B1, struct.pack('<H', (level // 4 - b0 - b1) & 0xFFFF)),
             (0x23266, data[0x68:0x80]), (b01, bytes([b0, b1])), (0x25487C, b'\0'), (0x21825, data[0x82:0x8E])]
    return ';'.join('%s,%X,%s' % (code, a, b.hex().upper()) for a, b in parts)


# --slot without --as_game: at the first 4AB20 (RunMenu) the saved game (slot_pokes), menuDone 96880 = 1, the music
# and the digital sound off (939CC, 939CD, 939E4, 939E5: the sound setup with the drivers is skipped, a song on no
# driver crashes in 5F420), the menu item 6 of InitMenu kept (4F3F0: the language of language.inf, 0, the English
# texts); at the first 20FB0 the menu item byte_12CBCE 5 (the results after the level); the port -loadslot.
# HW: RunMenu 4AE60, the menu item 12CBBE (the rest at the same addresses)
def classic_slot_pokes(path, game='mc1'):
    run, item = ('21BB20', '2EABCE') if game == 'mc1' else ('21BE60', '2EABBE')
    return (slot_pokes(path, run, game) + ';{0},254880,01;{0},2519CC,0000;{0},2519E4,0000'.format(run)
            + ';1F1FB0,%s,05' % item)


def actions_input(frames, seed, spells=tuple(range(24))):
    # a random flight: the cheats (all spells, mana), keys of spells, the spells grid and the map, both buttons
    rnd = random.Random(seed)
    rec = bytearray()
    segment_end = 0
    mode_end = -1
    mode = 0
    move_x = move_y = 0
    buttons = 0
    for f in range(frames):
        command, param, param2 = 0, 0, 0
        if f == 0:
            command = 1
        elif f == 50:
            command, param = 30, 1
        elif f == 55:
            command, param = 30, 2
        elif f == 60:
            command, param, param2 = 23, 1, 0
        elif f == 61:
            command, param, param2 = 23, 2, 16
        if mode and f == mode_end:
            if mode == 2:
                command, param = rnd.choice(((21, rnd.choice(spells)), (22, rnd.choice(spells))))
            else:
                command, param = 20, 0
            mode = 0
            segment_end = f + 1
        elif not mode and f >= 100 and f >= segment_end:
            segment_end = f + rnd.randint(40, 250)
            move_x = rnd.choice((0, 0, 0, 10, -10, 25, -25, 40))
            move_y = rnd.choice((0, 0, 0, 8, -8, 15, -15))
            buttons = rnd.choice((1, 1, 1, 1, 0, 2, 1 | 4, 1 | 8))
            r = rnd.random()
            if r < 0.2:
                mode, mode_end = 2, f + rnd.randint(10, 60)
                command, param = 20, 2
            elif r < 0.3:
                mode, mode_end = 4, f + rnd.randint(10, 60)
                command, param = 20, 4
            elif r < 0.4:
                command, param, param2 = 23, rnd.randint(0, 9), rnd.choice(spells)
            else:
                command, param = rnd.choice(((21, rnd.choice(spells)), (22, rnd.choice(spells))))
        b = buttons if not mode else 0
        if f >= 100 and not mode:
            if rnd.random() < 0.06:
                b |= 0x10
            if rnd.random() < 0.04:
                b |= 0x20
        on = f >= 100 and not mode
        rec += struct.pack('<Bbbbb B4s', command, param, param2, move_x if on else 0, move_y if on else 0,
                           b if f >= 100 else 0, bytes(4))
    return bytes(rec)


def idle_input(frames):
    # the player joins (command 1), then nothing
    return bytes([1] + [0] * 9) + bytes(10 * (frames - 1))


GAME = r'c:\prenos\dosbox-x-remc1\mc1-orig'


def copy_game(target):
    # the original copies its data files to C:\CARPET.CD at every start and reads them while it runs: each DOSBox gets
    # its own copy of the game (without the intro movies), so DOSBoxes in parallel do not read a file being rewritten
    shutil.copytree(GAME, target, ignore=shutil.ignore_patterns('INTRO'))


def make_conf(exe_line, out, game):
    subprocess.run([sys.executable, os.path.join(TOOLS, 'mkconf.py'), exe_line, out], check=True)
    text = open(out).read().replace('\ncycles=auto\n', '\ncycles=max\n')
    text = text.replace('mount c c:/prenos/dosbox-x-remc1/mc1-orig/', 'mount c %s/' % game.replace('\\', '/'))
    open(out, 'w').write(text)


def make_test(game, level, frames, every, kind, pack_exe, out_root, seed=None, spells=tuple(range(24)), render=True, input_file=None,
              as_game=False, slot=None):
    g = GAMES[game]
    folder = os.path.join(out_root, 'level%03d' % (level + 1))
    os.makedirs(folder, exist_ok=True)
    options = os.path.join(folder, 'options.txt')
    if as_game:
        assert game == 'mc1'
        open(options, 'w').write('-asgame\n')
    elif os.path.exists(options):
        os.remove(options)
    slot_copy = os.path.join(folder, 'slot.gam')
    if slot:
        assert game == 'mc1' or not as_game
        shutil.copyfile(slot, slot_copy)
    elif os.path.exists(slot_copy):
        os.remove(slot_copy)
    if seed is None:
        seed = (100 if game == 'mc1' else 200) + level
    data = actions_input(frames + 10, seed, spells) if kind == 'actions' else idle_input(frames + 10)
    if input_file:
        data = open(input_file, 'rb').read()
    open(os.path.join(folder, 'input.rec'), 'wb').write(data)
    work = tempfile.mkdtemp(prefix='mc1reg')
    try:
        conf = os.path.join(work, 'dbx.conf')
        game_dir = os.path.join(work, 'game')
        copy_game(game_dir)
        make_conf(g['exe'] if slot and not as_game else '%s -custom -level %d' % (g['exe'], level), conf, game_dir)
        dumps = [
            '1F1FB0,1F694,4,%s' % os.path.join(work, 'rand.bin'),
            '1F1FB0,26AF3,280A0,%s' % os.path.join(work, 'entities.bin'),
            '1F1FB0,22A9B,4008,%s' % os.path.join(work, 'players.bin'),
            '1F1FB0,583A0,8E7E,%s' % os.path.join(work, 'settings.bin'),
        ] + ['1F1FB0,%X,10000,%s' % (a, os.path.join(work, n)) for a, n in zip(g['maps'], ('terrain.bin', 'height.bin', 'angle.bin'))]
        env = dict(os.environ)
        env['REMC1_PLAY'] = '%s,7413,A,%s' % (g['play'], os.path.join(folder, 'input.rec'))
        env['REMC1_DUMP'] = ';'.join(dumps)
        env['REMC1_DUMP_EVERY'] = str(every)
        env['REMC1_DUMP_HIT'] = str(frames)
        env['REMC1_DUMP_EXIT'] = '1'
        if DUMP_FROM:
            env['REMC1_DUMP_FROM'] = str(DUMP_FROM)
        pokes = [fix_pokes(game)]
        if not render:
            # the original without the 3D view: the HW one overwrites its tmap cache and divides by a frame of height 0
            pokes.append('1F1FB0,%X,C3' % g['render'])
        if as_game:
            pokes.append(AS_GAME_POKES)
        if slot:
            pokes.append(slot_pokes(slot) if as_game else classic_slot_pokes(slot, game))
        env['REMC1_POKE'] = ';'.join(pokes)
        dbx = subprocess.Popen([os.path.join(DBX, 'dosbox-x.exe'), '-conf', conf], cwd=DBX, env=env,
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        # after a won level the original plays its film and DOSBox does not exit: closed once all the dumps are written
        full = 0x280A0 * (frames // every)
        entities = os.path.join(work, 'entities.bin')
        start = time.time()
        while dbx.poll() is None:
            if time.time() - start > max(3600, frames // 3):  # long games, a loaded machine
                dbx.kill()
                break
            if not KEEP_DUMPS and os.path.exists(entities) and os.path.getsize(entities) >= full \
                    and time.time() - os.path.getmtime(entities) > 30:
                dbx.kill()
                break
            time.sleep(5)
        dbx.wait()
        if KEEP_DUMPS:
            # the raw dumps kept (rand, entities, players, settings, maps: each file all the dumps), no reference
            os.makedirs(KEEP_DUMPS, exist_ok=True)
            for name in ('rand.bin', 'entities.bin', 'players.bin', 'settings.bin', 'terrain.bin', 'height.bin', 'angle.bin'):
                if os.path.exists(os.path.join(work, name)):
                    shutil.copyfile(os.path.join(work, name), os.path.join(KEEP_DUMPS, name))
            entities = os.path.join(KEEP_DUMPS, 'entities.bin')
            dumped = os.path.getsize(entities) // 0x280A0 if os.path.exists(entities) else 0
            print('%s level %d: %d dumps kept in %s' % (game, level, dumped, KEEP_DUMPS), flush=True)
            return dumped > 0
        reference = os.path.join(folder, 'reference.binz')
        entities = os.path.join(work, 'entities.bin')
        dumped = os.path.getsize(entities) // 0x280A0 if os.path.exists(entities) else 0
        if dumped != frames // every:
            # the original crashed or DOSBox timed out: no partial reference
            print('%s level %d: FAILED (%d of %d dumps)' % (game, level, dumped, frames // every), flush=True)
            return False
        result = subprocess.run([pack_exe, '--pack_mc1', work, reference, str(every)])
        ok = result.returncode == 0 and os.path.exists(reference)
        print('%s level %d: %s' % (game, level, ('%d bytes' % os.path.getsize(reference)) if ok else 'FAILED'), flush=True)
        return ok
    finally:
        shutil.rmtree(work, ignore_errors=True)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('game', choices=sorted(GAMES))
    parser.add_argument('levels', nargs='+', type=int)
    parser.add_argument('--frames', type=int, default=2000)
    parser.add_argument('--every', type=int, default=100)
    parser.add_argument('--input', choices=('actions', 'idle'), default='actions')
    parser.add_argument('--pack_exe', default=os.path.join(ROOT, 'x64', 'Release', 'remc2-regression-test.exe'))
    parser.add_argument('--out', default=None)
    parser.add_argument('--seed', type=int, default=None)
    parser.add_argument('--no_render', action='store_true', help='the original without the 3D view')
    parser.add_argument('--input_file', default=None, help='the input.rec to use (10 bytes a frame)')
    parser.add_argument('--spells', default=None, help='the spells of the actions input, e.g. 0-15,17')
    parser.add_argument('--as_game', action='store_true', help='the level as started from the menu (MC1)')
    parser.add_argument('--slot', default=None, help='the saved game (carpdd??.gam) loaded first (without --as_game: the classic game)')
    parser.add_argument('--dump_from', type=int, default=0, help='no dumps before this frame (with --keep_dumps)')
    parser.add_argument('--keep_dumps', default=None, help='the raw dumps written to this folder instead of the reference')
    args = parser.parse_args()
    global DUMP_FROM, KEEP_DUMPS
    DUMP_FROM, KEEP_DUMPS = args.dump_from, args.keep_dumps and os.path.abspath(args.keep_dumps)
    out_root = os.path.abspath(args.out or os.path.join(ROOT, 'remc2-regression-test', 'memimages', 'regressions-' + args.game))  # DOSBox runs in its own folder
    spells = tuple(range(24))
    if args.spells:
        spells = []
        for part in args.spells.split(','):
            a, _, b = part.partition('-')
            spells += range(int(a), int(b or a) + 1)
        spells = tuple(spells)
    failed = 0
    for level in args.levels:
        if not make_test(args.game, level, args.frames, args.every, args.input, args.pack_exe, out_root, args.seed, spells, not args.no_render, args.input_file,
                         args.as_game, args.slot):
            failed += 1
    sys.exit(1 if failed else 0)


if __name__ == '__main__':
    main()
