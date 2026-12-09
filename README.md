# Magic Carpet HD
Based off the Reverse engineering of game Magic Carpet, Magic Carpet Hidden Worlds and Magic Carpet 2 from assembler to c/c++ language by Tomas Versly <br />
Forked from Tomas Vesely's repo here: https://github.com/turican0/remc2

### find us on Discord here: https://discord.gg/GR55HCbJJ4 ###

## Current Features ##
- **Support for Anaglygh 3D, HD, 2K and even 4k**
- Modern Controls
- Easy to use **Configurator:**
<img width="312" height="470" alt="image" src="https://github.com/user-attachments/assets/b0b9e868-cebc-411d-abcd-04f31a157fe2" />


## Download the latest Beta Here (now with MSI Installer)! ##
https://github.com/thobbsinteractive/magic-carpet-2-hd/releases/latest

## Install Guide for GOG Edition or from Magic Carpet CD ##
https://github.com/thobbsinteractive/magic-carpet-2-hd/wiki/Windows-Installation-Guide

# Controls #
Controls can be redefined in the Configurator/Config.json file, however here are the defaults:
</br>
Forward = W</br>
Backwards = S</br>
Move Left = A</br>
Move Right = D</br>
Open Spell Menu = LCtrl / Mouse 4</br>
Open Map = Tab / Middle Mouse</br>
Switch to Anaglyph 3D (Red/Cyan Glasses. Colours configurable) F11

# Community links #
- **Magic Balls:** A project that uses the same engine but renders the image via the Godot engine: https://github.com/turican0/MagicBalls<br>
- **MG Carpet** A rust project, created using AI trained from multiple game sources. Runs Magic Carpet 1, HW and MC2 campaigns: https://github.com/raincz/mgcarpet/ 
- Blog from the very beginning of this project's development: https://github.com/turican0/remc2/wiki<br>
- Dosbox version for data comparison: https://github.com/turican0/dosbox-x-remc2<br>
- FAQ: https://github.com/thobbsinteractive/magic-carpet-2-hd/wiki/FAQ
- Moburma has been tirelessly working to document cut levels, level data structures and missing graphics at: https://tcrf.net/Magic_Carpet_2:_The_Netherworlds

# Build #
## Status ##

|Branch|Windows|Linux|
|------|:-----:|:---:|
|master|[![MSBuild CI](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/msbuild.yml/badge.svg?branch=master)](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/msbuild.yml)|[![Linux 64bit CI](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/linux.yml/badge.svg?branch=master)](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/linux.yml)|
|development|[![MSBuild CI](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/msbuild.yml/badge.svg?branch=development)](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/msbuild.yml)|[![Linux 64bit CI](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/linux.yml/badge.svg?branch=development)](https://github.com/thobbsinteractive/magic-carpet-2-hd/actions/workflows/linux.yml)|

## Steps to build and run this code
https://github.com/thobbsinteractive/magic-carpet-2-hd/wiki/Steps-to-build-and-run-this-code<br>
**STATUS: Code now runs and all of MC2 (in both Windows and Linux) seems to be playable. MC1 seems stable and is being regression tested. Anyone with the GOG edition or CD can download this repo, extract the Game Assets (from a legal GOG copy of the game) and run it.**

## Development Guide ##
**If you know a bit about game development or want to help out, branch away or email me here: thobbsinteractive@gmail.com**
- The Project is compiled as C++17.
- If you re-name a method include the id from the original method name as this makes it easier to track changes from the generated code.
e.g. `void sub_19CA0_sound_proc5(unsigned __int8 a1)` was renamed to `void ChangeSoundLevel_19CA0(uint8_t option)`
- Please follow the general style of the refactored code. Upper Camel Case (Pascal Case) for Class/Method names. Camel Case for variables. 'm_' for class members. `GameRenderHD.cpp` is a good example of the style.
- Where possible (if writting new code) please use the fixed width types. https://en.cppreference.com/w/cpp/types/integer
- For each commit please use the Semantic Commit Messages: https://gist.github.com/joshbuchea/6f47e86d2510bce28f8e7f42ae84c716
- Be careful with making logic changes to the code and Test, Test, Test! I recommend playing the first level all the way though. Then the first Cave level (4) and I also recomend Level 5 as you have a nice mix of AI to kill and a cutscene at level completion.
- Please build and run the remc2-regression-test project BEFORE making a pull request. This must pass and since it needs the game data cannot be placed in the Github Actions.

# ROADMAP #

## MILESTONE 1 ##
- [x] Get solution runnable from Visual Studio 2019 build, with minimum of setup. Cut down on unnecessary extra files and libraries and use nuget instead.
- [x] Refactor reverse engineered code into seperate classes where possible.

## MILESTONE 2 ##
- [x] Add resolution support
- [x] Implement Open GL render
- [X] Implement Controller Support
- [X] Implement a (platform independent) Launch menu to adjust settings in config.json before launch

## MILESTONE 3 ##
- [X] Improve sounds and music using updated original scores and directional sounds in game - In Review!
- [X] Implement a wix sharp .msi installation for new .exe to make patching the and running existing game simple and something similar for the Linux versions

## MILESTONE 4 ##
- [X] Get basic LAN/IPv4 multiplayer working again

## MILESTONE 5 ##
- [x] Get Magic Carpet 1 working using this engine. Ideally with original music and graphics.

## LONG TERM GOALS ##
- [x] Add VR support back into the game (yes it was originally supported! This game was waaay ahead of its time)<br />
- [ ] Implement online multiplayer match making

# License #
## Original Source Code is Copyright 1995 Bullfrog Productions ##

## Additonal Code is Licensed under the following MIT Licence: ##
Copyright 2026 Magic Carpet HD

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
