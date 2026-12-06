// DecompressTMAPS: extracts the tmaps (the textures and the billboard sprites of the world) of Magic Carpet 1,
// Hidden Worlds and Magic Carpet 2 with all frames of their animations, as PNG / BMP / raw data. It also draws the
// RLE sprite files (-nornc) and unpacks any RNC packed file (-u).

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "BitmapIO.h"
#include "Rnc.h"
#include "TmapAnimation.h"

namespace fs = std::filesystem;

namespace
{
	enum class ImageType { Png, PngAlpha, Bmp, Rnc, Data };

	// the frames the extraction looks for: the game is run for this many frames, an animation that loops sooner stops
	const int kMaxAnimationFrames = 24;
	const double kPaletteMultiplier = 4; // VGA palette 0..63 to 0..255

	// The tmaps that are not ground textures (MC2 sprites drawn on the terrain); the PNG gets "-other" in the name.
	const std::vector<int> kOtherDay = { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 57, 59, 76,
		77, 82, 85, 88, 89, 90, 91, 92, 93, 94, 95, 144, 260, 261, 424 };
	const std::vector<int> kOtherNight = { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 77, 82, 261 };
	const std::vector<int> kOtherCave = { 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 66, 77, 82, 261 };

	struct GameProfile
	{
		const char* game;
		const char* world;
		const char* palette;
		const char* tmaps;
		int tmapCount;
		int lastTabRecord; // cave: the tmaps after 452 all use the record 452 (as the original extraction), -1 none
		const std::vector<int>* other;
	};

	const GameProfile kProfiles[] = {
		{ "mc2", "day", "PALD-0.DAT", "TMAPS0-0.DAT", 504, -1, &kOtherDay },
		{ "mc2", "night", "PALN-0.DAT", "TMAPS1-0.DAT", 504, -1, &kOtherNight },
		{ "mc2", "cave", "PALC-0.DAT", "TMAPS2-0.DAT", 464, 452, &kOtherCave },
		{ "mc1", "day", "PAL0-0.DAT", "TMAPS0-0.DAT", 0x211, -1, nullptr },
		{ "mc1hw", "day", "PAL1-0.DAT", "TMAPS1-0.DAT", 0x211, -1, nullptr },
	};

	struct Options
	{
		std::string palettePath;
		std::string datPath;
		std::string tabPath;
		std::string outputPath = (fs::current_path() / "out").string();
		std::string prefix;          // the file names: <prefix><index>-<frame>, by default the TAB name + "-"
		int tmapCount = 504;
		int lastTabRecord = -1;
		const std::vector<int>* other = nullptr;
		ImageType imageType = ImageType::Png;
		int padding = 0;
		bool sprites = false;        // -nornc: RLE sprites (6 byte TAB records) instead of tmaps
	};

	struct TabRecord
	{
		uint32_t size;
		uint32_t offset;
		uint16_t group;
	};

	std::vector<uint8_t> ReadWholeFile(const std::string& path)
	{
		std::vector<uint8_t> data;
		FILE* file = fopen(path.c_str(), "rb");
		if (!file)
			return data;
		fseek(file, 0, SEEK_END);
		long size = ftell(file);
		fseek(file, 0, SEEK_SET);
		data.resize(size > 0 ? size : 0);
		if (size > 0 && fread(data.data(), size, 1, file) != 1)
			data.clear();
		fclose(file);
		return data;
	}

	bool WriteWholeFile(const std::string& path, const uint8_t* data, size_t size)
	{
		FILE* file = fopen(path.c_str(), "wb");
		if (!file)
			return false;
		bool ok = size == 0 || fwrite(data, size, 1, file) == 1;
		fclose(file);
		return ok;
	}

	uint32_t ReadLe32(const uint8_t* p)
	{
		return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
	}

	std::vector<TabRecord> ReadTmapsTab(const std::vector<uint8_t>& tab)
	{
		std::vector<TabRecord> records(tab.size() / 10);
		for (size_t i = 0; i < records.size(); i++)
		{
			const uint8_t* p = &tab[i * 10];
			records[i] = { ReadLe32(p), ReadLe32(p + 4), uint16_t(p[8] | (p[9] << 8)) };
		}
		return records;
	}

	std::vector<uint8_t> ReadPalette(const std::string& path)
	{
		Rnc::Error error;
		std::vector<uint8_t> palette = Rnc::ReadFile(path.c_str(), &error);
		if (error != Rnc::Error::None)
			printf("Palette %s: %s\n", path.c_str(), Rnc::ErrorText(error));
		return palette;
	}

	bool IsOther(const Options& options, int index)
	{
		if (!options.other)
			return false;
		for (int other : *options.other)
		{
			if (other == index)
				return true;
		}
		return false;
	}

	std::string FrameName(const Options& options, int index, int frame)
	{
		char name[64];
		snprintf(name, sizeof(name), "%s%03d-%02d", options.prefix.c_str(), index, frame);
		return (fs::path(options.outputPath) / name).string();
	}

	// one picture (palette indices) as the chosen image type; name is without the extension
	void WriteImage(const Options& options, const std::vector<uint8_t>& palette, const uint8_t* pixels, int width, int height,
		const std::string& name, bool other)
	{
		switch (options.imageType)
		{
		case ImageType::Png:
			BitmapIO::WritePosistructToPng(palette.data(), pixels, width, height, (name + (other ? "-other" : "")).c_str(),
				options.padding, kPaletteMultiplier);
			break;
		case ImageType::PngAlpha:
			BitmapIO::WritePosistructToPng(palette.data(), pixels, width, height, name.c_str(), options.padding, kPaletteMultiplier);
			BitmapIO::WritePosistructToAlphaPng(pixels, width, height, name.c_str(), options.padding);
			break;
		case ImageType::Bmp:
			BitmapIO::WriteRGBAImageBufferAsImageBMP((name + ".bmp").c_str(), width, height, palette.data(), pixels,
				kPaletteMultiplier);
			break;
		default:
			break;
		}
	}

	// The tmap of a TAB record as the game loads it: RNC unpacked, stored ones copied, empty slots (1 byte) skipped.
	bool LoadTmap(const std::vector<uint8_t>& dat, const TabRecord& record, int index, const Options& options, Tmap& tmap)
	{
		if (record.offset >= dat.size() || record.size < 6)
			return false;
		const uint8_t* block = &dat[record.offset];
		size_t available = dat.size() - record.offset;
		if (Rnc::IsPacked(block, available))
		{
			if (options.imageType == ImageType::Rnc)
			{
				char name[64];
				snprintf(name, sizeof(name), "%s%03d.rnc", options.prefix.c_str(), index);
				WriteWholeFile((fs::path(options.outputPath) / name).string(), block, Rnc::kHeaderSize + Rnc::PackedSize(block));
			}
			Rnc::Error error;
			tmap.data = Rnc::Unpack(block, available, &error);
			if (error != Rnc::Error::None)
				printf("Tmap %d: %s\n", index, Rnc::ErrorText(error));
		}
		else
			tmap.data.assign(block, block + (record.size < available ? record.size : available));
		return tmap.PictureSize() <= tmap.data.size();
	}

	int ExtractTmaps(const Options& options)
	{
		std::vector<uint8_t> palette = ReadPalette(options.palettePath);
		std::vector<uint8_t> dat = ReadWholeFile(options.datPath);
		std::vector<TabRecord> tab = ReadTmapsTab(ReadWholeFile(options.tabPath));
		if (palette.size() < 768 || dat.empty() || tab.empty())
		{
			printf("The palette (%s), DAT (%s) or TAB (%s) could not be read\n", options.palettePath.c_str(),
				options.datPath.c_str(), options.tabPath.c_str());
			return 1;
		}
		const int count = options.tmapCount < int(tab.size()) ? options.tmapCount : int(tab.size());
		const bool keepData = options.imageType == ImageType::Data;

		std::vector<Tmap> tmaps(count);
		std::vector<std::map<int, std::vector<uint8_t>>> frames(count); // the frames found, by number
		TmapAnimator animator(tmaps);
		int written = 0;

		for (int index = 0; index < count; index++)
		{
			int record = options.lastTabRecord >= 0 && index > options.lastTabRecord ? options.lastTabRecord : index;
			Tmap& tmap = tmaps[index];
			tmap.group = tab[index].group;
			if (!LoadTmap(dat, tab[record], index, options, tmap))
			{
				tmap.data.clear();
				continue;
			}
			frames[index][0] = std::vector<uint8_t>(tmap.data.begin(), tmap.data.begin() + tmap.PictureSize());
			if (keepData)
				WriteWholeFile(FrameName(options, index, 0) + ".data", tmap.data.data(), tmap.data.size());
			WriteImage(options, palette, &tmap.data[6], tmap.Width(), tmap.Height(), FrameName(options, index, 0), IsOther(options, index));
			written++;
			if (tmap.Flags() & 1)
				animator.Start(index);
		}

		// Run the animations frame by frame; a new frame is kept while it differs from the first and the previous one.
		for (int step = 0; step < kMaxAnimationFrames; step++)
		{
			animator.Tick();
			for (int index = 0; index < count; index++)
			{
				Tmap& tmap = tmaps[index];
				auto previous = frames[index].find(step);
				if (!tmap.Loaded() || previous == frames[index].end())
					continue;
				std::vector<uint8_t> current(tmap.data.begin(), tmap.data.begin() + tmap.PictureSize());
				if (current == frames[index][0] || current == previous->second)
					continue;
				frames[index][step + 1] = current;
				std::string name = FrameName(options, index, step + 1);
				if (keepData)
					WriteWholeFile(name + ".data", current.data(), current.size());
				WriteImage(options, palette, &current[6], tmap.Width(), tmap.Height(), name, IsOther(options, index));
				written++;
			}
		}

		for (const std::string& warning : animator.Warnings())
			printf("Warning: %s\n", warning.c_str());
		printf("Extraction Completed: %d tmaps, %d pictures\n", count, written);
		return 0;
	}

	// The RLE sprites (MSPR*, HSPR*, ...): TAB of 6 byte records (u32 offset, u8 width, u8 height); a line is runs of
	// i8 count: > 0 the count of pixels that follow, < 0 transparent pixels, 0 the end of the line.
	void DrawRleSprite(const uint8_t* src, size_t available, int width, int height, std::vector<uint8_t>& dest)
	{
		size_t in = 0;
		size_t out = 0;
		int line = 0;
		while (line < height && in < available)
		{
			int8_t count = int8_t(src[in++]);
			if (count == 0)
			{
				line++;
				out = size_t(line) * width;
			}
			else if (count > 0)
			{
				for (int x = 0; x < count && in < available; x++, out++, in++)
				{
					if (out < dest.size())
						dest[out] = src[in];
				}
			}
			else
				out += size_t(-count);
		}
	}

	int ExtractSprites(const Options& options)
	{
		// MC1 packs the sprite files whole (RNC), MC2 does not
		std::vector<uint8_t> palette = ReadPalette(options.palettePath);
		std::vector<uint8_t> dat = Rnc::ReadFile(options.datPath.c_str());
		std::vector<uint8_t> tab = Rnc::ReadFile(options.tabPath.c_str());
		if (palette.size() < 768 || dat.empty() || tab.empty())
		{
			printf("The palette (%s), DAT (%s) or TAB (%s) could not be read\n", options.palettePath.c_str(),
				options.datPath.c_str(), options.tabPath.c_str());
			return 1;
		}
		const int count = int(tab.size() / 6);
		for (int index = 0; index < count; index++)
		{
			const uint8_t* record = &tab[index * 6];
			uint32_t offset = ReadLe32(record);
			int width = record[4];
			int height = record[5];
			if (offset >= dat.size() || !width || !height)
				continue;
			std::vector<uint8_t> picture(size_t(width) * height, 0);
			DrawRleSprite(&dat[offset], dat.size() - offset, width, height, picture);
			WriteImage(options, palette, picture.data(), width, height, FrameName(options, index, 0), IsOther(options, index));
		}
		printf("Extraction Completed: %d sprites\n", count);
		return 0;
	}

	int UnpackFile(const std::string& in, const std::string& out)
	{
		Rnc::Error error;
		std::vector<uint8_t> data = Rnc::ReadFile(in.c_str(), &error);
		if (data.empty())
		{
			printf("%s not read\n", in.c_str());
			return 1;
		}
		if (error != Rnc::Error::None)
			printf("%s: %s\n", in.c_str(), Rnc::ErrorText(error));
		if (!WriteWholeFile(out, data.data(), data.size()))
		{
			printf("%s not written\n", out.c_str());
			return 2;
		}
		printf("%s -> %s (%zu bytes)\n", in.c_str(), out.c_str(), data.size());
		return error == Rnc::Error::None ? 0 : 3;
	}

	void PrintHelp()
	{
		printf("DecompressTMAPS: the tmaps of Magic Carpet 1 / Hidden Worlds / 2 with their animation frames\n\n");
		printf("By the game (the files from --data):\n");
		printf("  --game mc1|mc1hw|mc2   MC1, Hidden Worlds or MC2\n");
		printf("  --world day|night|cave the MC2 world (day by default)\n");
		printf("  --data <folder>        the DATA folder of the CD files (. by default)\n");
		printf("By the files:\n");
		printf("  -p --pallet <file>     the palette (RNC packed is unpacked)\n");
		printf("  -t --tmaps-dat <file>  the tmaps .DAT, the .TAB of the same name next to it\n");
		printf("  -f --folder-pattern 0|1|2  MC2 day / night / cave: the -other names and the cave records\n");
		printf("  --max-images <n>       the tmaps extracted (504 by default)\n");
		printf("Output:\n");
		printf("  -i --image-type png|pnga|bmp|data|rnc (png by default)\n");
		printf("  -o --output-path <folder> (./out by default)\n");
		printf("  --prefix <text>        the start of the file names (the TAB name + '-' by default)\n");
		printf("  --padding <n>          transparent border of the PNG\n");
		printf("Other:\n");
		printf("  -nornc -p <pal> -t <sprites.DAT>  the RLE sprites (6 byte TAB records)\n");
		printf("  -u --unpack <in> <out> unpacks one RNC packed file\n\n");
		printf("Examples:\n");
		printf("  DecompressTMAPS --game mc1 --data MC1\\CD_Files\\DATA -o out-mc1\n");
		printf("  DecompressTMAPS --game mc2 --world night --data MC2\\CD_Files\\DATA -o out-night\n");
		printf("  DecompressTMAPS -p PALD-0.DAT -t TMAPS0-0.DAT -f 0 -o out-day\n");
		printf("  DecompressTMAPS -u PAL0-0.DAT pal0-0.bin\n");
	}
}

int main(int argc, char** argv)
{
	std::vector<std::string> args(argv + 1, argv + argc);
	Options options;
	std::string game;
	std::string world = "day";
	std::string dataFolder = ".";
	bool showHelp = args.empty();

	for (size_t i = 0; i < args.size(); i++)
	{
		const std::string& arg = args[i];
		auto next = [&]() -> std::string {
			if (i + 1 >= args.size())
			{
				showHelp = true;
				return std::string();
			}
			return args[++i];
		};

		if (arg == "-u" || arg == "--unpack")
		{
			std::string in = next();
			std::string out = next();
			if (showHelp)
				break;
			return UnpackFile(in, out);
		}
		else if (arg == "-nornc")
			options.sprites = true;
		else if (arg == "--game")
			game = next();
		else if (arg == "--world")
			world = next();
		else if (arg == "--data")
			dataFolder = next();
		else if (arg == "-p" || arg == "--pallet")
			options.palettePath = next();
		else if (arg == "-t" || arg == "--tmaps-dat")
			options.datPath = next();
		else if (arg == "--max-images")
			options.tmapCount = std::stoi(next());
		else if (arg == "-f" || arg == "--folder-pattern")
		{
			// the MC2 profiles 0..2 are day, night, cave
			std::string pattern = next();
			if (pattern == "0" || pattern == "1" || pattern == "2")
			{
				const GameProfile& profile = kProfiles[pattern[0] - '0'];
				options.other = profile.other;
				options.lastTabRecord = profile.lastTabRecord;
				options.tmapCount = profile.tmapCount;
			}
		}
		else if (arg == "-i" || arg == "--image-type")
		{
			const std::map<std::string, ImageType> types = { { "png", ImageType::Png }, { "pnga", ImageType::PngAlpha },
				{ "bmp", ImageType::Bmp }, { "rnc", ImageType::Rnc }, { "data", ImageType::Data } };
			auto type = types.find(next());
			if (type != types.end())
				options.imageType = type->second;
		}
		else if (arg == "-o" || arg == "--output-path")
			options.outputPath = next();
		else if (arg == "--prefix")
			options.prefix = next();
		else if (arg == "--padding")
			options.padding = std::stoi(next());
		else if (arg == "-h" || arg == "--help")
			showHelp = true;
		else
		{
			printf("Unknown parameter %s\n", arg.c_str());
			showHelp = true;
		}
	}

	if (!game.empty())
	{
		const GameProfile* profile = nullptr;
		for (const GameProfile& p : kProfiles)
		{
			if (game == p.game && (game != "mc2" || world == p.world))
				profile = &p;
		}
		if (!profile)
		{
			printf("Unknown game %s / world %s\n", game.c_str(), world.c_str());
			showHelp = true;
		}
		else
		{
			options.palettePath = (fs::path(dataFolder) / profile->palette).string();
			options.datPath = (fs::path(dataFolder) / profile->tmaps).string();
			options.tmapCount = profile->tmapCount;
			options.lastTabRecord = profile->lastTabRecord;
			options.other = profile->other;
		}
	}

	if (!showHelp && (options.palettePath.empty() || options.datPath.empty()))
		showHelp = true;
	if (showHelp)
	{
		PrintHelp();
		return 0;
	}

	options.tabPath = fs::path(options.datPath).replace_extension(".TAB").string();
	if (options.prefix.empty())
		options.prefix = fs::path(options.tabPath).stem().string() + "-";
	fs::create_directories(options.outputPath);

	return options.sprites ? ExtractSprites(options) : ExtractTmaps(options);
}
