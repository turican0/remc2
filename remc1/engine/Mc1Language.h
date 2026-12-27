#pragma once

#include <cstdint>
#include <map>
#include <string>

#include "../../remc2/portability/bitmap_pos_struct.h"

// port: the languages the original does not have (Spanish, Swedish, Czech, Polish; Config.h GameLanguages): the texts
// enhancedassets/MC1/languages/text_<code>.txt, the letters with accents made of the letters of the fonts of the game,
// the further pages of the language book and the flag in the main menu

constexpr int Mc1OriginalLanguages = 4; // English, French, German, Italian

// the book of SelectLanguage_4F3F0_4F730: 4 flags a page, the first page as in the original
constexpr int LanguagesPerPage = 4;
int LanguagePageCount();
// the pages made of the screen of the game (backScreen_AE3FC_AE3EC, menuPalette_12CB9C_12CB8C)
void BuildLanguagePages();
// the page into backScreen_AE3FC_AE3EC
void ShowLanguagePage(int page);
// the bookmark under the mouse (320x200): 1 the next page, -1 the previous one, 0 none
int LanguageBookmarkAt(int page, int16_t x, int16_t y);

// the language set for all the games (config.json) or by language.inf; false: not chosen yet
bool ReadMc1Language(uint8_t* language);
// chosen in the book: into language.inf and for all the games
void SaveMc1Language(uint8_t language);

// text_<code>.txt of a language the original does not have, in the codes of the fonts; false when it is missing
bool ReadMc1LanguageFile(int language, std::map<std::string, std::string>& texts);
// the 80 texts of the language into textPointers_AE238_AE228
void LoadMc1LanguageTexts(int language);

enum class Mc1FontKind { Font1, SFont0, SFont1, SFont2 };
// the letters with accents into the index of a font (firstCode: the code of the glyph 1 of the index)
void AddLanguageGlyphs(bitmap_pos_struct_t* index, const uint8_t* tabStart, const uint8_t* tabEnd, Mc1FontKind kind, bool doubled);
