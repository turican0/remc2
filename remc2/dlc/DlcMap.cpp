#include "DlcMap.h"

#include <algorithm>
#include <climits>
#include <cstring>
#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

#include "DlcPlay.h"
#include "../engine/Basic.h"
#include "../engine/Graphics.h"
#include "../engine/MenusAndIntros.h"
#include "../engine/PlayerInput.h"
#include "../engine/Sound.h"
#include "../engine/Type_MapScreenPortals_E17CC.h"
#include "../engine/Type_SecretMapScreenPortals_E2970.h"
#include "../engine/engine_support.h"
#include "../engine/read_config.h"
#include "../lib/stb_image.h"
#include "../portability/port_outputs.h"
#include "../portability/port_sdl_sound.h"
#include "../portability/port_sdl_vga_mouse.h"

namespace
{
	constexpr int viewWidth = 640, viewHeight = 480;
	constexpr int signWidth = 54, signHeight = 48; // sprites 33 to 43 and 70 to 83

	const DlcData* mapDlc = nullptr; // only while the map is open
	DlcProgress* mapProgress = nullptr;
	std::vector<int> portalLevels;
	std::vector<uint8_t> frame, frameSolid;

	// The colour of the palette, all have 0 to 63.
	int Nearest(const TColor* palette, int red, int green, int blue)
	{
		int best = INT_MAX, index = 0;
		for (int i = 0; i < 256; i++)
		{
			const int r = palette[i].red - red, g = palette[i].green - green, b = palette[i].blue - blue;
			const int distance = 3 * r * r + 4 * g * g + 2 * b * b;
			if (distance < best)
			{
				best = distance;
				index = i;
			}
		}
		return index;
	}

	// To the palette of the screen with the two directional error diffusion of tools/convertpal (--colors all --transparent none).
	void Diffuse(const uint8_t* rgba, int width, int height, uint8_t* to, std::vector<uint8_t>* solid)
	{
		int palette[256][3];
		for (int i = 0; i < 256; i++)
		{
			palette[i][0] = 4 * menuState_17DE38.palette_17DE38x[i].red;
			palette[i][1] = 4 * menuState_17DE38.palette_17DE38x[i].green;
			palette[i][2] = 4 * menuState_17DE38.palette_17DE38x[i].blue;
		}
		if (solid)
			solid->assign((size_t)width * height, 0);
		const size_t most = (size_t)(std::max)(width, height) + 1;
		std::vector<float> rowError[3], columnError[3];
		for (int c = 0; c < 3; c++)
		{
			rowError[c].assign(most, 0);
			columnError[c].assign(most, 0);
		}
		for (int y = 0; y < height; y++)
			for (int step = 0; step < width; step++)
			{
				const int x = y % 2 == 0 ? step : width - 1 - step;
				const size_t at = (size_t)y * width + x;
				const bool clear = solid && rgba[4 * at + 3] < 128;
				int wanted[3];
				for (int c = 0; c < 3; c++)
				{
					rowError[c][y] = std::clamp(rowError[c][y], -40.f, 40.f);
					rowError[c][x] = std::clamp(rowError[c][x], -80.f, 80.f); // the row buffer, as the tool
					if (clear)
						rowError[c][y] = columnError[c][x] = 0;
					const int error = (int)(0.5f * (rowError[c][y] + columnError[c][x]));
					rowError[c][y] -= 0.5f * error;
					columnError[c][x] -= 0.5f * error;
					wanted[c] = rgba[4 * at + c] - error;
				}
				if (clear)
					continue;
				int best = INT_MAX, index = 0;
				for (int i = 0; i < 256; i++)
				{
					const int distance = std::abs(wanted[0] - palette[i][0]) + std::abs(wanted[1] - palette[i][1]) + std::abs(wanted[2] - palette[i][2]);
					if (distance < best)
					{
						best = distance;
						index = i;
					}
				}
				to[at] = (uint8_t)index;
				if (solid)
					(*solid)[at] = 1;
				for (int c = 0; c < 3; c++)
				{
					const float error = (palette[index][c] - rgba[4 * at + c]) * 0.5f;
					rowError[c][y] += error;
					columnError[c][x] += error;
				}
			}
	}

	// A picture in the colours of the palette stays as it is.
	bool LoadPicture(const std::string& name, int width, int height, uint8_t* to, std::vector<uint8_t>* solid = nullptr)
	{
		std::vector<uint8_t> file;
		int fileWidth = 0, fileHeight = 0, channels = 0;
		uint8_t* data = mapDlc->package.Read(name, file) ? stbi_load_from_memory(file.data(), (int)file.size(), &fileWidth, &fileHeight, &channels, 4) : nullptr;
		const bool good = data && fileWidth == width && fileHeight == height;
		if (good)
			Diffuse(data, width, height, to, solid);
		else
			Logger->error("DLC: {} could not be read", name);
		stbi_image_free(data);
		return good;
	}

	constexpr int movieWidth = 320, movieHeight = 200;
	std::string introName, introMovie;
	const DlcData* introDlc = nullptr;
	std::vector<uint8_t> introLogo; // red, green, blue, alpha; may be empty
	int introLogoWidth = 0, introLogoHeight = 0;
	bool titleOpen = false;
	std::vector<uint8_t> underTitle; // the next frame of the movie holds only the changes

	void DrawLogo(uint8_t* picture, const TColor* palette, int middle, float light)
	{
		const int left = (movieWidth - introLogoWidth) / 2, top = (std::min)(middle - introLogoHeight / 2, movieHeight - introLogoHeight);
		for (int y = 0; y < introLogoHeight; y++)
			for (int x = 0; x < introLogoWidth; x++)
			{
				const uint8_t* from = &introLogo[4 * ((size_t)y * introLogoWidth + x)];
				if (from[3] < 8)
					continue;
				uint8_t& to = picture[(top + y) * movieWidth + left + x];
				const float part = light * from[3] / 255;
				const auto mix = [part](int over, int under) { return (int)(part * over / 4 + (1 - part) * under + .5f); };
				to = (uint8_t)Nearest(palette, mix(from[0], palette[to].red), mix(from[1], palette[to].green), mix(from[2], palette[to].blue));
			}
	}

	// The name in the letters of the intro, twice as large when there is place, with a black edge.
	void DrawName(uint8_t* picture, int pictureWidth, int pictureHeight, const TColor* palette, int top, const int (&from)[3], const int (&to)[3], float light)
	{
		const int doubled = videoMode_180660 & 1 ? 2 : 1; // by 279709
		int width = 0, height = 0;
		for (const unsigned char letter : introName)
		{
			width += fontSprites_17DEC0[letter].width_4 / doubled;
			height = (std::max)(height, fontSprites_17DEC0[letter].height_5 / doubled);
		}
		if (!width || !height)
			return;
		const int scale = 2 * width + 4 <= pictureWidth ? 2 : 1;
		std::vector<uint8_t> ink((size_t)pictureWidth * height, 0);
		int left = 0;
		for (const unsigned char letter : introName)
		{
			const bitmap_pos_struct_t& sprite = fontSprites_17DEC0[letter];
			const uint8_t* data = sprite.data;
			for (int y = 0; data && y < sprite.height_5 / doubled; y++)
				for (int x = left; *data || (data++, false);)
				{
					const int count = (int8_t)*data++;
					if (count < 0)
						x -= count;
					else
						for (int i = 0; i < count; i++, x++, data++)
							if (x < pictureWidth)
								ink[(size_t)y * pictureWidth + x] = 1;
				}
			left += sprite.width_4 / doubled;
		}
		const int start = (std::max)(0, (pictureWidth - scale * width) / 2);
		const uint8_t black = (uint8_t)Nearest(palette, 0, 0, 0);
		for (int pass = 0; pass < 2; pass++)
			for (int y = 0; y < scale * height; y++)
			{
				int colour[3];
				for (int i = 0; i < 3; i++)
					colour[i] = (int)(light * (from[i] + (to[i] - from[i]) * y / (scale * height)));
				const uint8_t index = (uint8_t)Nearest(palette, colour[0], colour[1], colour[2]);
				for (int x = 0; x < scale * width && x / scale < pictureWidth; x++)
				{
					if (!ink[(size_t)(y / scale) * pictureWidth + x / scale])
						continue;
					for (int dy = pass ? 0 : -1; dy <= (pass ? 0 : 1); dy++)
						for (int dx = pass ? 0 : -1; dx <= (pass ? 0 : 1); dx++)
							if (const int px = start + x + dx, py = top + y + dy; px >= 0 && px < pictureWidth && py >= 0 && py < pictureHeight)
								picture[py * pictureWidth + px] = pass ? index : black;
				}
			}
	}

	void LoadName(const DlcData& dlc)
	{
		introName = DlcGameLetters("DLC " + dlc.Text(dlc.title, gameLanguage));
		introLogo.clear();
		std::vector<uint8_t> file;
		int channels = 0;
		if (uint8_t* data = !dlc.logo.empty() && dlc.package.Read(dlc.logo, file) ? stbi_load_from_memory(file.data(), (int)file.size(), &introLogoWidth, &introLogoHeight, &channels, 4) : nullptr)
		{
			if (introLogoWidth <= DlcLogoWidth && introLogoHeight <= DlcLogoHeight)
				introLogo.assign(data, data + (size_t)4 * introLogoWidth * introLogoHeight);
			stbi_image_free(data);
		}
	}

	void SetMovieMode() // 320 x 200
	{
		MouseReset_54600();
		memset((void*)*xadatapald0dat2.colorPalette_var28, 0, 768);
		ClearGraphicsBuffer_72883((void*)pdwScreenBuffer_351628, 640, 480, 0);
		VgaPaletteInstall_41A90((TColor*)*xadatapald0dat2.colorPalette_var28);
		videoMode_180660 = 1;
		VgaSetVideoMode320x200AndPalette_90D6E((TColor*)*xadatapald0dat2.colorPalette_var28);
		InstallMouse_8CEDF();
		SetCursor_8CD27((*filearray_2aa18c[filearrayindex_POINTERSDATTAB].posistruct)[0]);
	}

	void ForgetKeys() // the key that skipped the movie would leave the map
	{
		VGA_cleanKeyBuffer();
		LastPressedKey_1806E4 = 0;
		GetMouseAndKeyboardEvents_7A060();
		menuState_17DE38.keyScancode_17DF10 = 0;
		menuState_17DE38.mouseButtons_17DEEE = 0;
	}

	void AddPortal(int level, bool done)
	{
		if (level < 0 || !mapDlc->levels[level].hasPlace || portalLevels.size() >= std::size(mapScreenPortals_E17CC) - 1)
			return;
		const DlcPoint& place = mapDlc->levels[level].place;
		Type_MapScreenPortals_E17CC& portal = mapScreenPortals_E17CC[portalLevels.size()];
		portal.viewPortPosX_4 = (int16_t)std::clamp(place.x - viewWidth / 2, 1, viewWidth - 2); // 0 ends the list
		portal.viewPortPosY_6 = (int16_t)std::clamp(place.y - viewHeight / 2, 0, viewHeight - 2);
		portal.sizeX_8 = 40;
		portal.sizeY_10 = 40;
		portal.portalPosX_12 = (int16_t)(place.x - signWidth / 2);
		portal.portalPosY_14 = (int16_t)(place.y - signHeight / 2);
		portal.spriteIndex_16 = done ? 37 : 70;
		portal.activated_18 = done ? 1 : 2;
		if (const auto scores = mapProgress->scores.find(mapDlc->levels[level].name); done && scores != mapProgress->scores.end())
			std::copy(scores->second.begin(), scores->second.end(), levelScores_17DBC8 + 5 * portalLevels.size());
		portalLevels.push_back(level);
	}

	// The done levels in the order of campaign.json and the open one.
	void SetPortals()
	{
		portalLevels.clear();
		memset(mapScreenPortals_E17CC, 0, sizeof(mapScreenPortals_E17CC));
		memset(secretMapScreenPortals_E2970, 0, sizeof(secretMapScreenPortals_E2970));
		memset(levelScores_17DBC8, 0, sizeof(levelScores_17DBC8));
		for (int i = 0; i < (int)mapDlc->levels.size(); i++)
			if (i != mapProgress->open && mapProgress->done.count(mapDlc->levels[i].name))
				AddPortal(i, true);
		AddPortal(mapProgress->open, false);
	}

	int FindPortal(int level)
	{
		for (int i = 0; i < (int)portalLevels.size(); i++)
			if (portalLevels[i] == level)
				return i;
		return -1;
	}

	int LastDonePortal()
	{
		int last = 0;
		for (int i = 0; i < (int)portalLevels.size(); i++)
			if (mapScreenPortals_E17CC[i].activated_18 == 1)
				last = i;
		return last;
	}
}

// ---- progress ----

void DlcProgress::Save(const DlcData& dlc, const std::string& file) const
{
	nlohmann::json json;
	json["done"] = done;
	json["next"] = open < 0 ? std::string() : dlc.levels[open].name;
	json["values"] = values;
	json["scores"] = scores;
	std::ofstream out(std::filesystem::path(file), std::ios::binary);
	out << json.dump(2) << "\n";
	if (!out)
		Logger->error("DLC: the campaign could not be saved to {}", file);
}

bool DlcProgress::Load(const DlcData& dlc, const std::string& file)
{
	std::ifstream in(std::filesystem::path(file), std::ios::binary);
	if (!in)
		return false;
	try
	{
		const nlohmann::json json = nlohmann::json::parse(in);
		DlcProgress read;
		for (const std::string& name : json.at("done").get<std::set<std::string>>())
			if (dlc.FindLevel(name) >= 0)
				read.done.insert(name);
		read.open = dlc.FindLevel(json.at("next").get<std::string>());
		read.values = json.at("values").get<std::map<std::string, int>>();
		if (json.contains("scores"))
			read.scores = json.at("scores").get<std::map<std::string, std::array<uint32_t, 5>>>();
		for (const std::string& name : read.done) // the DLC has got another level since then
			if (read.open < 0)
				if (const int next = dlc.FindLevel(dlc.levels[dlc.FindLevel(name)].next); next >= 0 && !read.done.count(dlc.levels[next].name))
					read.open = next;
		*this = std::move(read);
		return true;
	}
	catch (const std::exception& e)
	{
		Logger->error("DLC: {}: {}", file, e.what());
		return false;
	}
}

// ---- places of the original screen ----

bool DlcMapOpen() { return mapDlc != nullptr; }

void DlcMapPicture()
{
	LoadPicture(mapDlc->mapPicture, DlcMapWidth, DlcMapHeight, menuState_17DE38.gameWorldMap_17DE64);
	frame.assign((size_t)DlcFrameWidth * DlcFrameHeight, 0);
	if (mapDlc->mapFrame.empty() || !LoadPicture(mapDlc->mapFrame, DlcFrameWidth, DlcFrameHeight, frame.data(), &frameSolid))
		frame.clear();
}

bool DlcMapFrame()
{
	if (frame.empty())
		return false;
	for (size_t i = 0; i < frame.size(); i++)
		if (frameSolid[i])
			pdwScreenBuffer_351628[i] = frame[i];
	return true;
}

void DlcMapNew()
{
	*mapProgress = DlcProgress();
	mapProgress->open = mapDlc->startLevel;
	SetPortals();
}

std::string DlcMapSlot(int slot) { return SaveDirectory() + "/SAVE" + std::to_string(slot) + ".GAM"; }
std::string DlcMapSlotProgress(int slot) { return SaveDirectory() + "/SAVE" + std::to_string(slot) + ".json"; }

void DlcMapSaved(int slot) { mapProgress->Save(*mapDlc, DlcMapSlotProgress(slot)); }

void DlcMapLoaded(int slot)
{
	mapProgress->Load(*mapDlc, DlcMapSlotProgress(slot));
	SetPortals();
	gameState_D41A4.levelnumber_43w = (uint16_t)LastDonePortal();
}

std::string DlcMapTitle(int portal)
{
	return portal < 0 || portal >= (int)portalLevels.size() ? std::string() : DlcGameLetters(mapDlc->Text(mapDlc->levels[portalLevels[portal]].title, gameLanguage));
}

std::string DlcMapDescription(int portal)
{
	if (portal < 0 || portal >= (int)portalLevels.size())
		return std::string();
	const std::string& text = mapDlc->levels[portalLevels[portal]].description;
	return text.empty() ? DlcMapTitle(portal) : DlcGameLetters(mapDlc->Text(text, gameLanguage));
}

static bool musicDown = false; // under the description

void DlcMapSpeak(int portal)
{
	if (portal < 0 || portal >= (int)portalLevels.size() || mapDlc->levels[portalLevels[portal]].description.empty())
		return;
	if (!DlcSpeak(*mapDlc, mapDlc->levels[portalLevels[portal]].description))
		return;
	musicDown = true;
	SetMusicVolume_8E410(gameState_D41A4.musicVolume_8 / 3); // as 59A50
}

void DlcMapSpoken(bool stop)
{
	if (!musicDown || (!stop && IsCdTrackPlaying()))
		return;
	EndPlayingCdTrackSegment();
	musicDown = false;
	SetMusicVolume_8E410(gameState_D41A4.musicVolume_8);
}

// ---- screens ----

static const DlcData* movieDlc = nullptr; // only while an own movie plays
static const DlcOwnMovie* ownMovie = nullptr;
static std::vector<std::string> movieTexts; // in the letters of the game
static int movieSpeech = 0; // the sample
static double movieMusicLevel = 1;
static std::chrono::steady_clock::time_point movieMusicTime;

// A file of the movie, gone when it is closed.
static FILE* OpenMovieFile(const std::string& name)
{
	std::vector<uint8_t> data;
	if (!movieDlc->package.Read(name, data))
		return nullptr;
#ifdef _WIN32
	wchar_t* path = _wtempnam(nullptr, L"remc2"); // tmpfile needs the rights to C:\ in older systems
	FILE* file = path ? _wfopen(path, L"w+bTD") : nullptr;
	free(path);
#else
	FILE* file = tmpfile();
#endif
	if (file && fwrite(data.data(), 1, data.size(), file) == data.size() && fseek(file, 0, SEEK_SET) == 0)
		return file;
	Logger->error("DLC: {} could not be written to the folder of temporary files", name);
	if (file)
		fclose(file);
	return nullptr;
}

FILE* DlcMoviePicture() { return ownMovie ? OpenMovieFile(ownMovie->picture) : nullptr; }
FILE* DlcMovieSound() { return ownMovie && !ownMovie->sound.empty() ? OpenMovieFile(ownMovie->sound) : nullptr; }
char* DlcMovieText(int index) { return ownMovie ? movieTexts[index].data() : nullptr; }

bool DlcMovieMusic()
{
	std::vector<uint8_t> music;
	if (ownMovie && !ownMovie->music.empty() && musicAble_E37FC && musicActive_E37FD && movieDlc->package.Read(ownMovie->music, music))
		PlayMenuMusic(music, (int)(gameState_D41A4.musicVolume_8 * movieMusicLevel), ownMovie->musicLoop);
	return ownMovie != nullptr;
}

void DlcMovieSpeech(int index)
{
	movieSpeech = index;
	if (soundAble_E3798 && index)
		PlaySample_8F100(0, index, 127, 64, 0x64u, 0, IfNotPlayingPlaySample);
}

// The music goes down in 0.1 s and back in 0.7 s.
void DlcMovieFrame()
{
	if (!ownMovie || ownMovie->musicDuck == 1)
		return;
	const auto now = std::chrono::steady_clock::now();
	const double step = (1 - ownMovie->musicDuck) * std::chrono::duration<double>(now - movieMusicTime).count();
	movieMusicTime = now;
	const double before = movieMusicLevel;
	movieMusicLevel = movieSpeech && IsSamplePlaying(0, movieSpeech) ? std::max<double>(ownMovie->musicDuck, before - step / 0.1) : std::min<double>(1, before + step / 0.7);
	if (movieMusicLevel != before)
		SetMenuMusicVolume((int)(gameState_D41A4.musicVolume_8 * movieMusicLevel));
}

static void PlayOwnMovie(const DlcData& dlc, const DlcOwnMovie& movie)
{
	const bool dubbed = movie.events.count(gameLanguage) != 0;
	const std::string& language = dubbed ? gameLanguage : dlc.defaultLanguage;
	std::vector<Type_SoundEvent_E17CC> events;
	for (const DlcMovieEvent& event : movie.events.at(language))
		events.push_back({ (int16_t)event.frame, event.key, event.index });
	events.push_back({ -1, 0, 0 });
	movieTexts.clear();
	if (const auto texts = movie.texts.find(language); texts != movie.texts.end())
		for (const std::string& text : texts->second)
			movieTexts.push_back(DlcGameLetters(text));
	LoadIntroFont();
	StopSubtitles_2EB40();
	DisplaySubtitles_D41C1 = 0;
	DisplaySubtitles_D41C0 = !dubbed || !soundAble_E3798 || !gameState_D41A4.soundVolume_6; // as 257D10
	EndSample_8D8F0();
	StopMusic_8E020();
	ForgetSounds();
	movieSpeech = 0;
	movieMusicLevel = 1;
	movieMusicTime = std::chrono::steady_clock::now();
	movieDlc = &dlc;
	ownMovie = &movie;
	char path[] = "";
	PlayInfoFmv(1, 1, events.data(), path);
	ownMovie = nullptr;
	StopSubtitles_2EB40();
	DisplaySubtitles_D41C0 = 0;
	VgaPalFadeInFadeOut_90B27(0, 0x10u, 0);
	EndSample_8D8F0();
	StopMusic_8E020();
	ForgetSounds();
	LoadSounds_84300(0);
	FadeClearBlit_7B5D0();
}

void DlcMovie(const DlcData& dlc, const std::string& name)
{
	const std::string cut = "mc2:cut";
	const auto own = dlc.ownMovies.find(name);
	SetMovieMode();
	if (own != dlc.ownMovies.end())
		PlayOwnMovie(dlc, own->second);
	else
		PlayMovie(name.compare(0, cut.size(), cut) == 0 ? std::atoi(name.c_str() + cut.size()) : 0);
	SetMovieMode();
}

void DlcSetIntro(const DlcData& dlc, const std::string& movie)
{
	LoadName(dlc);
	introDlc = &dlc;
	introMovie = movie;
}

void DlcIntro(const DlcData& dlc, const std::string& movie)
{
	DlcSetIntro(dlc, movie);
	const MenuItem next = nextMenu_E29D8;
	SetMovieMode();
	Intros_76D10(3);
	nextMenu_E29D8 = next;
	SetMovieMode();
}

void DlcIntroMovie()
{
	if (!introMovie.empty())
		DlcMovie(*introDlc, introMovie);
}

// The logo fills the whole screen, it gets smaller to leave place for the name.
void DlcLogoName(uint8_t* picture, const TColor* palette)
{
	constexpr int width = 272, height = 170;
	const std::vector<uint8_t> from(picture, picture + movieWidth * movieHeight);
	memset(picture, Nearest(palette, 0, 0, 0), from.size());
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
		{
			float sum[3] = {}, all = 0;
			const float x0 = (float)x * movieWidth / width, x1 = (float)(x + 1) * movieWidth / width;
			const float y0 = (float)y * movieHeight / height, y1 = (float)(y + 1) * movieHeight / height;
			for (int v = (int)y0; v < y1 && v < movieHeight; v++)
				for (int u = (int)x0; u < x1 && u < movieWidth; u++)
				{
					const float part = ((std::min)(x1, u + 1.f) - (std::max)(x0, (float)u)) * ((std::min)(y1, v + 1.f) - (std::max)(y0, (float)v));
					const TColor& colour = palette[from[v * movieWidth + u]];
					sum[0] += part * colour.red;
					sum[1] += part * colour.green;
					sum[2] += part * colour.blue;
					all += part;
				}
			picture[y * movieWidth + x + (movieWidth - width) / 2] = (uint8_t)Nearest(palette, (int)(sum[0] / all + .5f), (int)(sum[1] / all + .5f), (int)(sum[2] / all + .5f));
		}
	if (introLogo.empty())
		DrawName(picture, movieWidth, movieHeight, palette, 176, { 36, 38, 34 }, { 16, 19, 15 }, 1);
	else
		DrawLogo(picture, palette, 184, 1);
}

// Into the front of the altar in the picture of the main menu, 640 x 480.
void DlcMenuName(const DlcData& dlc, uint8_t* picture)
{
	constexpr int width = 640, height = 480, middle = 431;
	LoadName(dlc);
	const TColor* palette = menuState_17DE38.palette_17DE38x;
	if (introLogo.empty())
	{
		DrawName(picture, width, height, palette, middle - 8, { 63, 59, 32 }, { 50, 22, 6 }, 1);
		return;
	}
	const int left = (width - introLogoWidth) / 2, top = middle - introLogoHeight / 2;
	std::vector<uint8_t> mixed(introLogo.size()), to((size_t)introLogoWidth * introLogoHeight), solid;
	for (size_t i = 0; i < to.size(); i++)
	{
		const TColor& under = palette[picture[(top + i / introLogoWidth) * width + left + i % introLogoWidth]];
		const uint8_t* over = &introLogo[4 * i];
		const int part = over[3];
		mixed[4 * i] = (uint8_t)((part * over[0] + (255 - part) * 4 * under.red) / 255);
		mixed[4 * i + 1] = (uint8_t)((part * over[1] + (255 - part) * 4 * under.green) / 255);
		mixed[4 * i + 2] = (uint8_t)((part * over[2] + (255 - part) * 4 * under.blue) / 255);
		mixed[4 * i + 3] = part < 8 ? 0 : 255;
	}
	Diffuse(mixed.data(), introLogoWidth, introLogoHeight, to.data(), &solid);
	for (size_t i = 0; i < to.size(); i++)
		if (solid[i])
			picture[(top + i / introLogoWidth) * width + left + i % introLogoWidth] = to[i];
}

void DlcTitleOpen(bool open)
{
	titleOpen = open;
	underTitle.clear();
}

void DlcTitleName(uint8_t* picture, const TColor* palette, int frameNumber, bool draw)
{
	constexpr int first = 78, whole = 88; // the original title stops growing there
	if (!draw)
	{
		std::copy(underTitle.begin(), underTitle.end(), picture);
		underTitle.clear();
	}
	else if (titleOpen && frameNumber >= first)
	{
		const float light = (std::min)(1.f, (frameNumber - first + 1.f) / (whole - first));
		underTitle.assign(picture, picture + movieWidth * movieHeight);
		if (introLogo.empty())
			DrawName(picture, movieWidth, movieHeight, palette, 173, { 63, 59, 32 }, { 50, 22, 6 }, light);
		else
			DrawLogo(picture, palette, 183, light);
	}
}

int DlcShowMap(const DlcData& dlc, DlcProgress& progress, int last, bool won)
{
	uint8_t* const buffer = smalltitBuffer_E9C38;
	std::vector<uint8_t> portals(sizeof(mapScreenPortals_E17CC)), secrets(sizeof(secretMapScreenPortals_E2970)), scores(sizeof(levelScores_17DBC8));
	memcpy(portals.data(), mapScreenPortals_E17CC, portals.size());
	memcpy(secrets.data(), secretMapScreenPortals_E2970, secrets.size());
	memcpy(scores.data(), levelScores_17DBC8, scores.size());
	const auto levelNumber = gameState_D41A4.levelnumber_43w;
	const auto settings = gameState_D41A4.setting_38545;

	mapDlc = &dlc;
	mapProgress = &progress;
	SetPortals();
	const int portal = FindPortal(last);
	gameState_D41A4.levelnumber_43w = (uint16_t)(portal >= 0 ? portal : LastDonePortal());
	world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].stateFlags_0_2BDE_11230.byte[2] = won && portal >= 0 ? 2 : 0; // 2: the scores first
	LoadAndSetGraphicsAndPalette_7AC00(); // 640 x 480 and its fonts, 7ADE0 returns
	memset(&menuState_17DE38, 0, sizeof(menuState_17DE38));
	menuState_17DE38.savedSmalltit_17DE44 = buffer;
	menuState_17DE38.savedGameIndex_17DF04 = -1;
	LoadSounds_84300(0);
	StartMusic_8E160(4, 0x7Fu);
	help_VGA_type_resolution = 0; // the fonts of the menus, as 257FA0
	ForgetKeys();
	m_ExitMenuLoop_E29DC = 0;
	NewGameDialog_77350(nullptr);
	const int chosen = m_ExitMenuLoop_E29DC && gameState_D41A4.levelnumber_43w < portalLevels.size() ? portalLevels[gameState_D41A4.levelnumber_43w] : -1;
	DlcMapSpoken(true);
	if (chosen >= 0 || !IsMenuMusicPlaying()) // it goes on in the main menu
		StopMusic_8E020();
	mapDlc = nullptr;
	mapProgress = nullptr;
	frame.clear();

	memcpy(mapScreenPortals_E17CC, portals.data(), portals.size());
	memcpy(secretMapScreenPortals_E2970, secrets.data(), secrets.size());
	memcpy(levelScores_17DBC8, scores.data(), scores.size());
	gameState_D41A4.levelnumber_43w = levelNumber;
	gameState_D41A4.setting_38545 = settings;
	menuState_17DE38.keyScancode_17DF10 = 0;
	menuState_17DE38.mouseButtons_17DEEE = 0;
	smalltitBuffer_E9C38 = buffer;
	SetMenuVideoMode_7ADE0(1);
	return chosen;
}

bool DlcScaledPicture(const DlcData& dlc, const std::string& name, const TColor* palette, int width, int height, uint8_t* to)
{
	std::vector<uint8_t> file;
	int fileWidth = 0, fileHeight = 0, channels = 0;
	uint8_t* data = dlc.package.Read(name, file) ? stbi_load_from_memory(file.data(), (int)file.size(), &fileWidth, &fileHeight, &channels, 4) : nullptr;
	if (!data)
	{
		Logger->error("DLC: {} could not be read", name);
		return false;
	}
	for (int y = 0; y < height; y++)
		for (int x = 0; x < width; x++)
		{
			const int left = x * fileWidth / width, right = (std::max)(left + 1, (x + 1) * fileWidth / width);
			const int top = y * fileHeight / height, bottom = (std::max)(top + 1, (y + 1) * fileHeight / height);
			int sum[3] = {}, solid = 0;
			for (int v = top; v < bottom; v++)
				for (int u = left; u < right; u++)
				{
					const uint8_t* from = data + 4 * ((size_t)v * fileWidth + u);
					for (int c = 0; c < 3; c++)
						sum[c] += from[c] * from[3];
					solid += from[3];
				}
			uint8_t& pixel = to[y * width + x];
			pixel = 0;
			if (2 * solid < 255 * (right - left) * (bottom - top))
				continue;
			int best = INT_MAX;
			for (int i = 1; i < 256; i++)
			{
				const int r = 4 * palette[i].red - sum[0] / solid, g = 4 * palette[i].green - sum[1] / solid, b = 4 * palette[i].blue - sum[2] / solid;
				const int distance = 3 * r * r + 4 * g * g + 2 * b * b;
				if (distance < best)
				{
					best = distance;
					pixel = (uint8_t)i;
				}
			}
		}
	stbi_image_free(data);
	return true;
}
