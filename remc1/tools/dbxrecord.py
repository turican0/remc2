import os, subprocess, sys

# dbxrecord.py <level> <out.rec> [play] [--asgame | --classic] [--scale N] [--continue <play.rec>]: the original MC1 (CARPET.EXE -custom -level <level>) in
# dosbox-x-remc1 with the input of player 0 recorded at 3C9D0 (10 bytes a frame); with "play" the file is played
# instead. The port plays the file with the env REMC1_PLAY=<out.rec> and the same level (remc2 -game mc1 -custom
# -level <level>).
# --asgame: the level as in the game started from the menu (the menu initialised, the English texts, the level won
# check, the results and the menu after the level, see AS_GAME_POKES; the port: -asgame). --scale N: the window of
# DOSBox N times the game (normalNx, the config has 2). --continue <play.rec>: the recording of the level <level>
# replayed first (without the 3D view, REMC1_PLAY_NORENDER), then the player has the input (the results, the menu:
# save the game, the next level) and the next level is recorded to <out.rec>. --classic: CARPET.EXE without -custom
# (<level> unused), the player goes through the menus (the language, the sound setup, a new game), the input of the
# levels is recorded (with --continue the first level is the replayed one). --render: the replay of --continue with the 3D view.
# --dumpstart <file>: the DOS memory 0-400000h written at the first frame of the (first) level. The original always runs
# with the fixes of mkregression.py fix_pokes. --resume <play.rec> <frames>: the level (loaded by the player) replayed
# by the first <frames> of the recording without the 3D view, then the player has the input in the same level (the 3D
# view back) and records the rest; <out> = the replayed part + the rest (kept as <out>_part1.rec, <out>_part2.rec).
# --show <frame> (with play): the recording replayed fast, muted and without the 3D view up to the frame, then as
# played (watching a spot of the recording).
SCR = os.path.dirname(os.path.abspath(__file__))
DBX = r"c:\prenos\dosbox-x-remc1\bin\x64\Release"
# at the call of 34B40 (340D9) the start of -custom patched: jnz 34113 -> nop nop (InitMenu 4A980 called), jmp 3411A ->
# jmp 3411C (then the -custom start), push 2575D8 (ftext) -> 257580 (etext) at 3411F; at the first 20FB0 the flags of
# -custom (settings 583A0 + 1, 100h: no level won check) cleared and the menu item byte_12CBCE 5 (results after a level)
AS_GAME_POKES = "2050D9,205113,9090;2050D9,20511A,EB00;2050D9,20511F,80752500;1F1FB0,583A1,00;1F1FB0,2EABCE,05"
args = [a for a in sys.argv[1:]]
asGame = "--asgame" in args
scale = None
if "--scale" in args:
    scale = int(args[args.index("--scale") + 1])
    del args[args.index("--scale"):args.index("--scale") + 2]
classic = "--classic" in args
render = "--render" in args
gl = "--gl" in args  # the window scaled by the graphics card (openglnb, --scale times 320x200), not by the CPU
args = [a for a in args if a not in ("--asgame", "--classic", "--render", "--gl")]
dumpStart = None
if "--dumpstart" in args:
    dumpStart = os.path.abspath(args[args.index("--dumpstart") + 1])
    del args[args.index("--dumpstart"):args.index("--dumpstart") + 2]
replay = None
if "--continue" in args:
    replay = os.path.abspath(args[args.index("--continue") + 1])
    del args[args.index("--continue"):args.index("--continue") + 2]
resume = None
if "--resume" in args:
    at = args.index("--resume")
    resume = (os.path.abspath(args[at + 1]), int(args[at + 2]))
    del args[at:at + 3]
show = None
if "--show" in args:
    show = int(args[args.index("--show") + 1])
    del args[args.index("--show"):args.index("--show") + 2]
level, out = args[0], os.path.abspath(args[1])
final = out
if resume:
    # the first <frames> of the recording replayed (<out>_part1.rec), the rest played and recorded (<out>_part2.rec),
    # both joined to <out> at the end; nothing existing overwritten
    base = os.path.splitext(out)[0]
    part1, out = base + "_part1.rec", base + "_part2.rec"
    for name in (final, part1, out):
        if os.path.exists(name):
            sys.exit("exists: " + name)
    data = open(resume[0], "rb").read()
    if len(data) < resume[1] * 10:
        sys.exit("%s has only %d frames" % (resume[0], len(data) // 10))
    open(part1, "wb").write(data[:resume[1] * 10])
    replay = part1
mode = "REMC1_PLAY" if len(args) > 2 and args[2] == "play" else "REMC1_RECORD"
conf = os.path.join(SCR, "rec%s.conf" % level)
subprocess.run([sys.executable, os.path.join(SCR, "mkconf.py"), "CARPET.EXE" if classic else "CARPET.EXE -custom -level %s" % level, conf], check=True)
if scale:
    text = open(conf).read()
    if gl:
        swap = {"scaler=": "scaler=none", "output=": "output=openglnb",
                "windowresolution=": "windowresolution=%dx%d" % (320 * scale, 240 * scale), "aspect=": "aspect=true"}
    else:
        swap = {"scaler=": "scaler=normal%dx" % scale}
    text = "\n".join(next((v for k, v in swap.items() if line.strip().startswith(k)), line) for line in text.splitlines())
    open(conf, "w").write(text + "\n")
env = dict(os.environ)
env[mode] = "20D9D0,26C400,7413,A,%s" % out
if show is not None:
    env["REMC1_PLAY_NORENDER"] = "1FB700"
    env["REMC1_PLAY_FAST"] = "1"
    env["REMC1_PLAY_SHOW"] = str(show)
if replay:
    env["REMC1_PLAY"] = "20D9D0,26C400,7413,A,%s" % replay
    if not render:
        env["REMC1_PLAY_NORENDER"] = "1FB700"  # 2A700, the 3D view
        env["REMC1_PLAY_FAST"] = "1"  # the replay in the fast forward and muted
# the fix of the original 360C0 always (mkregression.py fix_pokes, as the port)
sys.path.insert(0, SCR)
from mkregression import fix_pokes
env["REMC1_POKE"] = fix_pokes("mc1") + (";" + AS_GAME_POKES if asGame else "")
if dumpStart:
    env["REMC1_DUMP"] = "20D9D0,0,400000,%s" % dumpStart  # 3C9D0, the DOS memory at the first frame of the level
    env["REMC1_DUMP_INPUT"] = "1"
try:
    subprocess.run([os.path.join(DBX, "dosbox-x.exe"), "-conf", conf], cwd=DBX, env=env)
finally:
    os.remove(conf)
if os.path.exists(out):
    print(out, os.path.getsize(out) // 10, "frames")
    if resume and os.path.getsize(out):
        open(final, "wb").write(open(part1, "rb").read() + open(out, "rb").read())
        print(final, os.path.getsize(final) // 10, "frames")
