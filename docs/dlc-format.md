# DLC format

Status: DRAFT 1. Format number: 1. In remc2 the script language (chapter 6) is implemented and tested, but it is not
connected to the game yet; the rest is a plan.

This file describes DLC packages for Magic Carpet 2 engines. It is written so that another port can implement it
without reading the remc2 sources. Notes that concern only remc2 are in the last chapter.

## 1. Principles

- A DLC is a folder of readable files, or the same folder packed into one `.binz` file: JSON (data), MCS (scripts), PNG (pictures), OGG or WAV (sound).
- No own binary formats and no compiled files. The player and the author need only the game and a text editor.
- The compiler of the script language is a part of the game. The game reads the `.mcs` text when the DLC is loaded,
  compiles it in memory and runs it in its own virtual machine. Nothing compiled is written to the disk.
- Things have names, not numbers: `mc2:goat`, `mc1:crab`, `vissuluths_throne:stone_frog`. The numbers inside the engine are the
  business of each port.
- A DLC can use what the game has, change it, or bring something entirely new.
- The original campaigns do not see a DLC. All changes a DLC makes are valid only while that DLC is played.
- The same input gives the same game on every computer (network game, recordings, rewind).

## 2. Package

```
vissuluths_throne/
  dlc.json                 manifest
  campaign.json            order of the levels, map screen
  dialogs.json             who says what and for how long
  texts/en.json, cs.json   the words, one file per language
  voice/en/, voice/cs/     dubbing, one OGG or WAV per line
  levels/01/level.json     terrain, walls, regions, groups
  levels/01/level.mcs      level script
  creatures/               stone_frog.json, stone_frog.mcs, PNG frames
  spells/ projectiles/ effects/    the same layout as creatures/
  environments/            palettes, terrain tiles, sky
  movies/                  movies with sounds, music and captions
  music/ sounds/           OGG or WAV
  lib/                     shared scripts
```

Only `dlc.json`, `campaign.json` and one level are required. File names are lower case, `/` is the separator, and a
path never leaves the package. JSON and MCS are UTF-8. Unknown JSON keys are an error, so typing mistakes are found.

### 2.1 One file: .binz

`vissuluths_throne.binz` holds the files of the folder in one file, in the format the game already uses for its packed data
(`data.binz`). The names are relative to the folder, so `dlc.json` is one of them. Both forms behave the same. The game
reads the file directly, without unpacking to the disk, and it can pack and unpack it (chapter 9), so no other program
is needed. Appendix A describes the format for other ports.

If a folder and a `.binz` of the same DLC are both present, the folder is used.

### 2.2 dlc.json

```json
{
  "format": 1,
  "id": "vissuluths_throne",
  "version": "0.1.0",
  "title": "text:dlc_title",
  "authors": ["..."],
  "game": "mc2",
  "default_language": "en",
  "save_folder": "vissuluths_throne",
  "logo": "map/logo.png",
  "menu_music": "music/menu.ogg",
  "requires": ["core"]
}
```

`save_folder` is the name of the folder for the saves of the DLC, inside `SAVE/DLC` of the game: only small letters,
digits and `_`. Without it the `id` is used. The saves of the original campaign stay in `SAVE` and a DLC never touches
them. Do not change the name in a later version of the DLC, the players would lose their saves.

`logo` is the name of the DLC for the start of the game (2.4), a PNG with transparency of at most 320 x 26 pixels. The
screen has 320 x 200 pixels there, which are shown 4 : 3. Without it `DLC` and the `title` are written in the letters of
the game.

`menu_music` plays in the main menu and on the map in place of the original one, an OGG or WAV file. It is a loop: the game
plays it over and over, its end has to lead to its beginning. It goes on between the two screens. Without it the original
music plays.

`requires` lists the engine features the DLC needs, for example `mc1_creatures`. A game that does not know a feature
refuses the DLC and names the feature; it never starts it half working.

### 2.3 IDs

`mc2:` and `mc1:` are the contents of the original games, `<dlc id>:` the contents of the DLC. Without a prefix the ID
belongs to the DLC itself. `text:name` in JSON means a text from `texts/`.

### 2.4 campaign.json

```json
{
  "start": "01",
  "map": { "picture": "map/campaign.png", "frame": "map/frame.png" },
  "levels": {
    "01": { "title": "text:level_01", "description": "text:map_01", "next": "02", "place": [120, 80] },
    "16": { "title": "text:level_16", "next": "30" },
    "30": { "title": "text:level_30", "next": "17" }
  },
  "movies": { "intro": "mc2:cut6" }
}
```

Level names are strings; a number has no hidden meaning. A script can choose another way with `level.complete("26")`,
which is how secret levels are entered.

`map` is the map screen of the campaign: the screen of the original game with the picture, places and texts of the DLC.
`picture` is a PNG of exactly 1280 x 960 pixels, `place` of a level is its point on the picture in pixels. The game shows
a part of 640 x 480 and scrolls it when the mouse is at the edge of the screen. It is shown in the 256 colours of the original map with
the two directional error diffusion of `tools/convertpal`; a point which has one of these colours stays as it is. The sign of a level is 54 x 48 pixels with `place` in its middle, keep it 60 pixels from the
edges. A level without `place` is not on the map (a secret one). Without `map` the levels follow each other directly.

`frame` is the frame with the dragons around the map, a PNG of 640 x 480 pixels with transparency, a point is either seen
whole or not at all. The buttons in the corners, 40 x 70 pixels, are drawn over it. Without it the frame of the original
game is used.

Everything else is as in the original game: the flags of the finished levels, the dotted way between them (in the order of
`levels`), one open portal, a click flies there and starts the level. After a victory the table of results is shown, a
right click on a flag shows it again. `description` of a level is the text in the frame at the top, without it there is the
`title`. When `voice/<language>/<name of the text>.ogg` exists, it is read aloud and the music is quieter meanwhile. The key
O hides the text. The buttons in the corners save and load the progress, start the campaign again and leave the DLC. At most 64 levels are on the map.

The finished levels with their results, the next one and the values of `campaign.set` are kept in `campaign.json` in the
save folder of the DLC, a saved position in `SAVE<number>.GAM` and `SAVE<number>.json`. `--dlc-level` neither reads nor
writes them.

The start is the same as of the original game: the logo of Bullfrog, a movie, the title with the comet and the main menu.
Its new game leads to the map. The name of the DLC stands under the logo, under the title and on the altar in the main
menu. The movie is `intro`, without it there is none. The logo, the movie and the title are shown each time the DLC is
started, not with `skipIntro` in the settings. Escape on the map leads back to the main menu, whose load game shows the
saves of the DLC and whose exit ends the game. A network game started there is the original one.

Other `movies` play before a level (`before:01`, ahead of the map) or after it was won
(`after:01`). Each plays once until the game is closed, not again after a defeat, and can be skipped. `--dlc-level`
leaves out the intro and the movie before the level. The movies of the original
game are `mc2:intro` and `mc2:cut1` to `mc2:cut6`, the last one is its ending. An own movie (4.3) is the name of its folder:
`"intro": "movies/intro"`.

The main menu plays the intro and the title by turns, when nobody touches the mouse and the keyboard for a minute.

## 3. Level (level.json)

Coordinates in JSON are tiles, 0 to 255, x first. The map wraps around at the edges.

```json
{
  "map_type": "day",
  "terrain": {
    "generator": { "seed": 39537, "offset": 0, "raise": 2217, "gnarl": 2 },
    "sunk": { "mainland": { "around": [186, 141] } }
  },
  "player": { "start": [186, 148], "spells": "all" },
  "regions": {
    "courtyard": { "circle": [186, 141, 12] },
    "belix_rooms": { "rect": [20, 20, 40, 40] }
  },
  "walls": {
    "gate_farm": { "lines": [[[180, 130], [190, 130]]], "height": 48 }
  },
  "groups": {
    "one_goat": [ { "type": "mc2:goat", "at": [170, 120] } ],
    "ten_goats": [ { "type": "mc2:goat", "in": "courtyard", "count": 10 } ],
    "escape_portals": [
      { "type": "mc2:portal", "at": [179, 134], "to": [30, 30] }
    ]
  }
}
```

(The walls and goats above are only an illustration, not the real plan of a level.)

| Key | Meaning |
|---|---|
| `map_type` | `day`, `night`, `cave`, or an environment of the DLC |
| `terrain.generator` | parameters of the original terrain generator |
| `terrain.cave_height` | height of the ceiling, only for caves |
| `terrain.heightmap` | instead of the generator: 256 x 256 grey PNG, value = height |
| `terrain.land` | land added to the generated one, a list of `{ "in": region, "height": 1 to 196, "shore": 1 to 64 }`; below |
| `terrain.rooms` | rooms of a cave, a list of `{ "in": region, "floor": 0 to 240, "ceiling": 1 to 250, "rough": 0 to 8 }`; below |
| `terrain.spikes` | stalagmites, stalactites and columns in the rooms of a cave, a list of `{ "at": place or places, "radius": 1 to 16, "floor": 0 to 250, "ceiling": 0 to 250 }`; below |
| `terrain.sunk` | one named land that starts under the sea with the walls on it; `terrain.raise()` lifts both. The regions of `except` stay above the sea all the time. Or, when nothing stays above, `around` [x, y] is the point of the land that comes to the place given to `terrain.raise()` |
| `regions` | named areas: `circle` [x, y, radius], `rect` [x1, y1, x2, y2], `polygon` [[x, y], ...] |
| `markers` | named places [x, y] for the function `marker` |
| `walls` | walls the carpet cannot cross, `lines` are lists of corners; every named wall can be opened by a script |
| `groups` | things created together; the group `start` is created at the beginning, others by `spawn()` |
| `player` | `start` [x, y], `spells`, `"all"` or `"none"`, and `spell_level`, the highest level of all the spells the player can choose, 1 (default) to 3 |
| `wizards` | spells and character of the wizards led by the computer, below |
| `pictures` | other pictures of things in this level, `{ "mc2:mine": ["shut.png", "open.png"] }` or only one; a new thing has the first one, a script changes it with `.picture`; at most 64 in a level with those of `things`, so far only of `mc2:mine` |
| `things` | own scenery of this level, below |
| `spell_looks` | other icons and names of spells in this level, below |

`terrain.land` is for more room than the generator gives. Every point inside the region `in` is at least
`height * min(1, distance / shore)` high, where `distance` is the way to the nearest point outside in tiles and `shore` is
12 when it is not there; higher land stays. It is done with the heights of the generator before the surfaces, shores and
rivers are made, so the added land gets them as any other.

`terrain.rooms` digs a cave: only the regions `in` are empty, everything else is rock. `floor` and `ceiling` are heights,
8 of them are one tile, `rough` (2 when it is not there) is how much both of them are uneven. The ceiling is at least 8
above the floor. Where rooms overlap, the lower floor and the higher ceiling are used. A passage should be at least 5 tiles
wide. `"floor": 0` is lava, it is always flat, bubbles by itself and does not hurt; what walks goes around it when it can.
`terrain.spikes` are cones of rock in the rooms: `floor` is how high they grow from the floor, `ceiling` how far they
hang from the ceiling, `radius` their size in tiles. Where both parts meet there is a column nobody goes through.
Without `rooms` the cave is the one of the generator with `cave_height`. The rivers of the generator need
`"rivers": 0`. The walls work in a cave too: the floor and the ceiling of the closed ones meet, `height` is not used.

A spell can look like another one in a level, what it does is up to the script:

```json
"spell_looks": {
  "mc2:magic_mine": {
    "icon": ["levels/02/pictures/eye_icon1.png", "levels/02/pictures/eye_icon2.png", "levels/02/pictures/eye_icon3.png"],
    "level_icons": ["levels/02/pictures/eye_level1.png", "levels/02/pictures/eye_level2.png", "levels/02/pictures/eye_level3.png"],
    "name": "text:spell_eye_mine"
  }
}
```

What is not there stays as in the game. `icon` is the chosen spell and the row of spells, one picture or three, for the
levels of the spell. `level_icons` are the three levels of the spell in the menu. These pictures and
those of `pictures` may have any size, the game shrinks them to the original one: 58 x 51 pixels for the mine, 62 x 34 and
41 x 23 for `icon`, 40 x 22 for `level_icons`. A pixel is either solid or transparent. The other levels are not changed.

Own scenery is a picture that stands in the level like a statue and always turns to the player:

```json
"things": { "stone_eye": { "picture": "levels/02/pictures/stone_eye.png", "height": 1200 } }
```

`height` is how high it is in the world, 256 is a tile (16 to 8000, 256 when it is not there), the width follows from the
picture. The picture may have at most 256 x 256 pixels and is not shrunk. `picture` may be a list too: the scenery begins
with the first one and a script changes them by `.picture`, so it can move. Groups and `create()` use it as
`"type": "stone_eye"`, in a script with the id of the DLC: `create("vissuluths_throne:stone_eye", place)`. It stands on the ground.

A castle grows only when there is no wall in the whole square around its middle: 26 x 26 tiles for the levels 2 and 3,
40 x 40 for 4 and 5, 52 x 52 for 6 and 7.

The keys of `generator`: `seed`, `raise` and `gnarl` must be there, the others have the values of most levels of the
original game.

| Key | Default | Meaning |
|---|---|---|
| `seed` | | 0 to 65535, starts the random numbers |
| `offset` | 0 | place in the map the generator starts at |
| `raise` | | -32768 to 32767, height of the first point |
| `gnarl` | | how rough the land is |
| `rivers` | 2 | number of the rivers |
| `river_height` | 81 | rivers start above this height |
| `high_height`, `high_slope` | 192, 0 | above this height the ground at most this steep is marked as highland |
| `low_height`, `low_slope` | 0, 1 | up to this height the ground at most this steep is marked as lowland |
| `flat_slope` | 22 | land at most this steep gets the texture of flat land |
| `steep_slope` | 14 | land at least this steep gets the texture of rock |

An item of a group is at `at` (a place or a list of places), or somewhere in the region `in`, `count` times (1 to 200).
A portal has its target in `to`; without a target it carries nobody and a region with the script makes something of it.
The exit of the level is `mc2:exit`, the light the levels of the original game end in. It does nothing alone:
`level.complete()` lets the player fly into it and the level ends. One is enough, the last one made counts.
A volcano (`mc2:volcano`) is the mana fountain from the end of the original game, but its mana is real: the spheres do
not vanish and anybody can take them. `mana` is how much it throws out, 20000 when it is not there, about 90000 in a
second. The spheres fall up to some 40 tiles away. When there are too many things in the level, spheres on the ground join
into bigger ones, no mana is lost. `remove()` of its group ends the eruption. Its mountain is 23 tiles wide and grows on
what is there; it hurts nobody. People of the original game go into the houses and vanish there, those of a group stay
outside. A group can hold creatures, wizards, buildings, portals and effects. Fire and smoke may
have `height` above the ground, 256 is a tile, so signs of fire can hang in the air. Every item may have `name`, `yaw` and `params`
(values for the script of the thing).

Scenery and buildings of the original game, for groups and for `create()`:

| Type | What it is |
|---|---|
| `mc2:tree` | burns when it is hit; its fire hurts what stands within about a tile and lights the trees up to 2 tiles away, so a row of trees works as a fuse. A black trunk stays |
| `mc2:standing_stone`, `mc2:dolmen`, `mc2:statue`, `mc2:barrel`, `mc2:vase` | scenery, barrels and vases can be broken |
| `mc2:cave_beast` | creature living only in the original caves: black, red eyes, claws, life 16000 |
| `mc2:mushroom` | a large mushroom of the original caves |
| `mc2:sphere` | a sphere of mana, the size by its `.mana` |
| `mc2:spell` | a vase with a spell, `"spell": "mc2:castle"` in the item of the group says which one. Who touches it has the spell at the first level, in the right hand, and the vase is gone; `player.has_spell("mc2:castle")` waits for it. Only for groups |
| `mc2:mine` | a mine laid by the spell `mc2:magic_mine`, `all("mc2:mine")` finds them |
| `mc2:fire` | burns 12 seconds and hurts what stands in it |
| `mc2:bonfire` | the same fire, but it burns all the time, on water too, and hurts nobody |
| `mc2:explosion` | one explosion |
| `mc2:smoke`, `mc2:black_smoke` | rising column of smoke; each one takes about 35 of the 1000 things |
| `mc2:tent` 4 x 4, `mc2:large_tent` 6 x 4 | tents |
| `mc2:cottage` 9 x 11, `mc2:house` 13 x 11, `mc2:large_house` 13 x 15, `mc2:longhouse` 23 x 11, `mc2:round_house` 11 x 11, `mc2:tower_house` 7 x 7 | houses |
| `mc2:church` 25 x 9, `mc2:temple` 21 x 23, `mc2:gatehouse` 17 x 17, `mc2:monastery` 22 x 22, `mc2:cathedral` 16 x 16 | large buildings |
| `mc2:obelisk` 5 x 5, `mc2:marble_tower` 8 x 8, `mc2:marble_wall_x` 12 x 4, `mc2:marble_wall_y` 4 x 12, `mc2:stone_towers` 13 x 13 | monuments |
| `mc2:burnt_towers` 13 x 13, `mc2:ruined_tower` 13 x 13, `mc2:ruins` 18 x 18 | ruins |
| `mc2:mound` 9 x 9, `mc2:sand_heap` 13 x 13, `mc2:rock` 19 x 19 | shapes of the land |

The sizes are in tiles, width x depth, with the ground the building makes flat around itself, and `at` is the middle; the
building may stand one tile more to the east, its corner must be on an even tile of the textures. A building changes the land, so it needs land above the sea
and room without walls; it rises in a moment after it was created. The game holds at most 1000 things of all kinds.

The wizards led by the computer come with a group or with `create()` as `mc2:wizard`. The `name` of the item says which
one: `nyphur`, `rahn`, `belix`, `jark`, `elyssia`, `yragore` or `prish`; each has its own look and colour. Without a name, or
with another one, a free one comes. There are at most 7 of them at a time and none in a network game. `remove()` takes a
wizard away, he can come again later. A wizard with a castle comes back after his death, so he is `dead` only without it.

```json
"wizards": {
  "default": { "spells": ["mc2:fireball", "mc2:heal"], "aggression": 255 },
  "belix": { "spells": "all", "life": 200 }
}
```

`default` is for all of them, the values under a name change it.

| Key | Default | Meaning |
|---|---|---|
| `spells` | `"all"` | `"all"`, `"none"` or a list; without `mc2:castle` the wizard builds no castle |
| `spell_level` | 1 | 1 to 3 |
| `aggression`, `perception`, `reflexes` | 128 | 0 to 255; with a high aggression he attacks sooner |
| `life` | 100 | 1 to 1000 percent of the life of the player |

The spells: `mc2:fireball`, `mc2:possess`, `mc2:castle`, `mc2:speed_up`, `mc2:morph`, `mc2:heal`, `mc2:shield`, `mc2:lightning`,
`mc2:rebound`, `mc2:meteor`, `mc2:teleport`, `mc2:invisible`, `mc2:beyond_sight`, `mc2:steal_mana`, `mc2:duel`, `mc2:tremor`,
`mc2:crater`, `mc2:earthquake`, `mc2:volcano`, `mc2:summon_army`, `mc2:gravity_well`, `mc2:whirlwind`, `mc2:fools_mana`,
`mc2:magic_mine`, `mc2:alliance`, `mc2:cave_in`.

## 4. Texts, dubbing, animations, movies

### 4.1 Texts and dubbing

`texts/<language>.json` is a plain list: `{ "goat_first": "Try your power on these innocent creatures!!!" }`.
A text missing in the chosen language is taken from `default_language`.

`dialogs.json` holds what is common to all the languages:

```json
{
  "goat_first": { "speaker": "inner_voice", "seconds": 5 },
  "jark_die": { "speaker": "jark", "seconds": 2, "portrait": "portraits/jark.png" }
}
```

The dubbing is `voice/<language>/<line>.ogg` (or `.wav`). The game raises a quiet recording to the loudness of the
original speech, times the player's `dlcSpeechVolume` in `config.json` (180 percent when it is not there), and turns the sounds and the music down while it plays. It is optional line by line: without the file only the text
is shown. The player chooses the language of the texts and of the dubbing separately.

The scripts always wait for `seconds`, never for the length of the sound. The dubbing has another length in each
language and players of one network game may use different ones. If a sound is longer than `seconds`, it is played to
its end and the next line starts after it; the script does not wait for that.

### 4.2 Animations

Animations of creatures, spells and effects are PNG frames described in the JSON of the thing:

```json
{
  "animations": {
    "walk": { "frames": "walk_{dir}_{frame}.png", "directions": 8, "count": 6, "ticks": 3, "loop": true },
    "die": { "frames": "die_{frame}.png", "directions": 1, "count": 9, "ticks": 2, "loop": false }
  }
}
```

A PNG may have any colours and transparency. A renderer with a palette converts it to the nearest colours of the level.
`"use": "mc2:<name>"` instead of `frames` takes an animation of the original game.

### 4.3 Movies and scenes

A movie is a folder with `movie.json` and files in the formats of the original game:

```json
{
  "picture": "intro.dat", "sound": "sound.dat", "music": "music.ogg",
  "events": { "en": [[0, "E", 0], [0, "V", 0], [0, "A", 10], [1, "M", 1], [36, "S", 1], [36, "U", 0], [89, "W", 0], [428, "Y", 0]] },
  "texts": { "en": ["Now it is clear who is the strongest."] }
}
```

- `picture` is a FLC animation as `INTRO/CUT1.DAT`: 320 x 200, 256 colours, the palette (chunk 4) has 0 to 63, the pictures are
  the chunks 7, 13, 15 and 16. A frame has at most 65536 bytes. The game plays one frame less than the head says.
- `sound` holds banks of samples as `SOUND/SOUND.DAT`, not packed: 8 bits mono WAV in 22050 Hz (the fourth of the six qualities) and in 11025 Hz (the fifth). Each
  language can have its own bank with its speech.
- `music` is an OGG or WAV file, played once, or over and over till the end of the movie with `"music_loop": true`.
  `"music_duck": 0.4` is the part of its volume that stays while a speech (the letter `G`) plays; 1 when it is not there. `sound`, `music` and `texts` can be missing.
- `events` is the table of events for each language, `default_language` must be there: number of the frame, letter, number. `A` how long a frame is (in 8.4 ms),
  `E` loads a bank, `S` plays a sample (0 ends all), `G` plays a sample that is a speech, `T` ends it, `H`, `R` a sample in a loop, `F`, `O`, `P` its volume, `M` music, `X` ends it, `V` turns the
  captions on, `U` shows a text, `W` clears it, `Y` turns the captions off.
- The captions are shown when the movie is not in the language of the player or the sound is off, as in the original game. The
  picture is 31 lines higher then.

`--check-dlc` checks all of them. A scene is played by the engine itself: the script takes the camera with `scene.begin()`, moves it, lets creatures act
and talk, and gives it back with `scene.end()`.

## 5. New and changed things

Creatures, spells, projectiles and effects have the same layout: a JSON with the values and, if needed, a script.

### 5.1 Changed creature

```json
{
  "id": "angry_goat",
  "extends": "mc2:goat",
  "life": 3000,
  "speed": [30, 90],
  "script": "angry_goat.mcs"
}
```

What is not written is inherited, the behaviour too. `"replaces": "mc2:goat"` instead of `extends` changes all goats
of the DLC. In the script an `on` handler replaces the inherited one, and `native()` calls the inherited one:

```mcs
# angry_goat.mcs: a goat that fights back
on hit(amount, source):
    native()
    if source != null:
        self.target = source
        shoot("mc2:fireball", source)
```

### 5.2 Entirely new creature

Without `extends` the creature inherits nothing; the script is its whole mind.

```json
{
  "id": "stone_frog",
  "life": 1500,
  "mana": 400,
  "speed": [0, 160],
  "size": [128, 128],
  "moves": "ground",
  "script": "stone_frog.mcs",
  "animations": {
    "ball": { "frames": "ball_{frame}.png", "directions": 1, "count": 8, "ticks": 2, "loop": true },
    "frog": { "frames": "frog_{dir}_{frame}.png", "directions": 8, "count": 4, "ticks": 4, "loop": true }
  }
}
```

```mcs
# stone_frog.mcs: rolls down the hill, unrolls at the bottom and attacks
const SIGHT = 12 * TILE
var cooldown = 0

state rolling:
    on enter:
        self.animation = "ball"
        self.speed = self.max_speed
    on tick:
        var slope = terrain.slope(self.pos)
        if slope == 0:
            goto standing
        self.yaw = terrain.downhill(self.pos)
        move()
    on touch(other):
        damage(other, 200)

state standing:
    on enter:
        self.animation = "frog"
        self.speed = 0
        wait 1s
        goto hunting

state hunting:
    on tick:
        if cooldown > 0:
            cooldown -= 1
        self.target = nearest("wizards", self.pos, SIGHT)
        if self.target == null:
            behave.wander()
            return
        turn_to(self.target.pos, 32)
        self.speed = 40
        move()
        if cooldown == 0 and distance(self.pos, self.target.pos) < 6 * TILE:
            shoot("mc2:fireball", self.target)
            cooldown = 2s

on death(killer):
    effect("mc2:explosion", self.pos)
    drop_mana()
```

## 6. Script language (MCS)

### 6.1 Source text

- UTF-8, line ends LF or CRLF. `#` starts a comment.
- Blocks are made by indentation, four spaces per level. A tab in the indentation is an error.
- Names: letters, digits, `_`, not starting with a digit. Lower and upper case differ.
- Whole numbers `10`, `0x1F`; times `10s`, `500ms`; texts `"..."` with `\"`, `\\`, `\n`; `true`, `false`, `null`.

### 6.2 Values

| Type | Notes |
|---|---|
| integer | 32 bit signed, overflow wraps. There are no fractions. `/` rounds towards zero, `%` has the sign of the left side. Division by zero is an error |
| bool | `true`, `false` |
| text | mostly IDs and names, at most 1024 bytes; `text + text` and `text + integer` join: `"gate_" + 7` |
| pos | place on the map: `.x`, `.y`, `.z`, only for reading; one tile is 256 (`TILE`) |
| entity | a living thing; it equals `null` once the thing no longer exists |
| list | `[1, 2, 3]`, at most 256 items, index from 0, `len(list)`; a list cannot be in a list |
| `null` | nothing |

- A list is a value like a number: `var b = a` makes a copy and a function cannot change the list of its caller.
  `append` returns a new list: `items = append(items, x)`.
- `==` and `!=` compare anything, values of different types are not equal. `<`, `<=`, `>`, `>=` and the arithmetic are
  for integers only.
- A condition must be a bool. `if self.target:` is an error, write `if self.target != null:`.
- `>>` keeps the sign, both shifts use only the lowest 5 bits of the right side.

Time is counted in ticks, one tick is one step of the game. By definition a second has 20 ticks: `2s` is 40; `ms` is
rounded up. Angles are 0 to 2047 for the whole circle.

### 6.3 Structure of a file

| Item | Meaning |
|---|---|
| `use "lib/common.mcs"` | adds functions and constants from another file |
| `const NAME = value` | constant |
| `var name = value` | variable; on the top level each entity has its own copy, and it is saved with the game |
| `func name(a, b):` | function |
| `on event(...):` | handler of an event |
| `when condition:` | runs once, when the condition becomes true for the first time |
| `whenever condition:` | runs each time the condition changes from false to true |
| `state name:` | block of `on`, `when` and `whenever` valid only in that state |

The first `state` in the file is the starting one. A handler in a state has priority over a handler of the same name
outside the states. `when` in a state is armed again each time the state is entered.

A script starts in this order: the variables of the top level, `on start` or `on spawn`, `on enter` of the first state.

- A file added by `use` may hold only `use`, `const` and `func`.
- A `const` is computed when the script is compiled, from numbers, texts and the constants above it.
- A `var` inside a block ends with the block. Two variables valid at one place cannot have the same name.
- The arguments of `on` must be all there: `on hit(amount, source):`.

### 6.4 Statements

`var`, assignments `=` `+=` `-=` `*=` `/=` `%=`, `if` / `elif` / `else`, `while`, `for i in 1..7` (both ends included),
`for x in list`, `break`, `continue`, `return`, `pass`, function calls, and:

| Statement | Meaning |
|---|---|
| `goto name` | leaves the state: `on exit` runs, the waiting handlers of the state end, the new state starts |
| `wait 2s` | the handler sleeps, the game goes on |
| `wait until condition` | sleeps until the condition is true |
| `wait until condition, 40s` | the same, at most for the given time |

`wait` is not allowed in `on tick`, `on exit`, `on death` and in the conditions, nor in functions called from them; the
compiler checks it. `wait 0` does not wait. `wait until` does not sleep when the condition is already true, then it tries
it once per tick.

`goto` ends also the handler that ran it, nothing after it is done. It is not allowed in `on exit`.

An expression alone on a line must be a call; a line that does nothing, such as `a == 1`, is an error. `native()` may be
only in an `on` handler of a thing, not in the level script and not in a `func`.

Operators from the weakest: `or`, `and`, `not`, comparisons, `|`, `^`, `&`, `<<` `>>`, `+` `-`, `*` `/` `%`, unary `-`.
`and` and `or` do not evaluate the right side when the left one decides.

### 6.5 Grammar

INDENT and DEDENT are made from the indentation, NL is the end of a line.

```ebnf
file      = { use | const | var | func | handler | state } ;
use       = "use" TEXT NL ;
const     = "const" NAME "=" expr NL ;
var       = "var" NAME "=" expr NL ;
func      = "func" NAME "(" [ names ] ")" block ;
handler   = "on" NAME [ "(" [ names ] ")" ] block
          | ( "when" | "whenever" ) expr block ;
state     = "state" NAME ":" NL INDENT handler { handler } DEDENT ;
names     = NAME { "," NAME } ;
block     = ":" NL INDENT statement { statement } DEDENT ;
statement = var | if | while | for
          | ( "break" | "continue" | "pass" | "return" [ expr ] | "goto" NAME
            | "wait" ( expr | "until" expr [ "," expr ] )
            | expr [ ( "=" | "+=" | "-=" | "*=" | "/=" | "%=" ) expr ] ) NL ;
if        = "if" expr block { "elif" expr block } [ "else" block ] ;
while     = "while" expr block ;
for       = "for" NAME "in" expr [ ".." expr ] block ;
expr      = and { "or" and } ;
and       = not { "and" not } ;
not       = "not" not | compare ;
compare   = bitor [ ( "==" | "!=" | "<" | "<=" | ">" | ">=" ) bitor ] ;
bitor     = bitxor { "|" bitxor } ;
bitxor    = bitand { "^" bitand } ;
bitand    = shift { "&" shift } ;
shift     = sum { ( "<<" | ">>" ) sum } ;
sum       = product { ( "+" | "-" ) product } ;
product   = unary { ( "*" | "/" | "%" ) unary } ;
unary     = "-" unary | postfix ;
postfix   = atom { "." NAME | "(" [ args ] ")" | "[" expr "]" } ;
args      = expr { "," expr } ;
atom      = NUMBER | TIME | TEXT | "true" | "false" | "null" | NAME
          | "(" expr ")" | "[" [ args ] "]" ;
```

### 6.6 Events

| Event | Where | When |
|---|---|---|
| `start()` | level | after the level is made, before the first tick |
| `spawn()` | thing | the thing was created |
| `enter()`, `exit()` | state | the state starts, ends |
| `tick()` | all | every tick |
| `hit(amount, source)` | creature | it was hit; the life is taken by `native()` or by the script |
| `touch(other)` | thing | it overlaps another thing |
| `death(killer)` | creature | its life ended |
| `cast(caster, level)` | spell | the spell was cast |
| `impact(target, place)` | projectile | it hit something; `target` is `null` for the ground |
| `message(name, value)` | all | another script used `send()` |

A creature without `extends` and without `on hit` loses `amount` of its life.

### 6.7 Order, limits, errors

1. The things run one after another in the order of the engine. At its turn a script gets its waiting events in the order
   in which they came, then `when` and `whenever` in the order of the file, then `tick`, then its sleeping handlers go
   on, the oldest first. Events that come meanwhile wait for the next tick.
2. After all the things the level script runs in the same way. The objectives of the level are checked after it.
3. One run of a handler, until it ends or sleeps, may make at most 100000 loop turns and function calls together, with at
   most 64 calls inside each other. One script may have at most 256 sleeping handlers and 1024 waiting events, and may
   change its state at most 100 times in one tick. More is an error, so a script can never freeze the game.
   In the text, blocks and brackets together may be at most 32 deep and one expression may have about 100 operators.
4. An error in the text is found when the DLC is loaded, all of them at once, with the file, line and column. Such a DLC
   does not start.
5. An error during the game stops the level with a message with the file and line. The game does not crash and goes back
   to the menu.
6. A script has no access to files, network or the system.

`rand(n)` uses a generator of the scripts, separate from the game: `r = (9377 * r + 9439) mod 65536`, result
`r mod n`. It starts from the seed of the level and is saved with the game.

## 7. Functions of the game

The goal is that the scripts can control everything the engine does, through the names below. A function missing here is
added to the engine and to this chapter, together with a name for `requires`. Memory addresses and internal numbers are
never exposed, another port would not have the same.

Where a function takes `what`, it is an entity, a list, or the name of a group.

### 7.1 General

| Function | Meaning |
|---|---|
| `native()` | runs the inherited handler of the same event |
| `spawn(group)` | creates a group of the level, returns the list; `in` a region a creature gets a random place with a way out, the game kills those that can not move |
| `create(type, place)` | creates one thing, returns it or `null` |
| `remove(what)` | takes it away without death and mana |
| `kill(what)` | kills it |
| `dead(group)` | the group was created and nobody of it lives |
| `alive(group)` | how many of the group live |
| `group(name)` | list of the living things of the group |
| `all(type)` | list of the living things of the type |
| `nearest(kind, place, range)` | nearest thing: a type, a group, `"wizards"`, `"castles"`, `"creatures"` or `"enemies"` (creatures and the other wizards, not the guards of the castle of the player); `null` when there is none |
| `move_to(what, place, speed)` | one step of at most `speed` (256 is a tile) towards the place, over the ground and along the rock of a cave; false when nothing moved |
| `bolt(from, to)` | a flash of lightning between two places or things for one tick, it hurts nobody |
| `order(what, command, target)`, `order(what, "sleep")` or `order(what, "free")` | command for creatures, see 7.6 |
| `send(what, name, value)` | message to other scripts; `"level"` is the level script |
| `damage(what, amount)` | damage from `self`, in the level script from the player |
| `effect(type, place)` | only the look of `mc2:explosion` or `mc2:fire`: it hurts nobody and does not change the ground |
| `pos(x, y)` | place in tiles, on the ground |
| `marker(name)` | place named in level.json |
| `distance(a, b)` | distance of two places |
| `angle(a, b)` | direction from a to b |
| `sin(a)`, `cos(a)` | results are -65536 to 65536 |
| `rand(n)` | 0 to n - 1 |
| `min(a, b)`, `max(a, b)`, `abs(a)`, `len(list)` | arithmetic |
| `append(list, value)` | new list with the value at the end |
| `sound(name)` or `sound(name, place)` | the sound `sounds/<name>.ogg` or `.wav`, from a place it is weaker with the distance and is not heard over 32 tiles; at most 4 at a time |
| `log(value)` | line in the log of the game |

### 7.2 Things (`self` and other entities)

| Property | Meaning |
|---|---|
| `.type`, `.group`, `.name` | read only |
| `.pos`, `.yaw`, `.pitch`, `.roll` | place and direction |
| `.speed`, `.min_speed`, `.max_speed` | speed per tick |
| `.life`, `.max_life`, `.mana`, `.max_mana`, `.mana_regen` | life and mana |
| `.target`, `.owner`, `.parent`, `.leader` | other things |
| `.animation`, `.animation_done` | played animation; whether it ended |
| `.spell_level` | the level of the spell a mine was cast with, 1 to 3; the player chooses it in the menu. null for other things |
| `.picture` | which of its pictures it has, from 0: of the `pictures` of the level, or of the list in `things` |
| `.visible`, `.solid`, `.invulnerable` | switches; an invisible thing is not on the map either and lives as usual |

These work with `self`:

| Function | Meaning |
|---|---|
| `move()` | one step by `.yaw` and `.speed` with the collisions of the game; false when blocked |
| `turn_to(place, step)` | turns by at most `step` |
| `shoot(type, target)` | projectile of the game or of the DLC |
| `drop_mana()` | leaves the mana as a sphere |

Ready behaviours of the original creatures, one tick each. They return what the creature wants to do next: `"idle"`,
`"wander"`, `"attack"`, `"follow"`, `"flee"` or `"die"`.

| Function | Meaning |
|---|---|
| `behave.idle()` | stands and looks around |
| `behave.wander()` | wanders and looks for a target |
| `behave.attack(type)` | fights with the given projectile, `null` is hand to hand |
| `behave.follow()` | follows the leader |
| `behave.flee()` | runs away |

### 7.3 Player and wizards

`player` is the wizard of the player. Between his death and his return it can be `null`, so a condition asks `player != null and player.in_region("cave")`.
All other wizards have the same properties; in a network game `players` is the
list of all the human players.

| Property or function | Meaning |
|---|---|
| `player.castle`, `player.castle_level` | the castle or `null`; its level 0 to 7 |
| `player.destroy_castle()` | the castle falls down |
| `player.give_spell(spell, level)` or `player.give_spell(spell, level, cost)` | one spell; the first two go to the buttons of the mouse. `cost` is another price in mana, 0 is free, such a spell needs no castle |
| `player.take_spell(spell)` | takes one spell |
| `player.looks_at(place, range, angle)` | the place or thing is at most `range` far and `angle` from the middle of the view, and no rock or hill is between; other things than the player can look too, 1024 is all around |
| `player.give_all_spells()`, `player.take_all_spells()` | all the spells |
| `player.has_spell(spell)` | true or false |
| `player.in_region(region)` | the player is in the region |
| `player.teleport(place)` | moves the player |
| `player.controls` | false takes the control away; a wizard led by the computer stands still then and nothing hurts him |

### 7.4 Level, terrain, walls

| Function | Meaning |
|---|---|
| `level.complete()` or `level.complete(next)` | the level is won, the player flies into the `mc2:exit` (ahead without one); optionally with another next level |
| `level.fail()` | the level is lost |
| `level.time` | ticks from the start |
| `objective.set(text)`, `objective.set(text, target)` or `objective.set(text, target, show)` | new task, see 7.7 |
| `objective.done()` | no task any more |
| `campaign.get(name)`, `campaign.set(name, value)` | numbers kept between the levels, 0 at first |
| `terrain.height(place)`, `terrain.slope(place)`, `terrain.downhill(place)`, `terrain.is_water(place)` | questions |
| `terrain.raise(name, time)`, `terrain.sink(name, time)` | land from `terrain.sunk` and its walls rise or sink, the highest places are above the sea first; closed gates come up closed |
| `terrain.raise(name, time, place)` | the same, and the whole plan of the level moves so that the point `around` of the land comes to the place: all the regions, markers, groups and walls of level.json and the results of `pos()`. The land under what stands there already is made flat and lifts it |
| `terrain.set_height(region, height, time)` | changes the height |
| `terrain.paint(region, tile)` | changes the surface |
| `walls.open(name)`, `walls.close(name)` | takes a wall away, puts it back |

### 7.5 Texts, sound, picture

| Function | Meaning |
|---|---|
| `tell(line)` | puts the line of the dialog, with the dubbing, in the queue and goes on |
| `say(line)` | the same, and waits until the line ends |
| `hush()` | empties the queue |
| `music.play(name)`, `music.stop()` | music |
| `movie.play(name)` | plays a movie and waits for its end; the game stands |
| `scene.begin()`, `scene.end()` | scene played by the engine |
| `camera.look(place, target)`, `camera.move(place, target, time)`, `camera.shake(time)` | camera in a scene |
| `screen.fade(colour, time)` | fades the picture, `null` back |

`say` and `movie.play` contain `wait`, so they are not allowed in `on tick`. The queue of `tell` survives `goto`.

### 7.6 Orders for creatures

An order lasts until it is done, the creature dies, or it gets another one. Other things than creatures are left out.

| Command | Target | The creature |
|---|---|---|
| `"attack"` | thing | comes to it from any distance and attacks only it, until it is gone |
| `"go"` | place or thing | comes within 2 tiles of the place where the target was, then it is free |
| `"guard"` | place or thing | lives as usual, but comes back when it is more than 6 tiles away |
| `"follow"` | thing | stays within 3 tiles of it |
| `"flee"` | thing | runs from it until it is 24 tiles away, and again when it comes nearer |
| `"sleep"` | | stands still and does nothing until something hits it or it gets another order; a skeleton needs a second to rise first |
| `"free"` | | lives as usual again |

An order changes only where the creature goes and whom it attacks. How it attacks, how fast and through what it can not
go stays its own: a zombie only drains the mana of wizards, a goat never attacks. `null` as the target gives no order.

### 7.7 Objectives

`objective.set(text, target)` tells the player what to do. `text` is the name of a text from `texts/`. The text appears on
the screen, after the spoken lines when some wait, and the key O shows it again. A new task replaces the old one;
with the text it already has only the target moves and the text is not shown again. With `false` as `show` the text does
not appear on its own, for example when a spoken line has just said it; the key O and the target work as usual. The script alone decides when a task is over, the game only shows it.

The target blinks on the map and an arrow points to it:

| Target | What is marked |
|---|---|
| a place, or the name of a region | the place, the middle of the region; smoke rises there |
| a thing | the thing until it dies |
| the name of a group | all the living things of the group, the arrow points to the nearest one; a group goes before a region of the same name |
| nothing or `null` | nothing |

```mcs
state garden:
    on enter:
        objective.set("task_garden", "garden_gate")
    when player.in_region("garden_gate"):
        objective.set("task_bees", "bees")
    when dead("bees"):
        objective.set("task_castle", player.castle)
```

## 8. Saved games

A saved game of a DLC holds, next to the usual state of the game: ID and version of the DLC, a checksum of its scripts,
all top level variables, the states, the sleeping handlers, the generator of `rand`, the queue of texts and the values of
`campaign.set`. If the scripts were changed since, the position inside a level cannot be used and the game offers the
start of that level. The format of this data is up to each port.

## 9. Tools for authors

- `remc2 <folder or .binz>` plays a DLC, on Windows the file can be dropped on `remc2.exe` too. `--dlc <folder or .binz>`
  is the same, `--dlc-level <level>` starts in a level.
- `--check-dlc <folder or .binz>` checks all the files, prints the errors and ends.
- `--pack-dlc <folder>` checks the DLC and makes the `.binz` file.
- `--unpack-dlc <.binz>` makes the folder from the file.
- `--record_folder <folder>` records what the player does, for looking for errors: a new file for each start or load of a level,
  saved every ten seconds. `--play_file <file>` with the same DLC and level plays it back; after a change of the scripts it does not.

All are in the game itself; nothing else is installed.

## 10. Notes for remc2

- Everything runs only when a DLC is played. DLC is always enhanced, never classic. Without a DLC the code paths, the
  saves and the regression tests stay as they are.
- Compiler and virtual machine: own C++ code in the project without a new library, separate from the engine and reachable
  only through one interface, so that MC1 / HW can use it later. They are in `remc2/dlc`: `McsScript.h` (interface),
  `McsCompiler.cpp`, `McsMachine.cpp`, and `DlcApi.cpp` with the table of the events, functions and properties.
- `remc2-unit-test/dlc/McsScriptUT.cpp` tests them. It also compiles the examples of this file and compares the tables
  of the chapters 6.6 and 7 with `DlcApi.cpp`, so a new function has to be added to both.
- The data of a script thing (type, variables, state) are in a table beside the entities, by the entity index. The
  structure of the entity and the format of the original saves do not change.
- The handlers of MC2 creatures are 8 per kind (idle, wander, attack, follow, before death, death, flee, scripted) and the
  index of the handler is one byte. New kinds therefore go around that table: when the entity has a record in the DLC
  table, the script is called instead.
- The shared functions (`CreatureIdle_1BD90`, `CreatureWander_1BF90`, `CreatureFollowLeader_1C560`,
  `CreatureFlee_1C980`, ...) are the base of `behave.*`.
- The lists of creatures have 29 fixed kinds (`creatureLists_38403x`). New kinds need a list of their own that the
  spells and the AI also search.
- `.binz` of a DLC is `MC2DATZ1`, as `data.binz` of the regression tests, with `LzCompress` / `LzDecompress` of
  `lzcompress.h`. `UnpackDataFile` in `engine_support.cpp` reads it already, but it writes to the disk and trusts the
  file. A DLC comes from the internet, so its reader checks everything of appendix A and keeps the files in memory.
  It is `DlcPackage.cpp`. `DlcData.cpp` reads and checks the JSON files and compiles the scripts, `DlcGame.cpp` connects
  the DLC with the engine: the level in `LevelDecompress_533B0`, the saves in `SAVE/DLC/<save_folder>`.
- The running level is `DlcPlay.cpp` (the script, groups, texts on the screen, the saved state) and `DlcLand.cpp` (walls
  and sunk land). Czech and Polish texts need the letters of `MC2/graphics/fixed/fonts`; without them the game draws gaps.
- Done: the package, the checks, the tools, the terrain, the start and the spells of a level, the scripts of a level,
  groups, wizards, orders, objectives, the volcano, walls, sunk land, texts, dubbing (in the language of the texts), saving and loading, the map of the campaign, its movies and the
  music of the menu. Not yet: `give_spell()`, `controls` of the player, sounds, the music of the levels, films in a script, the
  camera, the next level and all of chapter 5. A script that calls what is not made
  yet goes on, the log has one warning for each such name.
- Other `.binz` files of the project have other contents (gzip for the AWE32 ROM, `MC2SEQZ4`, `MC1REGZ1`); the first
  bytes tell them apart.
- The DLC packages themselves are not in this repository, only their support and this description.
- The state of a DLC is saved to a file beside the save.
- One tick is one `UpdateEntities_57730`.

## Appendix A. The .binz file

All numbers are little endian.

| Size | Content |
|---|---|
| 8 | `MC2DATZ1` |
| 4 | number of files |
| then for each file: | |
| 1 | length of the name in bytes |
| n | name, UTF-8, `/` as the separator |
| 4 | size of the file |
| 4 | packed size |
| packed size | packed bytes |

A reader refuses the whole file when a length goes past its end, when an unpacked size differs, when a name is there
twice (upper and lower case are the same here), and when a name is empty, absolute, or contains `..`, `\` or `:`. The
unpacked files together may have at most 1 GB.

Each file is packed on its own by LZ77 with an adaptive binary range coder. This is a complete decoder in Python; all
the numbers are unsigned 32 bit.

```python
class Unpacker:
    def __init__(self, data):
        self.data, self.at, self.range, self.code = data, 0, 0xFFFFFFFF, 0
        for i in range(4):
            self.code = self.code << 8 | self.byte()

    def byte(self):                         # after the end of the data come zeros
        self.at += 1
        return self.data[self.at - 1] if self.at <= len(self.data) else 0

    def fill(self):
        while self.range < 1 << 24:
            self.range = self.range << 8 & 0xFFFFFFFF
            self.code = (self.code << 8 | self.byte()) & 0xFFFFFFFF

    def bit(self, probs, i):                # one bit with a learned probability
        bound = (self.range >> 11) * probs[i]
        if self.code < bound:
            self.range = bound
            probs[i] += 2048 - probs[i] >> 5
            result = 0
        else:
            self.code -= bound
            self.range -= bound
            probs[i] -= probs[i] >> 5
            result = 1
        self.fill()
        return result

    def tree(self, probs, bits):            # a number of some bits, the highest first
        m = 1
        for i in range(bits):
            m = m << 1 | self.bit(probs, m)
        return m - (1 << bits)

    def value(self, probs):                 # a number from 1: how many bits, then the bits after the first
        result = 1
        for i in range(self.tree(probs, 5)):
            self.range >>= 1
            one = self.code >= self.range
            if one:
                self.code -= self.range
            result = result << 1 | one
            self.fill()
        return result


def unpack(data, size):
    u, out = Unpacker(data), bytearray()
    is_match = [1024, 1024]                 # after a byte, after a match
    literal = [[1024] * 256 for i in range(256)]    # by the previous byte
    distance, length_zero, length = [1024] * 32, [1024], [1024] * 32
    after_match = 0
    while len(out) < size:
        if not u.bit(is_match, after_match):
            out.append(u.tree(literal[out[-1] if out else 0], 8))
            after_match = 0
        else:
            back = u.value(distance)
            count = 4 + (u.value(length) if u.bit(length_zero, 0) else 0)
            if back > len(out) or len(out) + count > size:
                raise ValueError("damaged file")
            for i in range(count):
                out.append(out[-back])
            after_match = 1
    return bytes(out)
```

The packer may choose the matches (at least 4 bytes) as it likes; every packer gives a file that this decoder reads.
