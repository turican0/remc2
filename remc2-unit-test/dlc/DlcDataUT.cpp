#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>

#include "../../remc2/dlc/DlcData.h"
#include "../../remc2/engine/lzcompress.h"

namespace fs = std::filesystem;

namespace
{
	using Files = std::map<std::string, std::string>;

	class DlcFiles : public ::testing::Test
	{
	protected:
		fs::path root;

		void SetUp() override
		{
			std::random_device random;
			root = fs::temp_directory_path() / ("remc2-dlc-test-" + std::to_string(random()) + std::to_string(random()));
			ASSERT_TRUE(fs::create_directories(root));
		}
		void TearDown() override
		{
			std::error_code code;
			fs::remove_all(root, code);
		}

		std::string Path(const std::string& name) const { return (root / name).u8string(); }

		std::string Write(const std::string& name, const std::string& data) const
		{
			fs::create_directories((root / name).parent_path());
			std::ofstream(root / name, std::ios::binary) << data;
			return Path(name);
		}

		std::string Folder(const std::string& name, const Files& files) const
		{
			for (const auto& file : files)
				Write(name + "/" + file.first, file.second);
			return Path(name);
		}
	};

	Files SmallDlc()
	{
		return {
			{ "dlc.json", R"({ "format": 1, "id": "small", "version": "1.0", "title": "text:dlc_title", "authors": ["A"], "game": "mc2", "default_language": "en", "requires": ["core"] })" },
			{ "campaign.json", R"({ "start": "01", "levels": { "01": { "title": "text:level_01", "next": "02" }, "02": { "title": "text:level_01" } } })" },
			{ "dialogs.json", R"({ "hello": { "speaker": "narrator", "seconds": 1.5 } })" },
			{ "texts/en.json", R"({ "dlc_title": "Small", "level_01": "First", "hello": "Hello" })" },
			{ "texts/cs.json", R"({ "hello": "Ahoj" })" },
			{ "levels/01/level.json", R"({
				"map_type": "night",
				"terrain": { "generator": { "seed": 39537, "raise": 2217, "gnarl": 2, "rivers": 5 }, "land": [ { "in": "field", "height": 40, "shore": 2 } ], "sunk": { "land": { "except": ["yard"] } } },
				"player": { "start": [186, 148], "spells": "all", "spell_level": 3 },
				"wizards": { "default": { "aggression": 255 }, "belix": { "spells": ["mc2:possess", "mc2:meteor"], "life": 200 } },
				"markers": { "middle": [1, 2] },
				"regions": { "yard": { "circle": [186, 141, 12] }, "room": { "rect": [20, 21, 40, 41] }, "field": { "polygon": [[1, 1], [5, 1], [5, 5]] } },
				"walls": { "gate": { "lines": [[[1, 2], [3, 4]], [[5, 6], [7, 8], [9, 10]]] } },
				"groups": { "goats": [ { "type": "mc2:goat", "in": "yard", "count": 10 }, { "type": "frog", "at": [3, 4], "to": [5, 6] }, { "type": "mc2:bee", "at": [[1, 1], [2, 2]] } ], "end": [ { "type": "mc2:wizard", "name": "belix", "at": [9, 9] }, { "type": "mc2:volcano", "at": [7, 7], "mana": 30000 }, { "type": "mc2:spell", "spell": "mc2:heal", "at": [6, 6] } ] }
			})" },
			{ "levels/01/level.mcs", "on start:\n    spawn(\"goats\")\n    say(\"hello\")\n    walls.open(\"gate\")\n    terrain.raise(\"land\", 5s)\n" },
			{ "levels/02/level.json", R"({ "map_type": "day", "terrain": { "generator": { "seed": 1, "raise": 1, "gnarl": 1 }, "sunk": { "all": {} } }, "player": { "start": [1, 1], "spells": "none" } })" },
			{ "levels/02/level.mcs", "on start:\n    pass\n" },
		};
	}

	void Replace(std::string& text, const std::string& from, const std::string& to)
	{
		const size_t at = text.find(from);
		ASSERT_NE(at, std::string::npos) << from;
		text.replace(at, from.size(), to);
	}

	std::string Joined(const std::vector<std::string>& lines)
	{
		std::string text;
		for (const std::string& line : lines)
			text += line + "\n";
		return text;
	}

	void Put32(std::string& out, uint32_t value)
	{
		for (int i = 0; i < 4; i++)
			out.push_back((char)(value >> 8 * i));
	}

	std::string Binz(const std::vector<std::pair<std::string, std::string>>& files)
	{
		std::string out = "MC2DATZ1";
		Put32(out, (uint32_t)files.size());
		for (const auto& file : files)
		{
			const std::vector<uint8_t> packed = LzCompress((const uint8_t*)file.second.data(), file.second.size());
			out.push_back((char)file.first.size());
			out += file.first;
			Put32(out, (uint32_t)file.second.size());
			Put32(out, (uint32_t)packed.size());
			out.append(packed.begin(), packed.end());
		}
		return out;
	}
}

TEST_F(DlcFiles, FolderAndBinzAreTheSame)
{
	Files files = SmallDlc();
	files["empty.txt"] = "";
	files["big.txt"] = std::string(100000, 'x') + "end";
	files[".git/config"] = "not a part of the DLC";
	const std::string folder = Folder("small", files), packed = Path("small.binz");
	std::string error;
	ASSERT_TRUE(DlcPackage::Pack(folder, packed, error)) << error;
	files.erase(".git/config");
	for (const std::string& path : { folder, packed })
	{
		DlcPackage package;
		ASSERT_TRUE(package.Open(path, error)) << error;
		EXPECT_EQ(package.Names().size(), files.size());
		EXPECT_EQ(package.Names("texts/"), (std::vector<std::string>{ "texts/cs.json", "texts/en.json" }));
		for (const auto& file : files)
		{
			std::string text;
			ASSERT_TRUE(package.ReadText(file.first, text)) << file.first;
			EXPECT_EQ(text, file.second) << file.first;
		}
		EXPECT_FALSE(package.Has("nothing"));
	}
	ASSERT_TRUE(DlcPackage::Unpack(packed, Path("again"), error)) << error;
	EXPECT_EQ(fs::file_size(root / "again/big.txt"), 100003u);
	EXPECT_FALSE(DlcPackage::Unpack(packed, Path("again"), error));
}

TEST_F(DlcFiles, NamesOutsideThePackageAreRefused)
{
	for (const char* name : { "", "/a", "a/", "a//b", "..", "../a", "a/../b", "a/./b", "C:/a", "a\\b", "a:b", "a.", "a ", "NUL", "nul.txt", "a/com1.json", "\xC5\xBE" })
	{
		EXPECT_NE(DlcPackage::NameError(name), "") << name;
		DlcPackage package;
		std::string error;
		EXPECT_FALSE(package.Open(Write("bad.binz", Binz({ { name, "x" } })), error)) << name;
		EXPECT_NE(error, "");
	}
	for (const char* name : { "a", "a/b.json", "levels/01/level.mcs", ".x", "console.txt", "com10" })
		EXPECT_EQ(DlcPackage::NameError(name), "") << name;
}

TEST_F(DlcFiles, DamagedBinzIsRefused)
{
	DlcPackage package;
	std::string error;
	EXPECT_FALSE(package.Open(Path("nothing.binz"), error));
	EXPECT_FALSE(package.Open(Write("twice.binz", Binz({ { "a.txt", "1" }, { "A.txt", "2" } })), error));
	EXPECT_NE(error.find("twice"), std::string::npos);
	const std::string good = Binz({ { "a.txt", "some text some text" }, { "b.txt", "other" } });
	ASSERT_TRUE(package.Open(Write("good.binz", good), error)) << error;
	for (size_t size = 0; size < good.size(); size++)
		EXPECT_FALSE(package.Open(Write("short.binz", good.substr(0, size)), error)) << size;
	EXPECT_FALSE(package.Open(Write("long.binz", good + "x"), error));
	std::string huge = "MC2DATZ1";
	Put32(huge, 1);
	huge += "\x01" "a";
	Put32(huge, 0xFFFFFFFF); // the size after unpacking
	Put32(huge, 0);
	EXPECT_FALSE(package.Open(Write("huge.binz", huge), error));
	std::mt19937 random(1);
	for (int i = 0; i < 300; i++) // must not crash
	{
		std::string bad = good;
		for (int k = 0; k < 3; k++)
			bad[random() % bad.size()] = (char)random();
		if (package.Open(Write("random.binz", bad), error))
			for (const std::string& name : package.Names())
			{
				std::string text;
				package.ReadText(name, text);
			}
	}
}

TEST_F(DlcFiles, LoadsTheSmallDlc)
{
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("small", SmallDlc()), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.id, "small");
	EXPECT_EQ(dlc.saveFolder, "small");
	EXPECT_EQ(dlc.Text(dlc.title, "cs"), "Small");
	EXPECT_EQ(dlc.Text("hello", "cs"), "Ahoj");
	EXPECT_EQ(dlc.dialogs["hello"].ticks, 30);
	ASSERT_EQ(dlc.levels.size(), 2u);
	EXPECT_EQ(dlc.startLevel, 0);
	EXPECT_EQ(dlc.FindLevel("02"), 1);
	EXPECT_EQ(dlc.FindLevel("03"), -1);
	const DlcLevel& level = dlc.levels[0];
	EXPECT_EQ(level.next, "02");
	EXPECT_EQ(level.mapType, "night");
	EXPECT_EQ(level.generator.seed, 39537);
	EXPECT_EQ(level.generator.river, 5);
	EXPECT_EQ(level.generator.lriver, 81);
	EXPECT_EQ(level.start.x, 186);
	EXPECT_EQ(level.start.y, 148);
	EXPECT_TRUE(level.allSpells);
	EXPECT_EQ(level.spellLevel, 3);
	EXPECT_EQ(level.wizards[3].spellLevel, 1);
	ASSERT_EQ(level.land.size(), 1u);
	EXPECT_EQ(level.land[0].height, 40);
	EXPECT_FALSE(dlc.levels[1].allSpells);
	EXPECT_EQ(level.markers.at("middle").y, 2);
	EXPECT_EQ(level.regions.at("yard").radius, 12);
	EXPECT_EQ(level.regions.at("field").points.size(), 3u);
	EXPECT_EQ(level.walls.at("gate").lines[1].size(), 3u);
	EXPECT_EQ(level.sunk.at("land").except, std::vector<std::string>{ "yard" });
	const std::vector<DlcGroupItem>& goats = level.groups.at("goats");
	ASSERT_EQ(goats.size(), 3u);
	EXPECT_EQ(goats[0].count, 10);
	EXPECT_EQ(goats[1].type, "small:frog");
	EXPECT_TRUE(goats[1].hasTarget);
	EXPECT_EQ(goats[2].at.size(), 2u);
	EXPECT_EQ(level.groups.at("end")[0].name, "belix");
	EXPECT_EQ(level.groups.at("end")[1].mana, 30000);
	EXPECT_EQ(level.wizards[3].spells, 1u << 1 | 1u << 9);
	EXPECT_EQ(level.wizards[3].aggression, 255);
	EXPECT_EQ(level.wizards[3].life, 200);
	EXPECT_EQ(level.wizards[4].spells, 0xffffffff);
	EXPECT_EQ(level.wizards[4].life, 100);
	EXPECT_NE(level.script, nullptr);
	EXPECT_TRUE(dlc.levels[1].sunk.at("all").except.empty());
}

TEST_F(DlcFiles, SaveFolder)
{
	Files files = SmallDlc();
	Replace(files["dlc.json"], "\"authors\"", "\"save_folder\": \"small_saves\", \"authors\"");
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("small", files), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.id, "small");
	EXPECT_EQ(dlc.saveFolder, "small_saves");
}

TEST_F(DlcFiles, MistakesAreFound)
{
	struct Mistake { const char* file; const char* from; const char* to; const char* message; };
	const Mistake mistakes[] = {
		{ "dlc.json", "\"format\": 1", "\"format\": 2", "format" },
		{ "dlc.json", "\"small\"", "\"mc2\"", "wrong id" },
		{ "dlc.json", "\"small\"", "\"../small\"", "wrong id" },
		{ "dlc.json", "\"small\"", "\"Small\"", "wrong id" },
		{ "dlc.json", "\"small\"", "\"\"", "wrong id" },
		{ "dlc.json", "\"authors\"", "\"save_folder\": \"../SAVE\", \"authors\"", "save_folder: wrong name" },
		{ "dlc.json", "\"authors\"", "\"save_folder\": \"\", \"authors\"", "save_folder" },
		{ "dlc.json", "[\"core\"]", "[\"core\", \"flying_castles\"]", "does not know flying_castles" },
		{ "dlc.json", "text:dlc_title", "text:other", "the text other" },
		{ "dlc.json", "\"en\"", "\"de\"", "texts/de.json is missing" },
		{ "dlc.json", "\"authors\"", "\"autors\"", "unknown key autors" },
		{ "dlc.json", "\"version\": \"1.0\", ", "", "there is no version" },
		{ "dlc.json", "\"version\": \"1.0\"", "\"version\": \"1.0\", \"version\": \"1.1\"", "is there twice" },
		{ "campaign.json", "\"start\": \"01\"", "\"start\": \"05\"", "there is no level 05" },
		{ "campaign.json", "\"next\": \"02\"", "\"next\": \"03\"", "there is no level 03" },
		{ "campaign.json", "\"next\": \"02\"", "\"place\": [1, 1]", "the campaign has no map" },
		{ "campaign.json", "\"start\"", "\"map\": { \"picture\": \"map.png\" }, \"start\"", "map.png is missing" },
		{ "dialogs.json", "1.5", "0", "seconds" },
		{ "dialogs.json", "\"hello\"", "\"bye\"", "the text bye" },
		{ "texts/en.json", "\"Small\",", "\"Small\"", "texts/en.json:1: " },
		{ "levels/01/level.json", "\"night\"", "\"evening\"", "evening is not day" },
		{ "levels/01/level.json", "39537", "65536", "whole number from 0 to 65535" },
		{ "levels/01/level.json", "39537", "1.5", "whole number" },
		{ "levels/01/level.json", "39537", "18446744073709551615", "whole number" },
		{ "levels/01/level.json", "[186, 148]", "[186, 256]", "start" },
		{ "levels/01/level.json", "[186, 148]", "[186]", "must be a place" },
		{ "levels/01/level.json", "\"count\": 10", "\"count\": 0", "count" },
		{ "levels/01/level.json", "mc2:goat", "mc3:goat", "there is no mc3" },
		{ "levels/01/level.json", "\"in\": \"yard\"", "\"in\": \"moon\"", "there is no region moon" },
		{ "levels/01/level.json", "[\"yard\"]", "[\"moon\"]", "there is no region moon" },
		{ "levels/01/level.json", "\"in\": \"field\"", "\"in\": \"moon\"", "there is no region moon" },
		{ "levels/01/level.json", "\"spell_level\": 3", "\"spell_level\": 4", "spell_level" },
		{ "levels/01/level.json", "\"belix\": {", "\"merlin\": {", "there is no wizard merlin" },
		{ "levels/01/level.json", "mc2:meteor", "mc2:snow", "there is no spell mc2:snow" },
		{ "levels/01/level.json", "\"mana\": 30000", "\"mana\": 0", "mana" },
		{ "levels/01/level.json", "\"count\": 10", "\"mana\": 10", "only for mc2:volcano" },
		{ "levels/01/level.json", "\"count\": 10", "\"height\": 10", "only for fire and smoke" },
		{ "levels/01/level.json", "mc2:heal", "mc2:snow", "there is no spell mc2:snow" },
		{ "levels/01/level.json", "\"count\": 10", "\"spell\": \"mc2:heal\"", "only for mc2:spell" },
		{ "levels/01/level.json", "\"spell\": \"mc2:heal\", ", "", "there is no spell" },
		{ "levels/01/level.json", "[5, 1], ", "", "at least 3 places" },
		{ "levels/01/level.mcs", "\"goats\"", "\"sheep\"", "level.mcs:2: there is no group" },
		{ "levels/01/level.mcs", "\"hello\"", "\"bye\"", "level.mcs:3: there is no line" },
		{ "levels/01/level.mcs", "say(\"hello\")", "objective.set(\"bye\", \"goats\")", "level.mcs:3: there is no text" },
		{ "levels/01/level.mcs", "\"gate\"", "\"door\"", "level.mcs:4: there is no wall" },
		{ "levels/01/level.mcs", "\"land\"", "\"sea\"", "level.mcs:5: there is no sunk land" },
		{ "levels/01/level.mcs", "\"hello\")", "\"hello\") if player.in_region(\"moon\")", "level.mcs:3" },
		{ "levels/01/level.mcs", "say(\"hello\")", "log(player.in_region(\"moon\"))", "level.mcs:3: there is no region" },
	};
	int number = 0;
	for (const Mistake& mistake : mistakes)
	{
		Files files = SmallDlc();
		Replace(files[mistake.file], mistake.from, mistake.to);
		DlcData dlc;
		std::vector<std::string> errors, warnings;
		EXPECT_FALSE(dlc.Load(Folder("bad" + std::to_string(number++), files), errors, warnings)) << mistake.to;
		EXPECT_NE(Joined(errors).find(mistake.message), std::string::npos) << mistake.message << "\n" << Joined(errors);
	}
}

TEST_F(DlcFiles, MissingFilesAreFound)
{
	int number = 0;
	for (const char* name : { "dlc.json", "campaign.json", "texts/en.json", "levels/01/level.json", "levels/02/level.mcs" })
	{
		Files files = SmallDlc();
		files.erase(name);
		DlcData dlc;
		std::vector<std::string> errors, warnings;
		EXPECT_FALSE(dlc.Load(Folder("missing" + std::to_string(number++), files), errors, warnings)) << name;
		EXPECT_NE(Joined(errors).find(name), std::string::npos) << Joined(errors);
	}
}

TEST_F(DlcFiles, MapOfTheCampaign)
{
	std::string png("\x89PNG\r\n\x1A\n\0\0\0\x0DIHDR\0\0\x05\0\0\0\x03\xC0\x08\x02\0\0\0", 29);
	png += "crc.";
	Files files = SmallDlc();
	Replace(files["campaign.json"], "\"start\"", "\"map\": { \"picture\": \"map.png\" }, \"start\"");
	Replace(files["campaign.json"], "\"next\": \"02\"", "\"next\": \"02\", \"description\": \"text:level_01\", \"place\": [1279, 959]");
	files["map.png"] = png;
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("map", files), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.mapPicture, "map.png");
	EXPECT_EQ(dlc.levels[0].place.x, 1279);
	EXPECT_EQ(dlc.levels[0].description, "level_01");
	EXPECT_FALSE(dlc.levels[1].hasPlace);
	Replace(files["campaign.json"], "[1279, 959]", "[1280, 959]");
	EXPECT_FALSE(dlc.Load(Folder("outside", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("outside the picture"), std::string::npos) << Joined(errors);
	errors.clear();
	files["map.png"][22] = 2;
	EXPECT_FALSE(dlc.Load(Folder("small", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("1280 x 960"), std::string::npos) << Joined(errors);
	errors.clear();
	files["map.png"] = "GIF89a";
	EXPECT_FALSE(dlc.Load(Folder("gif", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("not a PNG"), std::string::npos) << Joined(errors);
	files["map.png"] = png;
	errors.clear();
	Replace(files["campaign.json"], ", \"place\": [1280, 959]", "");
	EXPECT_FALSE(dlc.Load(Folder("first", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("the first level has to be on the map"), std::string::npos) << Joined(errors);
}

TEST_F(DlcFiles, FrameAndLogo)
{
	const auto png = [](int width, int height)
	{
		std::string head("\x89PNG\r\n\x1A\n\0\0\0\x0DIHDR\0\0..\0\0..\x08\x06\0\0\0", 29);
		head[18] = (char)(width >> 8);
		head[19] = (char)width;
		head[22] = (char)(height >> 8);
		head[23] = (char)height;
		return head + "crc.";
	};
	Files files = SmallDlc();
	Replace(files["campaign.json"], "\"start\"", "\"map\": { \"picture\": \"map.png\", \"frame\": \"frame.png\" }, \"start\"");
	Replace(files["campaign.json"], "\"next\": \"02\"", "\"next\": \"02\", \"place\": [100, 100]");
	Replace(files["dlc.json"], "\"authors\"", "\"logo\": \"logo.png\", \"authors\"");
	files["map.png"] = png(1280, 960);
	files["frame.png"] = png(640, 480);
	files["logo.png"] = png(320, 26);
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("good", files), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.mapFrame, "frame.png");
	EXPECT_EQ(dlc.logo, "logo.png");
	files["frame.png"] = png(640, 400);
	files["logo.png"] = png(320, 27);
	EXPECT_FALSE(dlc.Load(Folder("wrong", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("640 x 480"), std::string::npos) << Joined(errors);
	EXPECT_NE(Joined(errors).find("320 x 26"), std::string::npos) << Joined(errors);
}

TEST_F(DlcFiles, PicturesOfTheLevel)
{
	std::string png("\x89PNG\r\n\x1A\n\0\0\0\x0DIHDR\0\0\0\x10\0\0\0\x10\x08\x06\0\0\0", 29);
	png += "crc.";
	Files files = SmallDlc();
	files["eye.png"] = files["open.png"] = png;
	const std::string looks = R"("pictures": { "mc2:mine": ["eye.png", "open.png"] }, "spell_looks": { "mc2:magic_mine": { "icon": ["eye.png", "open.png", "eye.png"], "level_icons": ["eye.png", "eye.png", "eye.png"], "name": "text:hello" } }, )";
	Replace(files["levels/01/level.json"], "\"map_type\"", looks + "\"map_type\"");
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("good", files), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.levels[0].pictures.at("mc2:mine"), (std::vector<std::string>{ "eye.png", "open.png" }));
	const DlcSpellLook& look = dlc.levels[0].spellLooks.at(23);
	EXPECT_EQ(look.icons, (std::vector<std::string>{ "eye.png", "open.png", "eye.png" }));
	EXPECT_EQ(look.levelIcons.size(), 3u);
	EXPECT_EQ(look.name, "hello");
	EXPECT_TRUE(dlc.levels[1].pictures.empty() && dlc.levels[1].spellLooks.empty());

	const std::pair<const char*, const char*> mistakes[] = {
		{ "\"mc2:mine\"", "\"mc2:goat\"" }, { "\"mc2:magic_mine\"", "\"mc2:mine\"" }, { "[\"eye.png\", \"eye.png\", ", "[" }, { "[\"eye.png\", \"open.png\", ", "[" }, { "text:hello", "text:nothing" }, { "eye.png", "no.png" },
	};
	int number = 0;
	for (const auto& mistake : mistakes)
	{
		Files wrong = files;
		Replace(wrong["levels/01/level.json"], mistake.first, mistake.second);
		errors.clear();
		EXPECT_FALSE(DlcData().Load(Folder("wrong" + std::to_string(number++), wrong), errors, warnings)) << mistake.first;
		EXPECT_EQ(errors.size(), 1u) << Joined(errors);
	}
}

TEST_F(DlcFiles, OwnThings)
{
	const auto png = [](char width) { return std::string("\x89PNG\r\n\x1A\n\0\0\0\x0DIHDR\0\0\0", 19) + width + std::string("\0\0\0\x20\x08\x06\0\0\0crc.", 13); };
	Files files = SmallDlc();
	files["eye.png"] = png('\x10');
	Replace(files["levels/01/level.json"], "\"map_type\"", R"("things": { "stone_eye": { "picture": "eye.png", "height": 1200 } }, "map_type")");
	Replace(files["levels/01/level.json"], "\"groups\": {", R"("groups": { "eyes": [{ "type": "stone_eye", "at": [10, 10] }], )");
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("good", files), errors, warnings)) << Joined(errors);
	ASSERT_EQ(dlc.levels[0].things.size(), 1u);
	const DlcThing& thing = dlc.levels[0].things[0];
	EXPECT_EQ(thing.type, dlc.id + ":stone_eye");
	EXPECT_EQ(dlc.levels[0].groups.at("eyes")[0].type, thing.type);
	EXPECT_EQ(thing.height, 1200);
	EXPECT_EQ(thing.pictureWidth, 16);
	EXPECT_EQ(thing.pictureHeight, 32);
	EXPECT_EQ(warnings.size(), 1u); // the frog is not in things

	const std::pair<const char*, const char*> mistakes[] = { { "1200", "12" }, { "eye.png", "no.png" } };
	int number = 0;
	for (const auto& mistake : mistakes)
	{
		Files wrong = files;
		Replace(wrong["levels/01/level.json"], mistake.first, mistake.second);
		errors.clear();
		EXPECT_FALSE(DlcData().Load(Folder("wrong" + std::to_string(number++), wrong), errors, warnings)) << mistake.first;
		EXPECT_EQ(errors.size(), 1u) << Joined(errors);
	}
}

TEST_F(DlcFiles, MenuMusic)
{
	Files files = SmallDlc();
	Replace(files["dlc.json"], "\"authors\"", "\"menu_music\": \"music/menu.ogg\", \"authors\"");
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	EXPECT_FALSE(dlc.Load(Folder("missing", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("music/menu.ogg is missing"), std::string::npos) << Joined(errors);
	files["music/menu.ogg"] = "ID3 something";
	errors.clear();
	EXPECT_FALSE(dlc.Load(Folder("other", files), errors, warnings));
	EXPECT_NE(Joined(errors).find("not an OGG or WAV"), std::string::npos) << Joined(errors);
	files["music/menu.ogg"] = "OggS and the rest";
	errors.clear();
	ASSERT_TRUE(dlc.Load(Folder("good", files), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.menuMusic, "music/menu.ogg");
}

TEST_F(DlcFiles, MoviesOfTheCampaign)
{
	const auto load = [&](const std::string& name, const std::string& movies, DlcData& dlc, std::string& messages)
	{
		Files files = SmallDlc();
		Replace(files["campaign.json"], "\"start\"", "\"movies\": { " + movies + " }, \"start\"");
		std::vector<std::string> errors, warnings;
		const bool loaded = dlc.Load(Folder(name, files), errors, warnings);
		messages = Joined(errors);
		return loaded;
	};
	DlcData dlc;
	std::string messages;
	ASSERT_TRUE(load("movies", "\"intro\": \"mc2:cut6\", \"before:01\": \"mc2:cut6\", \"after:02\": \"mc2:intro\"", dlc, messages)) << messages;
	EXPECT_EQ(dlc.movies.size(), 3u);
	EXPECT_EQ(dlc.movies["intro"], "mc2:cut6");
	EXPECT_EQ(dlc.movies["before:01"], "mc2:cut6");
	const struct { const char* movies; const char* message; } mistakes[] = {
		{ "\"before:01\": \"mc2:cut7\"", "there is no movie mc2:cut7" },
		{ "\"intro\": \"mc2:cut0\"", "there is no movie mc2:cut0" },
		{ "\"before:09\": \"mc2:cut6\"", "there is no level 09" },
		{ "\"during:01\": \"mc2:cut6\"", "before:<level> or after:<level> is expected" },
		{ "\"before\": \"mc2:cut6\"", "before:<level> or after:<level> is expected" },
	};
	int number = 0;
	for (const auto& mistake : mistakes)
	{
		DlcData bad;
		EXPECT_FALSE(load("movie" + std::to_string(number++), mistake.movies, bad, messages)) << mistake.movies;
		EXPECT_NE(messages.find(mistake.message), std::string::npos) << messages;
	}
}

TEST_F(DlcFiles, OwnMovie)
{
	const auto number = [](uint32_t value, int bytes)
	{
		std::string text;
		for (int i = 0; i < bytes; i++)
			text += (char)(value >> (8 * i));
		return text;
	};
	const auto chunk = [&](int type, const std::string& data) { return number((uint32_t)data.size() + 6, 4) + number(type, 2) + data; };
	const auto frame = [&](const std::string& data) { return number((uint32_t)data.size() + 16, 4) + number(0xf1fa, 2) + number(1, 2) + std::string(8, 0) + data; };
	const auto picture = [&](const std::string& second)
	{
		return number(12, 4) + number(0xaf12, 2) + number(4, 2) + number(320, 2) + number(200, 2) + frame(chunk(16, std::string(64000, 1))) + frame(second) + frame(chunk(13, "")) + frame(chunk(13, ""));
	};
	const std::string change = chunk(7, number(1, 2) + number(0x10000 - 199, 2) + number(2, 2) + std::string("\x10\xff" "ab" "\x04\x01" "cd", 8)); // the last line
	const std::string wave = "RIFF" + std::string(36, 0) + number(4, 4) + "wave";
	const auto entry = [&](int from, int size) { return std::string(18, 0) + number(from, 4) + number(0, 4) + number(size, 4) + number(0, 2); };
	const auto sounds = [&](int size)
	{
		std::string data = entry(0, 48) + entry(0, size) + wave, table;
		const uint32_t at = (uint32_t)data.size();
		for (int i = 0; i < 6; i++)
			data += number(i == 3 || i == 4, 2);
		for (int i = 0; i < 6; i++)
			data += i == 3 || i == 4 ? number(0, 4) + number(64, 4) + number(64, 4) + number(48, 4) : std::string(8, '\xff') + std::string(8, 0);
		return data + number(at, 4);
	};
	Files files = SmallDlc();
	Replace(files["campaign.json"], "\"start\"", "\"movies\": { \"intro\": \"movies/a\" }, \"start\"");
	files["movies/a/a.dat"] = picture(change);
	files["movies/a/s.dat"] = sounds(48);
	files["movies/a/movie.json"] = R"({ "picture": "a.dat", "sound": "s.dat", "music_loop": true, "music_duck": 0.4, "events": { "en": [[0, "E", 0], [0, "V", 0], [1, "S", 1], [2, "U", 0], [-1, "", 0]] }, "texts": { "en": ["Hello"] } })";
	DlcData dlc;
	std::vector<std::string> errors, warnings;
	ASSERT_TRUE(dlc.Load(Folder("good", files), errors, warnings)) << Joined(errors);
	EXPECT_EQ(dlc.movies["intro"], "movies/a");
	const DlcOwnMovie& movie = dlc.ownMovies["movies/a"];
	EXPECT_EQ(movie.picture, "movies/a/a.dat");
	EXPECT_TRUE(movie.musicLoop);
	EXPECT_EQ(movie.musicDuck, 0.4);
	ASSERT_EQ(movie.events.at("en").size(), 4u); // without the end
	EXPECT_EQ(movie.events.at("en")[2].key, 'S');
	EXPECT_EQ(movie.texts.at("en")[0], "Hello");

	const std::string json = files["movies/a/movie.json"];
	const auto with = [&](const std::string& from, const std::string& to) { std::string text = json; Replace(text, from, to); return text; };
	const struct { std::string file, text, message; } mistakes[] = {
		{ "a.dat", picture(change).substr(0, 64090), "not a movie of 320 x 200" },
		{ "a.dat", picture(chunk(16, "short")), "not a movie of 320 x 200" },
		{ "a.dat", picture(chunk(7, number(1, 2) + number(1, 2) + std::string("\xf0\x90" "ab", 4))), "not a movie of 320 x 200" }, // over the edge
		{ "a.dat", picture(chunk(7, number(1, 2) + number(0x10000 - 200, 2) + number(0, 2))), "not a movie of 320 x 200" }, // under the picture
		{ "a.dat", picture(chunk(4, number(2, 2) + std::string("\0\0", 2) + std::string(768, 0) + std::string("\0\1abc", 5))), "not a movie of 320 x 200" }, // 257 colours
		{ "a.dat", picture(chunk(15, std::string("\0\x7f", 2))), "not a movie of 320 x 200" },
		{ "a.dat", picture(chunk(12, std::string(8, 0))), "not a movie of 320 x 200" },
		{ "s.dat", sounds(49), "not a file of sounds" },
		{ "s.dat", "something", "not a file of sounds" },
		{ "movie.json", with("\"S\", 1", "\"S\", 2"), "whole number from 0 to 1" },
		{ "movie.json", with("\"U\", 0", "\"U\", 1"), "whole number from 0 to 0" },
		{ "movie.json", with("[2, \"U\"", "[4, \"U\""), "whole number from -1 to 3" },
		{ "movie.json", with("[2, \"U\"", "[0, \"U\""), "the frames must go up" },
		{ "movie.json", with("\"V\"", "\"B\""), "unknown letter B" },
		{ "movie.json", with("\"events\": { \"en\"", "\"events\": { \"de\""), "the default language" },
		{ "movie.json", with("\"S\", 1", "\"G\", 2"), "whole number from 0 to 1" },
		{ "movie.json", with("0.4", "1.5"), "must be a number from 0 to 1" },
		{ "movie.json", with("true", "1"), "must be true or false" },
		{ "movie.json", with("a.dat", "b.dat"), "movies/a/b.dat is missing" },
	};
	int count = 0;
	for (const auto& mistake : mistakes)
	{
		Files wrong = files;
		wrong["movies/a/" + mistake.file] = mistake.text;
		errors.clear();
		DlcData bad;
		EXPECT_FALSE(bad.Load(Folder("bad" + std::to_string(count), wrong), errors, warnings)) << count;
		EXPECT_NE(Joined(errors).find(mistake.message), std::string::npos) << count << ": " << Joined(errors);
		count++;
	}
}
