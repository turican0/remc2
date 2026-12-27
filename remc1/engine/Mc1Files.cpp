#include "Mc1Files.h"
#include "../../remc2/portability/port_outputs.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

#include "Mc1Game.h"
#include "Mc1Install.h"
#include "Mc1Language.h"
#include "Mc1System.h"
#include "../../remc2/portability/port_filesystem.h"
#include "../../remc2/utilities/DataFileIO.h"
#include "../../remc2/utilities/DataFileRNC.h"
#include "../../remc2/engine/DatTabIndexes.h"
#include "../../remc2/engine/engine_support.h"
#include "../../remc2/engine/CommandLineParser.h"
#include "../../remc2/engine/read_config.h"
#include "../../remc2/engine/Level.h"

#if defined(__linux__) || defined(__APPLE__)
#include <strings.h>
#define _stricmp strcasecmp
#endif

std::string mc1DataPath;
std::string mc1InstallPath;

uint8_t* searchData_AE3F4_AE3E4 = nullptr;
uint8_t* searchDataEnd_AE414_AE404 = nullptr;
uint8_t* buildData_AE430_AE420 = nullptr;
uint8_t* buildDataEnd_AE438_AE428 = nullptr;
uint8_t* buildTab_AE440_AE430 = nullptr;
uint8_t* buildTabEnd_AE40C_AE3FC = nullptr;
uint8_t* font0Data_AE378_AE368 = nullptr;
uint8_t* font1Data_AE37C_AE36C = nullptr;
uint8_t* fontTabs_AE3B8_AE3A8[8];
uint8_t* font0TabEnd_AE398_AE388 = nullptr;
uint8_t* font1TabEnd_AE39C_AE38C = nullptr;
uint8_t* tmapsTab_12D744_12D734 = nullptr;
uint8_t* palData_AE424_AE414 = nullptr;
uint8_t* palMem_AE418_AE408 = nullptr;
uint8_t* pointersData_AE448_AE438 = nullptr;
uint8_t* pointersTab_AE450_AE440 = nullptr;
uint8_t* pointersTabEnd_AE43C_AE42C = nullptr;
uint8_t* palette_AE428_AE418 = nullptr;
uint8_t* backScreen_AE3FC_AE3EC = nullptr;
uint8_t* spritesData_AE444_AE434 = nullptr;
uint8_t* spritesTab_AE42C_AE41C = nullptr;
uint8_t* spritesTabEnd_AE434_AE424 = nullptr;
uint8_t* textData_AE41C_AE40C = nullptr;
uint8_t* blockData_AE3F0_AE3E0 = nullptr;
uint8_t* skyData_AE3D8_AE3C8 = nullptr;

bitmap_pos_struct_t* pointersIndex = nullptr;
bitmap_pos_struct_t* fontIndexes[8];
bitmap_pos_struct_t* spritesIndex = nullptr;
bitmap_pos_struct_t* buildIndex = nullptr;

Type_Mc1TabRelocation tabRelocations_99974_99974[6] = {
	{ &pointersTab_AE450_AE440, &pointersTabEnd_AE43C_AE42C, &pointersData_AE448_AE438, &pointersIndex },
	{ &fontTabs_AE3B8_AE3A8[0], &font0TabEnd_AE398_AE388, &font0Data_AE378_AE368, &fontIndexes[0] },
	{ &fontTabs_AE3B8_AE3A8[1], &font1TabEnd_AE39C_AE38C, &font1Data_AE37C_AE36C, &fontIndexes[1] },
	{ &spritesTab_AE42C_AE41C, &spritesTabEnd_AE434_AE424, &spritesData_AE444_AE434, &spritesIndex },
	{ &buildTab_AE440_AE430, &buildTabEnd_AE40C_AE3FC, &buildData_AE430_AE420, &buildIndex },
	{ nullptr, nullptr, nullptr, nullptr },
};

Type_Mc1FileEntry searchDFiles_99318_99318[14] = {
	{ { "*SearchD", "*SearchD" }, &searchData_AE3F4_AE3E4, &searchDataEnd_AE414_AE404, 0x1000, 0 },
	{ { "data/build0-0.dat", "data/build1-0.dat" }, &buildData_AE430_AE420, &buildDataEnd_AE438_AE428, 0, 0 },
	{ { "data/build0-0.tab", "data/build1-0.tab" }, &buildTab_AE440_AE430, &buildTabEnd_AE40C_AE3FC, 0, 0 },
	{ { "data/font0.dat", "data/font0.dat" }, &font0Data_AE378_AE368, nullptr, 0, 0 },
	{ { "data/font0.tab", "data/font0.tab" }, &fontTabs_AE3B8_AE3A8[0], &font0TabEnd_AE398_AE388, 0, 0 },
	{ { "data/font1.dat", "data/font1.dat" }, &font1Data_AE37C_AE36C, nullptr, 0, 0 },
	{ { "data/font1.tab", "data/font1.tab" }, &fontTabs_AE3B8_AE3A8[1], &font1TabEnd_AE39C_AE38C, 0, 0 },
	{ { "data/tmaps0-0.tab", "data/tmaps1-0.tab" }, &tmapsTab_12D744_12D734, nullptr, 0, 0 },
	{ { "*PalData", "*PalData" }, &palData_AE424_AE414, nullptr, 0x400, 0 },
	{ { "*PalMem", "*PalMem" }, &palMem_AE418_AE408, nullptr, 0x400, 0 },
	{ { "data/pointers.dat", "data/pointers.dat" }, &pointersData_AE448_AE438, nullptr, 0, 0 },
	{ { "data/pointers.tab", "data/pointers.tab" }, &pointersTab_AE450_AE440, &pointersTabEnd_AE43C_AE42C, 0, 0 },
	{ { "data/pal0-0.dat", "data/pal1-0.dat" }, &palette_AE428_AE418, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry screenFilesMcga_997BC_997BC[5] = {
	//!!!!! 11580h in the original, the subtitles (24AB0) clear and draw the rows 180-239 up to 12C00h (into the next block)
	{ { "*WScreen", "*WScreen" }, workScreen_12EFF4_12EFE4, nullptr, 0x12C00, 0 },
	{ { "*BScreen", "*BScreen" }, &backScreen_AE3FC_AE3EC, nullptr, 0x11170, 0 },
	{ { "data/mspr0-0.dat", "data/mspr1-0.dat" }, &spritesData_AE444_AE434, nullptr, 0, 0 },
	{ { "data/mspr0-0.tab", "data/mspr1-0.tab" }, &spritesTab_AE42C_AE41C, &spritesTabEnd_AE434_AE424, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry screenFilesHires_99898_99898[5] = {
	{ { "*WScreen", "*WScreen" }, workScreen_12EFF4_12EFE4, nullptr, 0x4B000, 0 },
	{ { "*BScreen", "*BScreen" }, &backScreen_AE3FC_AE3EC, nullptr, 0x11170, 0 },
	{ { "data/hspr0-0.dat", "data/hspr1-0.dat" }, &spritesData_AE444_AE434, nullptr, 0, 0 },
	{ { "data/hspr0-0.tab", "data/hspr1-0.tab" }, &spritesTab_AE42C_AE41C, &spritesTabEnd_AE434_AE424, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry etextFiles_99580_99580[2] = {
	{ { "data/etext.dat", "data/etext.dat" }, &textData_AE41C_AE40C, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry gtextFiles_99630_99630[2] = {
	{ { "data/gtext.dat", "data/gtext.dat" }, &textData_AE41C_AE40C, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry ftextFiles_995D8_995D8[2] = {
	{ { "data/ftext.dat", "data/ftext.dat" }, &textData_AE41C_AE40C, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry itextFiles_99688_99688[2] = {
	{ { "data/itext.dat", "data/itext.dat" }, &textData_AE41C_AE40C, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry blockFiles16_996E0_996E0[2] = {
	{ { "data/blk0-0.dat", "data/blk1-0.dat" }, &blockData_AE3F0_AE3E0, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

Type_Mc1FileEntry blockFiles32_99738_99738[3] = {
	{ { "data/blk0-1.dat", "data/blk1-1.dat" }, &blockData_AE3F0_AE3E0, nullptr, 0, 0 },
	{ { "data/sky.dat", "data/sky1-0.dat" }, &skyData_AE3D8_AE3C8, nullptr, 0, 0 },
	{ { "", "" }, nullptr, nullptr, 0, 0 },
};

static const char* EntryPath(const Type_Mc1FileEntry* entry)
{
	return entry->path[mc1Variant == MC1_VARIANT_HW ? 1 : 0];
}

std::string Mc1DataFilePath(const char* path)
{
	// the original runs in the CD root, paths mix '/' and '\'; c:\carpet.cd is the install directory
	bool install = !_strnicmp(path, "c:/carpet.cd", 12) || !_strnicmp(path, "c:\\carpet.cd", 12);
	std::string full = install ? Mc1InstallPath() + (path + 12) : mc1DataPath + "/" + path;
	for (char& c : full)
		if (c == '\\')
			c = '/';
	return full;
}

std::string mc1HighResPath;

// a folder of the config (relative to the exe, or absolute) as a path; empty when it is not there
static std::string ResolveMc1Folder(const std::string& folder)
{
	std::string path = folder.empty() ? std::string() : GetSubDirectoryPath(folder.c_str());
	if (path.empty() && std::filesystem::path(folder).is_absolute())
		path = folder;
	if (path.empty() || !std::filesystem::is_directory(path))
		return std::string();
	return path;
}

void InitMc1HighRes()
{
	mc1HighResPath.clear();
	// as MC2 (sub_main): -disable_graphics_enhance switches them off; the regression tests run without
	if (!(mc1Variant == MC1_VARIANT_HW ? hiddenWorldsUses : magicCarpetUses).m_HighResGraphics || CommandLineParams.DoDisableGraphicsEnhance() || PackedGameData())
		return;
	const std::string& folder = mc1Variant == MC1_VARIANT_HW ? hiddenWorldsHighResGraphicsFolder : magicCarpetHighResGraphicsFolder;
	const std::string path = ResolveMc1Folder(folder);
	if (path.empty())
	{
		Logger->info("MC1 high-res graphics: folder {} not found, the original graphics", folder);
		return;
	}
	mc1HighResPath = path;
	Logger->info("MC1 high-res graphics: {}", mc1HighResPath);
}

void LoadMc1FixedMenuGraphics()
{
	// as MC2 (Level.cpp LoadFixedMenuGraphics): only the 640x480 sprites, off with -disable_graphics_enhance and in the
	// regression tests
	if (!(mc1Variant == MC1_VARIANT_HW ? hiddenWorldsUses : magicCarpetUses).m_FixedMenuGraphics || CommandLineParams.DoDisableGraphicsEnhance() || PackedGameData())
		return;
	if (!spritesData_AE444_AE434 || !spritesTab_AE42C_AE41C || !spritesTabEnd_AE434_AE424)
		return;
	const std::string& folder = mc1Variant == MC1_VARIANT_HW ? hiddenWorldsFixedMenuGraphicsFolder : magicCarpetFixedMenuGraphicsFolder;
	const std::string dir = ResolveMc1Folder(folder);
	if (dir.empty())
	{
		Logger->info("MC1 fixed menu graphics: folder {} not found, the original sprites", folder);
		return;
	}

	// the palette of the sprites, read again: palette_AE428_AE418 may hold another one (e.g. the title's) by now
	const std::string palettePath = Mc1DataFilePath(Mc1HighResName("data/pal0-0.dat", "data/pal1-0.dat"));
	const int paletteFileSize = DataFileIO::GetFileUnpackSize_AB9E1(palettePath.c_str());
	if (paletteFileSize < 0x300)
	{
		Logger->warn("MC1 fixed menu graphics: palette {} not read, the original sprites", palettePath);
		return;
	}
	std::vector<uint8_t> palette(paletteFileSize);
	uint8_t* paletteData = palette.data();
	if (DataFileIO::ReadFileAndDecompress(palettePath.c_str(), &paletteData) < 0x300)
	{
		Logger->warn("MC1 fixed menu graphics: palette {} not read, the original sprites", palettePath);
		return;
	}

	// the PNGs <HSPR0-0 | HSPR1-0>.DAT_<sprite>.png (enhancedassets/MC1/graphics/scripts/fix_ui.py)
	bitmap_pos_struct2_t* tab = (bitmap_pos_struct2_t*)spritesTab_AE42C_AE41C;
	const int spriteCount = (int)((bitmap_pos_struct2_t*)spritesTabEnd_AE434_AE424 - tab);
	const std::string prefix = Mc1HighResName("HSPR0-0.DAT_", "HSPR1-0.DAT_");
	struct Patch
	{
		int sprite;
		std::vector<uint8_t> rle;
		uint8_t width, height;
	};
	std::vector<Patch> patches;
	size_t extra = 0;
	std::error_code error;
	for (const auto& file : std::filesystem::directory_iterator(dir, error))
	{
		const std::string name = file.path().filename().string();
		if (name.size() <= prefix.size() + 4 || _strnicmp(name.c_str(), prefix.c_str(), prefix.size())
			|| _stricmp(name.c_str() + name.size() - 4, ".png"))
			continue;
		const std::string number = name.substr(prefix.size(), name.size() - prefix.size() - 4);
		char* end = nullptr;
		const long sprite = strtol(number.c_str(), &end, 10);
		if (number.empty() || *end || sprite < 0 || sprite >= spriteCount)
		{
			Logger->warn("MC1 fixed menu graphics: {} is not a sprite of the {} sprites, skipped", name, spriteCount);
			continue;
		}
		Patch patch{ (int)sprite };
		if (!EncodeFixedMenuSprite(file.path().string().c_str(), (const TColor*)palette.data(), 256, patch.rle, patch.width, patch.height))
			continue;
		extra += patch.rle.size();
		patches.push_back(std::move(patch));
	}
	if (patches.empty())
		return;

	// the new sprites after the data of the file, in a bigger block; the entry of the file frees it
	Type_Mc1FileEntry& dataEntry = screenFilesHires_99898_99898[2];
	const size_t used = dataEntry.size_0x24;
	uint8_t* data = (uint8_t*)Malloc_42540_42880((uint32_t)(used + extra));
	if (!data)
	{
		Logger->error("MC1 fixed menu graphics: no memory for {} bytes, the original sprites", used + extra);
		return;
	}
	memcpy(data, spritesData_AE444_AE434, used);
	Free_426E0_42A20(spritesData_AE444_AE434);
	spritesData_AE444_AE434 = data;
	size_t offset = used;
	for (const Patch& patch : patches)
	{
		memcpy(data + offset, patch.rle.data(), patch.rle.size());
		tab[patch.sprite].data_0 = (uint32_t)offset;
		tab[patch.sprite].width_4 = patch.width;
		tab[patch.sprite].height_5 = patch.height;
		offset += patch.rle.size();
	}
	dataEntry.size_0x24 = (uint32_t)offset;
	Logger->info("MC1 fixed menu graphics: {} sprite(s) from {}", patches.size(), dir);
}

std::vector<uint8_t> ReadMc1HighResFile(const std::string& name, size_t size)
{
	std::vector<uint8_t> data;
	if (mc1HighResPath.empty())
		return data;
	const std::filesystem::path path = std::filesystem::path(mc1HighResPath) / name;
	std::error_code error;
	if (std::filesystem::file_size(path, error) != size || error)
		return data;
	std::ifstream file(path, std::ios::binary);
	data.resize(size);
	if (!file.read(reinterpret_cast<char*>(data.data()), (std::streamsize)size))
		data.clear();
	return data;
}

const char* Mc1HighResName(const char* mc1, const char* hw)
{
	return mc1Variant == MC1_VARIANT_HW ? hw : mc1;
}

int16_t LoadFileGroup_40440_40780(Type_Mc1FileEntry* group)
{
	int16_t errors = 0;
	for (Type_Mc1FileEntry* entry = group; entry->data_0x1C; entry++)
		FreeFileEntry_634A0_639B0(entry);
	for (Type_Mc1FileEntry* entry = group; entry->data_0x1C; entry++)
	{
		int32_t result = LoadFileEntry_634E0_639F0(entry);
		if (result > 0)
			continue;
		// the original installs the palette at AE428 for the text, prints the error and waits for return
		if (result < 0)
			myprintf("ERROR: Allocation %s.\n", EntryPath(entry));
		else
			myprintf("ERROR: File %s.\n", EntryPath(entry));
		Logger->error("MC1: loading {} failed", EntryPath(entry));
		errors++;
	}
	return errors;
}

void FreeFileGroup_61610_61B20(Type_Mc1FileEntry* group)
{
	for (Type_Mc1FileEntry* entry = group; entry->data_0x1C; entry++)
		FreeFileEntry_634A0_639B0(entry);
}

// port: *WScreen (the work screen, pdwScreenBuffer_351628) is the screen buffer of remc2 (support_begin), big enough for
// every resolution, not a block of 12C00h / 4B000h of the heap: it is neither allocated nor freed here
static bool IsWorkScreen(const Type_Mc1FileEntry* entry)
{
	return entry->data_0x1C == workScreen_12EFF4_12EFE4 && GetScreenBufferAllocation();
}

void FreeFileEntry_634A0_639B0(Type_Mc1FileEntry* entry)
{
	if (IsWorkScreen(entry))
	{
		*entry->data_0x1C = GetScreenBufferAllocation();
		return;
	}
	if (*entry->data_0x1C)
	{
		Free_426E0_42A20(*entry->data_0x1C);
		*entry->data_0x1C = nullptr;
	}
}

int32_t LoadFileEntry_634E0_639F0(Type_Mc1FileEntry* entry)
{
	void* (*allocate)(uint32_t) = (entry->flags_0x28 & 1) ? LowMalloc_425C0_42900 : Malloc_42540_42880;
	FreeFileEntry_634A0_639B0(entry);
	const char* path = EntryPath(entry);
	if (IsWorkScreen(entry))
	{
		// zeroed as the block of Malloc_42540_42880 in the original
		*entry->data_0x1C = GetScreenBufferAllocation();
		memset(*entry->data_0x1C, 0, entry->size_0x24);
	}
	else if (path[0] == '*')
	{
		*entry->data_0x1C = (uint8_t*)allocate(entry->size_0x24);
		if (!*entry->data_0x1C)
			return 0;
	}
	else
	{
		entry->size_0x24 = GetFileUnpackSize_63910_63E20(entry);
		if ((int32_t)entry->size_0x24 <= 0)
			return 0;
		// port: the blocks (the tile textures, 256 bytes a row) with 10000h zeroed bytes after them: the renderers read a
		// texel at the tile + (v << 8 | u) up to FFFFh, past the end of the data for the last tiles when v leaves the tile
		// (the large triangles at the high resolutions); DOS had more of its heap there, MC2 its memory pool
		const uint32_t padding = entry->data_0x1C == &blockData_AE3F0_AE3E0 ? 0x10000 : 0;
		*entry->data_0x1C = (uint8_t*)allocate(entry->size_0x24 + padding);
		if (!*entry->data_0x1C)
			return -1;
		if (ReadPackedFile_3EEA0_3F1E0(path, *entry->data_0x1C) != (int32_t)entry->size_0x24)
		{
			//!!!!! the original keeps the block allocated and writes through dataEnd even when it is null
			Free_426E0_42A20(*entry->data_0x1C);
			*entry->data_0x1C = nullptr;
			if (entry->dataEnd_0x20)
				*entry->dataEnd_0x20 = nullptr;
			entry->size_0x24 = 0;
			return 0;
		}
	}
	if (entry->dataEnd_0x20)
		*entry->dataEnd_0x20 = *entry->data_0x1C + entry->size_0x24;
	return 1;
}

int32_t GetFileUnpackSize_63910_63E20(Type_Mc1FileEntry* entry)
{
	// same code as the MC2 one
	return DataFileIO::GetFileUnpackSize_AB9E1(Mc1DataFilePath(EntryPath(entry)).c_str());
}

int32_t ReadPackedFile_3EEA0_3F1E0(const char* path, uint8_t* buffer)
{
	FILE* file = DataFileIO::CreateOrOpenFile(Mc1DataFilePath(path).c_str(), 0x200);
	if (!file)
		return -1;
	int32_t length = (int32_t)DataFileIO::FileLengthBytes(file);
	DataFileIO::Read(file, buffer, length);
	DataFileIO::Close(file);
	int32_t result = DecompressRnc_62B60_63070(buffer, buffer);
	if (result < 0)
	{
		myprintf("ERROR decompressing %s\n", path);
		return -2;
	}
	return result ? result : length;
}

void UnrelocateTabs_59560_59A70(Type_Mc1TabRelocation* list)
{
	// the original takes the data address off every offset in the tab again (halved in MCGA, 66390 / 66410), the
	// port frees its index
	for (; list->tab_0; list++)
		if (*list->index)
		{
			Free_426E0_42A20(*list->index);
			*list->index = nullptr;
		}
}

void RelocateTabs_59500_59A10(Type_Mc1TabRelocation* list)
{
	// the original adds the data address to every offset in the tab (sizes doubled in MCGA, 65D70 / 65DC0),
	// the port keeps the tab and builds a separate index with real pointers like remc2
	for (; list->tab_0; list++)
	{
		bitmap_pos_struct2_t* tab = (bitmap_pos_struct2_t*)*list->tab_0;
		bitmap_pos_struct2_t* tabEnd = (bitmap_pos_struct2_t*)*list->tabEnd_4;
		if (*list->index)
		{
			Free_426E0_42A20(*list->index);
			*list->index = nullptr;
		}
		if (!tab || !tabEnd)
			continue;
		*list->index = (bitmap_pos_struct_t*)Malloc_42540_42880((uint32_t)((tabEnd - tab) * sizeof(bitmap_pos_struct_t)));
		if (*videoMode_12F02E_12F01E & 1)
			CreateIndexDatTabDoubled_65D70_66280(tab, tabEnd, *list->data_8, *list->index);
		else
			CreateIndexDatTab_65DC0_662D0(tab, tabEnd, *list->data_8, *list->index);
		if (list->index == &fontIndexes[1]) // port: the letters with accents
			AddLanguageGlyphs(*list->index, (uint8_t*)tab, (uint8_t*)tabEnd, Mc1FontKind::Font1, *videoMode_12F02E_12F01E & 1);
	}
}
