DecompressTMAPS extracts the tmaps (world textures and billboard sprites) of Magic Carpet 1, Hidden Worlds and
Magic Carpet 2 with all frames of their animations, as PNG (with transparency), BMP or raw data. It also draws the
RLE sprite files (HSPR, MSPR, FONT, BUILD, POINTERS) and unpacks any RNC packed file.

The exe needs no DLLs (PNG through stb_image_write of the main project, remc2\lib). Build it with
DecompressTMAPS.sln (x64 or Win32).

By the game (the palette and the tmaps file are taken from the DATA folder of the CD files):

  DecompressTMAPS.exe --game mc1   --data <MC1\CD_Files\DATA> -o out-mc1
  DecompressTMAPS.exe --game mc1hw --data <MC1\CD_Files\DATA> -o out-hw
  DecompressTMAPS.exe --game mc2 --world day|night|cave --data <MC2\CD_Files\DATA> -o out-day

By the files (as before):

  DecompressTMAPS.exe -p PALD-0.DAT -t TMAPS0-0.DAT -f 0 -o out-day
  DecompressTMAPS.exe -p PALN-0.DAT -t TMAPS1-0.DAT -f 1 -o out-night
  DecompressTMAPS.exe -p PALC-0.DAT -t TMAPS2-0.DAT -f 2 -o out-cave
  (-f sets the MC2 world: the "-other" names and the cave records; --max-images <n> the count of tmaps)

Sprites (a TAB of 6 byte records; MC1 files packed whole are unpacked):

  DecompressTMAPS.exe -nornc -p PALD-0.DAT -t HSPRD0-0.DAT -o out-hspr

Unpack one RNC file (MC1 palettes, blocks, sky, ...):

  DecompressTMAPS.exe -u PAL0-0.DAT pal0-0.bin

Output options: -i png|pnga|bmp|data|rnc (png), -o <folder> (.\out), --prefix <text> (the TAB name + "-"),
--padding <n>. Files are named <prefix><index>-<frame>: frame 00 is the tmap as stored, 01.. the following frames
of the animation (at most 24; the extraction stops when the animation comes back to the first or repeats a frame).

Sources:
  DecompressTMAPS.cpp  the command line, the game profiles, the extraction
  TmapAnimation.*      the animation of the tmaps as the games do it (FLC like delta frames)
  Rnc.*                RNC ProPack unpacking
  BitmapIO.*           PNG / BMP writing

Changes against the version of 2026-02 (the output of MC2 is otherwise the same byte for byte / pixel for pixel):
  - empty TAB slots (size 1) are skipped; before they became a copy of a neighbouring tmap
  - tmaps stored without RNC (MC1 tmap 143) are copied as the games do; before the next tmap was taken
  - day: tmap 010 is no longer "-other" (the list had no end mark and was read past its end)
  - pnga writes <name>-NN.png and <name>-NN-alpha.png for every frame, bmp every frame (before frame 00 only)
  - bmp: not mirrored, alpha defined; rnc: the whole block with its 18 byte header
  - the PNG has no "Title" text chunk
