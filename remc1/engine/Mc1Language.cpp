#include "Mc1Language.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

#include "Mc1Files.h"
#include "Mc1Game.h"
#include "Mc1Graphics.h"
#include "Mc1Install.h"
#include "Mc1Menu.h"
#include "Mc1Shared.h"
#include "../../remc2/engine/engine_support.h"
#include "../../remc2/engine/read_config.h"
#include "../../remc2/portability/Config.h"
#include "../../remc2/portability/port_filesystem.h"
#include "../../remc2/utilities/BitmapIO.h"
#include "../../remc2/utilities/DataFileIO.h"

static std::string LanguageAsset(const std::string& name)
{
	return GetSubDirectoryPath("MC1/languages") + "/" + name;
}

static const GameLanguage* FindMc1Language(int language)
{
	for (const GameLanguage& entry : GameLanguages)
		if (entry.m_Mc1 == language)
			return &entry;
	return nullptr;
}

// ---- the setting ----

static std::string LanguageInfPath()
{
	return Mc1InstallPath() + "/language.inf";
}

// language.inf: the byte of the original (English for the languages it does not have), then the language of the port
static void WriteLanguageInf(uint8_t language)
{
	FILE* file = DataFileIO::CreateOrOpenFile(LanguageInfPath().c_str(), 0x222);
	if (!file)
		return;
	uint8_t bytes[2] = { (uint8_t)(language < Mc1OriginalLanguages ? language : 0), language };
	WriteFile_62ED0_633E0(file, bytes, language < Mc1OriginalLanguages ? 1 : 2);
	DataFileIO::Close(file);
}

bool ReadMc1Language(uint8_t* language)
{
	uint8_t bytes[2] = { 0, 0 };
	FILE* file = DataFileIO::CreateOrOpenFile(LanguageInfPath().c_str(), 0x200); // port: 0x202, only read
	const bool stored = file != nullptr;
	if (file)
	{
		DataFileIO::Read(file, bytes, 2);
		DataFileIO::Close(file);
	}
	uint8_t own = bytes[1] ? bytes[1] : bytes[0];
	if (!FindMc1Language(own))
		own = 0;
	const GameLanguage* chosen = PackedGameData() ? nullptr : FindGameLanguage(gameLanguage);
	if (chosen)
	{
		*language = (uint8_t)chosen->m_Mc1;
		if (!stored || own != *language)
			WriteLanguageInf(*language);
		return true;
	}
	if (!PackedGameData() && gameLanguage == AskGameLanguage)
	{
		*language = own; // the one selected in the book
		return false;
	}
	if (stored)
	{
		*language = own;
		SaveGameLanguage(FindMc1Language(own)->m_Code);
	}
	return stored;
}

void SaveMc1Language(uint8_t language)
{
	WriteLanguageInf(language);
	if (const GameLanguage* entry = FindMc1Language(language))
		SaveGameLanguage(entry->m_Code);
}

// ---- the codes of the letters ----

struct LetterCode
{
	uint16_t unicode;
	uint8_t code;
};

// cp437 (the texts of the game, French) and Latin-1 (German, Italian)
static const LetterCode westernCodes[] = {
	{ 0xC7, 128 }, { 0xFC, 129 }, { 0xE9, 130 }, { 0xE2, 131 }, { 0xE4, 132 }, { 0xE0, 133 }, { 0xE5, 134 }, { 0xE7, 135 },
	{ 0xEA, 136 }, { 0xEB, 137 }, { 0xE8, 138 }, { 0xEF, 139 }, { 0xEE, 140 }, { 0xEC, 141 }, { 0xC4, 142 }, { 0xC5, 143 },
	{ 0xC9, 144 }, { 0xF4, 147 }, { 0xF6, 148 }, { 0xF2, 149 }, { 0xFB, 150 }, { 0xF9, 151 }, { 0xD6, 153 }, { 0xDC, 154 },
	{ 0xE1, 160 }, { 0xED, 161 }, { 0xF3, 162 }, { 0xFA, 163 }, { 0xF1, 164 }, { 0xD1, 165 }, { 0xBF, 168 }, { 0xA1, 173 },
	{ 0xE0, 224 }, { 0xE2, 226 }, { 0xE4, 228 }, { 0xE7, 231 }, { 0xE8, 232 }, { 0xE9, 233 }, { 0xEA, 234 }, { 0xEC, 236 },
	{ 0xEE, 238 }, { 0xF2, 242 }, { 0xF4, 244 }, { 0xF6, 246 }, { 0xF9, 249 }, { 0xFB, 251 }, { 0xFC, 252 },
};

// Czech and Polish, the codes of L7.TXT and L8.TXT of MC2 (tools/makeczmc2). They go first: the e acute the fonts
// have (130) is drawn with a grave
static const LetterCode centralCodes[] = {
	{ 0x16F, 169 }, { 0x164, 170 }, { 0x165, 171 }, { 0x10D, 172 }, { 0x17D, 175 }, { 0x10C, 176 }, { 0x11A, 178 }, { 0x17E, 180 },
	{ 0x10E, 182 }, { 0x10F, 183 }, { 0x147, 184 }, { 0x16E, 186 }, { 0x148, 187 }, { 0x160, 188 }, { 0xFD, 189 }, { 0xDD, 190 },
	{ 0x159, 192 }, { 0x107, 193 }, { 0x179, 194 }, { 0x106, 195 }, { 0x15A, 196 }, { 0x15B, 197 }, { 0x141, 198 }, { 0x104, 199 },
	{ 0x105, 200 }, { 0x118, 201 }, { 0x119, 202 }, { 0x17A, 203 }, { 0x17B, 204 }, { 0x17C, 205 }, { 0x161, 206 }, { 0x158, 207 },
	{ 0x142, 208 }, { 0x11B, 209 }, { 0x143, 210 }, { 0x144, 211 }, { 0xDA, 212 }, { 0xC1, 213 }, { 0xCD, 217 }, { 0xD3, 220 }, { 0xE9, 219 },
};

static std::string EncodeText(const std::string& utf8)
{
	std::string text;
	for (size_t i = 0; i < utf8.size(); i++)
	{
		const uint8_t c = (uint8_t)utf8[i];
		if (c < 0x80)
		{
			if (c == '\\' && i + 1 < utf8.size() && utf8[i + 1] == 'n')
			{
				text += '\n';
				i++;
			}
			else
				text += (char)c;
			continue;
		}
		if ((c & 0xE0) != 0xC0 || i + 1 >= utf8.size())
			continue; // no letters over U+07FF
		const uint16_t unicode = (uint16_t)((c & 0x1F) << 6 | ((uint8_t)utf8[++i] & 0x3F));
		uint8_t code = '?';
		for (size_t j = std::size(westernCodes); j-- > 0;) // the first one of two
			if (westernCodes[j].unicode == unicode)
				code = westernCodes[j].code;
		for (const LetterCode& letter : centralCodes)
			if (letter.unicode == unicode)
				code = letter.code;
		text += (char)code;
	}
	return text;
}

// ---- the texts ----

bool ReadMc1LanguageFile(int language, std::map<std::string, std::string>& texts)
{
	const GameLanguage* entry = FindMc1Language(language);
	if (!entry)
		return false;
	FILE* file = fopen(LanguageAsset(std::string("text_") + entry->m_Code + ".txt").c_str(), "rb");
	if (!file)
		return false;
	char line[0x400];
	while (fgets(line, sizeof(line), file))
	{
		line[strcspn(line, "\r\n")] = 0;
		char* equal = strchr(line, '=');
		if (line[0] == '#' || !equal)
			continue;
		*equal = 0;
		texts[line] = EncodeText(equal + 1);
	}
	fclose(file);
	return true;
}

void LoadMc1LanguageTexts(int language)
{
	constexpr int textCount = 80;
	switch (language)
	{
	case 1:
		LoadFileGroup_40440_40780(ftextFiles_995D8_995D8);
		break;
	case 2:
		LoadFileGroup_40440_40780(gtextFiles_99630_99630);
		break;
	case 3:
		LoadFileGroup_40440_40780(itextFiles_99688_99688);
		break;
	default:
		LoadFileGroup_40440_40780(etextFiles_99580_99580);
		break;
	}
	SetTextPointers_44700_44A40((char*)textData_AE41C_AE40C, (char**)textPointers_AE238_AE228, textCount);
	std::map<std::string, std::string> texts;
	if (language < Mc1OriginalLanguages || !ReadMc1LanguageFile(language, texts))
		return;
	// the English text where one is missing
	static std::vector<std::string> translated;
	translated.assign(textCount, std::string());
	for (int i = 0; i < textCount; i++)
	{
		const auto found = texts.find(std::to_string(i));
		if (found == texts.end())
			continue;
		translated[i] = found->second;
		textPointers_AE238_AE228[i] = (uint8_t*)translated[i].data();
	}
}

// ---- the letters with accents ----

struct Glyph
{
	int width = 0;
	int height = 0;
	std::vector<int16_t> pixels; // -1 transparent

	int16_t& At(int x, int y) { return pixels[y * width + x]; }
};

static Glyph DecodeGlyph(const bitmap_pos_struct_t& sprite, bool doubled)
{
	Glyph glyph;
	glyph.width = sprite.width_4 >> (doubled ? 1 : 0);
	glyph.height = sprite.height_5 >> (doubled ? 1 : 0);
	glyph.pixels.assign(glyph.width * glyph.height, -1);
	const int8_t* source = (const int8_t*)sprite.data;
	for (int y = 0; y < glyph.height && glyph.width; y++)
	{
		int x = 0;
		while (const int8_t count = *source++)
		{
			if (count < 0)
			{
				x -= count;
				continue;
			}
			for (int i = 0; i < count; i++, x++, source++)
				if (x < glyph.width)
					glyph.At(x, y) = (uint8_t)*source;
		}
	}
	return glyph;
}

static std::vector<uint8_t> EncodeGlyph(Glyph& glyph)
{
	std::vector<uint8_t> data;
	for (int y = 0; y < glyph.height; y++)
	{
		for (int x = 0; x < glyph.width;)
		{
			const bool solid = glyph.At(x, y) >= 0;
			int count = 1;
			while (x + count < glyph.width && count < 127 && (glyph.At(x + count, y) >= 0) == solid)
				count++;
			if (solid || x + count < glyph.width)
				data.push_back((uint8_t)(solid ? count : -count));
			if (solid)
				for (int i = 0; i < count; i++)
					data.push_back((uint8_t)glyph.At(x + i, y));
			x += count;
		}
		data.push_back(0);
	}
	return data;
}

enum Accent { AccentNone, Acute, Caron, Ring, Dot, Diaeresis, Tilde, Grave, Circumflex, Ogonek, Stroke, TurnedMark };

struct Letter
{
	uint16_t unicode;
	char base;
	uint8_t accent;
};

static const Letter letters[] = {
	{ 0xE1, 'a', Acute }, { 0xE9, 'e', Acute }, { 0xED, 'i', Acute }, { 0xF3, 'o', Acute }, { 0xFA, 'u', Acute }, { 0xFD, 'y', Acute },
	{ 0xC1, 'A', Acute }, { 0xC9, 'E', Acute }, { 0xCD, 'I', Acute }, { 0xD3, 'O', Acute }, { 0xDA, 'U', Acute }, { 0xDD, 'Y', Acute },
	{ 0x107, 'c', Acute }, { 0x144, 'n', Acute }, { 0x15B, 's', Acute }, { 0x17A, 'z', Acute },
	{ 0x106, 'C', Acute }, { 0x143, 'N', Acute }, { 0x15A, 'S', Acute }, { 0x179, 'Z', Acute },
	{ 0x10D, 'c', Caron }, { 0x10F, 'd', Caron }, { 0x11B, 'e', Caron }, { 0x148, 'n', Caron }, { 0x159, 'r', Caron },
	{ 0x161, 's', Caron }, { 0x165, 't', Caron }, { 0x17E, 'z', Caron },
	{ 0x10C, 'C', Caron }, { 0x10E, 'D', Caron }, { 0x11A, 'E', Caron }, { 0x147, 'N', Caron }, { 0x158, 'R', Caron },
	{ 0x160, 'S', Caron }, { 0x164, 'T', Caron }, { 0x17D, 'Z', Caron },
	{ 0x16F, 'u', Ring }, { 0x16E, 'U', Ring }, { 0xE5, 'a', Ring }, { 0xC5, 'A', Ring }, { 0x17C, 'z', Dot }, { 0x17B, 'Z', Dot },
	{ 0x105, 'a', Ogonek }, { 0x119, 'e', Ogonek }, { 0x104, 'A', Ogonek }, { 0x118, 'E', Ogonek }, { 0xE7, 'c', Ogonek }, { 0xC7, 'C', Ogonek },
	{ 0x142, 'l', Stroke }, { 0x141, 'L', Stroke },
	{ 0xE4, 'a', Diaeresis }, { 0xEB, 'e', Diaeresis }, { 0xEF, 'i', Diaeresis }, { 0xF6, 'o', Diaeresis }, { 0xFC, 'u', Diaeresis },
	{ 0xC4, 'A', Diaeresis }, { 0xD6, 'O', Diaeresis }, { 0xDC, 'U', Diaeresis }, { 0xF1, 'n', Tilde }, { 0xD1, 'N', Tilde },
	{ 0xE0, 'a', Grave }, { 0xE8, 'e', Grave }, { 0xEC, 'i', Grave }, { 0xF2, 'o', Grave }, { 0xF9, 'u', Grave },
	{ 0xE2, 'a', Circumflex }, { 0xEA, 'e', Circumflex }, { 0xEE, 'i', Circumflex }, { 0xF4, 'o', Circumflex }, { 0xFB, 'u', Circumflex },
	{ 0xBF, '?', TurnedMark }, { 0xA1, '!', TurnedMark },
};

struct FontStyle
{
	int firstCode;   // the code of the glyph 1 of the index
	int16_t color;   // of the accents
	int16_t outline; // -1 none
	const char* accents[Circumflex + 1]; // the rows from the top, divided by /; # the color, a - c the shades from 54h
};

static const FontStyle fontStyles[] = {
	{ 0, 1, -1, { "", "..#", "#.#", "###", ".#.", "#.#", "##.", "#..", ".#." } },
	{ 0x20, 1, 2, { "", "..#", "#.#", "###", ".#.", "#.#", "##.", "#..", ".#." } },
	{ 0x20, 1, 2, { "", ".##/##.", "#..#/.##.", ".#./#.#/.#.", "##", "##.##", ".#.#/#.#.", "##./.##", ".##./#..#" } },
	{ 0x20, 0x55, 0x1F, { "", ".ad/db.", "a..a/.dd.", ".a./d.d/.b.", "ad/db", "ad.ad/db.db", ".ad.a/d.db.", "da./.bd", ".ad./d..b" } },
};

static Glyph MakeLetter(Glyph glyph, const Letter& letter, const FontStyle& style)
{
	const int width = glyph.width;
	const int height = glyph.height;
	const bool smallFont = height <= 8;
	const auto solid = [&](int x, int y) { return glyph.At(x, y) >= 0 && glyph.At(x, y) != style.outline; };
	const auto solidRow = [&](int y) {
		for (int x = 0; x < glyph.width; x++)
			if (solid(x, y))
				return true;
		return false;
	};
	const auto clearRow = [&](int y) { std::fill_n(glyph.pixels.begin() + y * glyph.width, glyph.width, (int16_t)-1); };
	int top = 0;
	while (top < height && !solidRow(top))
		top++;
	int bottom = height - 1;
	while (bottom > top && !solidRow(bottom))
		bottom--;
	if (top >= height)
		return glyph;

	if (letter.accent == TurnedMark)
	{
		// the rows turned with the outline around
		const int edge = style.outline >= 0 ? 1 : 0;
		const int first = (std::max)(0, top - edge);
		const int last = (std::min)(height - 1, bottom + edge);
		Glyph turned = glyph;
		for (int y = first; y <= last; y++)
			for (int x = 0; x < width; x++)
				turned.At(x, y) = glyph.At(letter.base == '?' ? width - 1 - x : x, first + last - y);
		return turned;
	}

	struct Point { int x, y; int16_t color; };
	std::vector<Point> points;
	const auto edgeOfRow = [&](int y, bool last) {
		int found = 0;
		for (int x = 0; x < glyph.width; x++)
			if (solid(x, y))
			{
				found = x;
				if (!last)
					break;
			}
		return found;
	};
	if (letter.accent == Ogonek)
	{
		const int x = edgeOfRow(bottom, true);
		points.push_back({ x, bottom + 1, style.color });
		if (!smallFont)
			points.push_back({ x + 1, bottom + 2, style.color });
		if (height >= 20)
		{
			points.push_back({ x - 1, bottom + 1, style.color });
			points.push_back({ x, bottom + 2, style.color });
		}
	}
	else if (letter.accent == Stroke)
	{
		const int middle = (top + bottom) / 2;
		const int x = edgeOfRow(middle, false);
		if (smallFont)
			points.push_back({ x + 1, middle, style.color });
		else
			points = { { x - 1, middle + 1, style.color }, { x + 1, middle, style.color }, { x + 2, middle - 1, style.color } };
	}
	else if (letter.accent == Caron && (letter.base == 'd' || letter.base == 't') && !smallFont)
	{
		// an apostrophe on the right, the letter 2 wider
		Glyph wide;
		wide.width = width + 2;
		wide.height = height;
		wide.pixels.assign(wide.width * height, -1);
		for (int y = 0; y < height; y++)
			for (int x = 0; x < width; x++)
				wide.At(x, y) = glyph.At(x, y);
		glyph = wide;
		points = { { width, top, style.color }, { width, top + 1, style.color }, { width - 1, top + 2, style.color } };
	}
	else
	{
		std::vector<std::string> rows(1);
		for (const char* c = style.accents[letter.accent]; *c; c++)
			if (*c == '/')
				rows.emplace_back();
			else
				rows.back() += *c;
		if (letter.base == 'i' && !smallFont)
		{
			// the accent in place of the dot
			int y = top;
			while (y < height && solidRow(y))
				clearRow(y++);
			while (y < height && !solidRow(y))
				clearRow(y++);
			if (y >= height)
				return glyph;
			top = y;
			if (style.outline >= 0)
				for (int x = 0; x < width; x++)
					if (solid(x, top))
						glyph.At(x, top - 1) = style.outline;
		}
		// no room over a tall letter: its rows that repeat the most dropped
		const int need = (int)rows.size() + (smallFont ? 0 : 1) + (style.outline >= 0 ? 1 : 0);
		for (; top < need && bottom - top > 2; top++)
		{
			int best = top + 1;
			int bestScore = 1 << 30;
			for (int y = top + 1; y < bottom; y++)
			{
				int score = abs(2 * y - top - bottom);
				for (int x = 0; x < width; x++)
					score += glyph.At(x, y) != glyph.At(x, y + 1) ? 200 : 0;
				if (score < bestScore)
				{
					bestScore = score;
					best = y;
				}
			}
			for (int y = best; y > 0; y--)
				for (int x = 0; x < width; x++)
					glyph.At(x, y) = glyph.At(x, y - 1);
			clearRow(0);
		}
		// over the middle of the top of the letter
		int left = width, right = 0;
		for (int y = top; y < (std::min)(height, smallFont ? height : top + 3); y++)
			if (solidRow(y))
			{
				left = (std::min)(left, edgeOfRow(y, false));
				right = (std::max)(right, edgeOfRow(y, true));
			}
		const int edge = style.outline >= 0 ? 1 : 0;
		const int accentWidth = (int)rows[0].size();
		const int x0 = (std::max)(edge, (std::min)(width - accentWidth - edge, (left + right + 2 - accentWidth) / 2));
		const int y0 = (std::max)(0, top - (int)rows.size() - (smallFont ? 0 : 1));
		for (int y = 0; y < (int)rows.size(); y++)
			for (int x = 0; x < accentWidth; x++)
				if (rows[y][x] != '.')
					points.push_back({ x0 + x, y0 + y, rows[y][x] == '#' ? style.color : (int16_t)(0x54 + rows[y][x] - 'a') });
	}
	const auto inside = [&](int x, int y) { return x >= 0 && x < glyph.width && y >= 0 && y < height; };
	if (style.outline >= 0)
		for (const Point& point : points)
			for (const auto& step : { std::pair<int, int>{ -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } })
				if (inside(point.x, point.y) && inside(point.x + step.first, point.y + step.second)
					&& glyph.At(point.x + step.first, point.y + step.second) < 0)
					glyph.At(point.x + step.first, point.y + step.second) = style.outline;
	for (const Point& point : points)
		if (inside(point.x, point.y))
			glyph.At(point.x, point.y) = point.color;
	return glyph;
}

void AddLanguageGlyphs(bitmap_pos_struct_t* index, const uint8_t* tabStart, const uint8_t* tabEnd, Mc1FontKind kind, bool doubled)
{
	if (!index || PackedGameData()) // the regression tests: the fonts of the original
		return;
	const FontStyle& style = fontStyles[(int)kind];
	const int count = (int)((tabEnd - tabStart) / sizeof(bitmap_pos_struct2_t));
	// the fonts of the screens have the e acute (130) and the e grave (138) swapped, the French texts not
	if (kind != Mc1FontKind::Font1 && 138 - style.firstCode + 1 < count)
		std::swap(index[130 - style.firstCode + 1], index[138 - style.firstCode + 1]);
	// made once: the indexes of the fonts keep pointers to them
	struct MadeGlyph
	{
		int code;
		int width, height;
		std::vector<uint8_t> data;
	};
	static std::vector<MadeGlyph> made[std::size(fontStyles)];
	std::vector<MadeGlyph>& glyphs = made[(int)kind];
	if (glyphs.empty())
	{
		const auto add = [&](const LetterCode& letterCode, bool onlyEmpty) {
			const int place = letterCode.code - style.firstCode + 1;
			for (const Letter& letter : letters)
			{
				const int base = letter.base - style.firstCode + 1;
				if (letter.unicode != letterCode.unicode || place >= count || base >= count)
					continue;
				if (onlyEmpty)
				{
					// the letters the font has stay
					const Glyph old = DecodeGlyph(index[place], doubled);
					if (std::any_of(old.pixels.begin(), old.pixels.end(), [](int16_t pixel) { return pixel >= 0; }))
						continue;
				}
				Glyph glyph = MakeLetter(DecodeGlyph(index[base], doubled), letter, style);
				glyphs.push_back({ letterCode.code, glyph.width, glyph.height, EncodeGlyph(glyph) });
			}
		};
		for (const LetterCode& letterCode : westernCodes)
			add(letterCode, true);
		for (const LetterCode& letterCode : centralCodes)
			add(letterCode, false);
	}
	for (MadeGlyph& glyph : glyphs)
	{
		bitmap_pos_struct_t& sprite = index[glyph.code - style.firstCode + 1];
		sprite.data = glyph.data.data();
		sprite.width_4 = (uint8_t)(glyph.width << (doubled ? 1 : 0));
		sprite.height_5 = (uint8_t)(glyph.height << (doubled ? 1 : 0));
	}
}

// ---- the book ----

struct FlagPlace
{
	int x, y, width, height; // of the frame of langspr.dat
};

static const FlagPlace flagPlaces[LanguagesPerPage] = {
	{ 61, 45, 73, 34 }, { 61, 95, 73, 34 }, { 179, 45, 66, 33 }, { 179, 95, 66, 33 },
};

constexpr int BookWidth = 320;
constexpr int BookHeight = 200;
constexpr int BookmarkWidth = 23;
constexpr int BookmarkHeight = 27;
constexpr int BookmarkX = 280; // both over the one of the game (OK, 121)
constexpr int NextBookmarkY = 88;
constexpr int PreviousBookmarkY = 55;
constexpr int BookmarkShadowX = 3; // the pictures have the shadow around
constexpr int BookmarkShadowY = 4;

static std::vector<std::vector<uint8_t>> languagePages;

int LanguagePageCount()
{
	return (int)((std::size(GameLanguages) + LanguagesPerPage - 1) / LanguagesPerPage);
}

static uint8_t NearestColor(const uint8_t* palette, float red, float green, float blue)
{
	const auto component = [](float value) { return (uint8_t)(std::max)(0.0f, (std::min)(63.0f, value + 0.5f)); };
	return FindNearestColor_5CC70_5D180(palette, component(red), component(green), component(blue));
}

// a picture of the folder of the languages over the page
static void DrawPicture(std::vector<uint8_t>& page, const uint8_t* palette, const std::string& name, int left, int top)
{
	RGBAImage image;
	if (!BitmapIO::ReadImagePNG(LanguageAsset(name).c_str(), image))
		return;
	for (int y = 0; y < image.height && top + y < BookHeight; y++)
		for (int x = 0; x < image.width && left + x < BookWidth; x++)
		{
			const uint8_t* pixel = &image.pixels[4 * (y * image.width + x)];
			const float alpha = image.hasAlpha ? pixel[3] / 255.0f : 1.0f;
			if (alpha <= 0)
				continue;
			uint8_t& dest = page[(top + y) * BookWidth + left + x];
			const uint8_t* under = &palette[dest * 3];
			float color[3];
			for (int i = 0; i < 3; i++)
				color[i] = pixel[i] * 63 / 255.0f * alpha + under[i] * (1 - alpha);
			dest = NearestColor(palette, color[0], color[1], color[2]);
		}
}

// the paper over a flag of the first page: from the rows over it to the rows under it, dithered
static void ClearFlag(std::vector<uint8_t>& page, const uint8_t* screen, const uint8_t* palette, const FlagPlace& place)
{
	static const uint8_t bayer[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
	constexpr int rows = 3;
	const int bottom = place.y + place.height;
	for (int x = place.x - 1; x <= place.x + place.width; x++)
	{
		float over[3] = {}, under[3] = {};
		for (int row = 0; row < rows; row++)
			for (int dx = -1; dx <= 1; dx++)
				for (int i = 0; i < 3; i++)
				{
					over[i] += palette[screen[(place.y - 1 - row) * BookWidth + x + dx] * 3 + i] / (rows * 3.0f);
					under[i] += palette[screen[(bottom + row) * BookWidth + x + dx] * 3 + i] / (rows * 3.0f);
				}
		for (int y = place.y; y < bottom; y++)
		{
			const float t = (y - place.y + 1) / (place.height + 1.0f);
			const float dither = (bayer[y & 3][x & 3] - 7.5f) * 0.2f;
			page[y * BookWidth + x] = NearestColor(palette, over[0] * (1 - t) + under[0] * t + dither,
				over[1] * (1 - t) + under[1] * t + dither, over[2] * (1 - t) + under[2] * t + dither);
		}
	}
}

void BuildLanguagePages()
{
	const uint8_t* screen = backScreen_AE3FC_AE3EC;
	const uint8_t* palette = menuPalette_12CB9C_12CB8C;
	const int count = LanguagePageCount();
	languagePages.assign(count, std::vector<uint8_t>(screen, screen + BookWidth * BookHeight));
	for (int page = 0; page < count; page++)
	{
		if (page)
			for (int i = 0; i < LanguagesPerPage; i++)
			{
				ClearFlag(languagePages[page], screen, palette, flagPlaces[i]);
				if (const GameLanguage* language = FindMc1Language(page * LanguagesPerPage + i))
					DrawPicture(languagePages[page], palette, std::string("flag_") + language->m_Code + ".png", flagPlaces[i].x, flagPlaces[i].y);
			}
		if (page + 1 < count)
			DrawPicture(languagePages[page], palette, "bookmark_next.png", BookmarkX - BookmarkShadowX, NextBookmarkY - BookmarkShadowY);
		if (page)
			DrawPicture(languagePages[page], palette, "bookmark_previous.png", BookmarkX - BookmarkShadowX, PreviousBookmarkY - BookmarkShadowY);
	}
}

void ShowLanguagePage(int page)
{
	memcpy(backScreen_AE3FC_AE3EC, languagePages[page].data(), languagePages[page].size());
}

int LanguageBookmarkAt(int page, int16_t x, int16_t y)
{
	if (x < BookmarkX || x >= BookmarkX + BookmarkWidth)
		return 0;
	if (page + 1 < LanguagePageCount() && y >= NextBookmarkY && y < NextBookmarkY + BookmarkHeight)
		return 1;
	if (page && y >= PreviousBookmarkY && y < PreviousBookmarkY + BookmarkHeight)
		return -1;
	return 0;
}
