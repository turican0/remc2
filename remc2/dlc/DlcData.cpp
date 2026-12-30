#include "DlcData.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>

#include <nlohmann/json.hpp>

#include "DlcApi.h"

using Json = nlohmann::json;

const char* const DlcWizardNames[DlcWizardCount] = { "zanzamar", "nyphur", "rahn", "belix", "jark", "elyssia", "yragore", "prish" };

const std::vector<std::string> DlcSpells = {
	"mc2:fireball", "mc2:possess", "mc2:castle", "mc2:speed_up", "mc2:morph", "mc2:heal", "mc2:shield", "mc2:lightning", "mc2:rebound",
	"mc2:meteor", "mc2:teleport", "mc2:invisible", "mc2:beyond_sight", "mc2:steal_mana", "mc2:duel", "mc2:tremor", "mc2:crater", "mc2:earthquake",
	"mc2:volcano", "mc2:summon_army", "mc2:gravity_well", "mc2:whirlwind", "mc2:fools_mana", "mc2:magic_mine", "mc2:alliance", "mc2:cave_in",
};

namespace
{
	const std::set<std::string> knownFeatures = { "core" };

	bool IsName(const std::string& text) // the same letters as in the scripts
	{
		if (text.empty() || text.size() > 64)
			return false;
		return std::all_of(text.begin(), text.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; });
	}

	// One value of a JSON file with its place for the messages. A wrong value is reported and replaced by a default.
	class Node
	{
	public:
		Node(const Json* value, std::string place, std::vector<std::string>& errors) : m_value(value), m_place(std::move(place)), m_errors(errors) {}

		void Error(const std::string& message) const { m_errors.push_back(m_place + ": " + message); }
		explicit operator bool() const { return m_value != nullptr; }
		const Json& Raw() const { return *m_value; }

		bool Is(Json::value_t type, const char* what) const
		{
			if (!m_value)
				return false;
			if (m_value->type() != type)
				Error(std::string("must be ") + what);
			return m_value->type() == type;
		}

		// an object with these keys only
		bool Object(const std::set<std::string>& keys) const
		{
			if (!Is(Json::value_t::object, "an object { }"))
				return false;
			for (const auto& item : m_value->items())
				if (!keys.count(item.key()))
					Error("unknown key " + item.key());
			return true;
		}

		Node Find(const std::string& key) const
		{
			const bool found = m_value && m_value->is_object() && m_value->contains(key);
			return Node(found ? &(*m_value)[key] : nullptr, m_place + ": " + key, m_errors);
		}

		Node Need(const std::string& key) const
		{
			const Node node = Find(key);
			if (!node && m_value)
				Error("there is no " + key);
			return node;
		}

		std::vector<std::pair<std::string, Node>> Members(bool names = true) const
		{
			std::vector<std::pair<std::string, Node>> members;
			if (Is(Json::value_t::object, "an object { }"))
				for (const auto& item : m_value->items())
				{
					if (names && !IsName(item.key()))
						Error("wrong name " + item.key() + ", only letters, digits and _");
					members.emplace_back(item.key(), Node(&item.value(), m_place + ": " + item.key(), m_errors));
				}
			return members;
		}

		std::vector<Node> Items() const
		{
			std::vector<Node> items;
			if (Is(Json::value_t::array, "a list [ ]"))
				for (size_t i = 0; i < m_value->size(); i++)
					items.emplace_back(&(*m_value)[i], m_place + "[" + std::to_string(i) + "]", m_errors);
			return items;
		}

		std::string Text(const std::string& otherwise = "") const
		{
			return Is(Json::value_t::string, "a text") ? m_value->get<std::string>() : otherwise;
		}

		int Int(int least, int most, int otherwise) const
		{
			if (!m_value)
				return otherwise;
			const bool good = m_value->is_number_integer() &&
				(m_value->is_number_unsigned() ? m_value->get<uint64_t>() <= (uint64_t)INT32_MAX : m_value->get<int64_t>() >= INT32_MIN) &&
				m_value->get<int64_t>() >= least && m_value->get<int64_t>() <= most;
			if (!good)
				Error("must be a whole number from " + std::to_string(least) + " to " + std::to_string(most));
			return good ? m_value->get<int>() : otherwise;
		}

		DlcPoint Point(int most = 255) const
		{
			DlcPoint point;
			if (!m_value)
				return point;
			if (!m_value->is_array() || m_value->size() != 2)
				Error("must be a place [x, y]");
			else
			{
				const std::vector<Node> items = Items();
				point.x = items[0].Int(0, most, 0);
				point.y = items[1].Int(0, most, 0);
			}
			return point;
		}

		std::vector<DlcPoint> Points(size_t least) const
		{
			std::vector<DlcPoint> points;
			if (!Is(Json::value_t::array, "a list of places [[x, y], ...]"))
				return points;
			for (const Node& item : Items())
				points.push_back(item.Point());
			if (points.size() < least)
				Error("needs at least " + std::to_string(least) + " places");
			return points;
		}

	private:
		const Json* m_value;
		std::string m_place;
		std::vector<std::string>& m_errors;
	};

	uint32_t Number(const std::vector<uint8_t>& data, size_t at, int bytes)
	{
		uint32_t number = 0;
		for (int i = 0; i < bytes; i++)
			number |= (uint32_t)data[at + i] << (8 * i);
		return number;
	}

	constexpr int movieWidth = 320, movieHeight = 200, movieLargestFrame = 65536;

	// One chunk of a frame, checked by the way the game unpacks it, which itself trusts the data.
	bool GoodMovieChunk(const std::vector<uint8_t>& data, size_t at, size_t end, int type)
	{
		const auto left = [&](size_t bytes) { return bytes <= end - at; };
		if (type == 4) // 257260
		{
			if (!left(2))
				return false;
			int packets = (int)Number(data, at, 2), colour = 0;
			for (at += 2; packets > 0; packets--)
			{
				if (!left(2))
					return false;
				const int count = data[at + 1] ? data[at + 1] : 256;
				colour += data[at] + count;
				at += 2;
				if (colour > 256 || !left(3 * (size_t)count))
					return false;
				at += 3 * (size_t)count;
			}
			return true;
		}
		if (type == 7) // 257300
		{
			if (!left(2))
				return false;
			int lines = (int)Number(data, at, 2), y = 0;
			at += 2;
			while (lines > 0)
			{
				if (!left(2))
					return false;
				const int word = (int)Number(data, at, 2);
				at += 2;
				if ((word & 0xc000) == 0xc000)
				{
					y += 0x10000 - word;
					continue;
				}
				if (y >= movieHeight)
					return false;
				for (int packet = 0, x = 0; !(word & 0x8000) && packet < word; packet++)
				{
					if (!left(2))
						return false;
					const int count = (int8_t)data[at + 1];
					x += data[at] + 2 * std::abs(count);
					at += 2;
					const size_t bytes = count < 0 ? 2 : 2 * (size_t)count;
					if (!left(bytes) || x > movieWidth)
						return false;
					at += bytes;
				}
				y++;
				lines--;
			}
			return true;
		}
		if (type == 15) // 257540
		{
			for (int y = 0; y < movieHeight; y++)
			{
				if (!left(1))
					return false;
				at++;
				for (int x = 0; x < movieWidth;)
				{
					if (!left(1))
						return false;
					const int count = (int8_t)data[at++];
					const size_t bytes = count < 0 ? (size_t)-count : 1;
					x += std::abs(count);
					if (!count || !left(bytes) || x > movieWidth)
						return false;
					at += bytes;
				}
			}
			return true;
		}
		return type == 13 || (type == 16 && left((size_t)movieWidth * movieHeight));
	}

	// The number of frames, 0: not a movie the game can play.
	int MovieFrames(const std::vector<uint8_t>& data)
	{
		if (data.size() < 12 || Number(data, 4, 2) != 0xaf12 || Number(data, 8, 2) != movieWidth || Number(data, 10, 2) != movieHeight)
			return 0;
		const int frames = (int)Number(data, 6, 2);
		if (frames < 2 || frames > INT16_MAX)
			return 0;
		size_t at = 12;
		for (int frame = 0; frame < frames - 1; frame++)
		{
			if (data.size() - at < 16)
				return 0;
			const size_t size = Number(data, at, 4);
			if (size < 16 || size > movieLargestFrame || size > data.size() - at || Number(data, at + 4, 2) != 0xf1fa)
				return 0;
			size_t chunk = at + 16;
			for (int chunks = (int)Number(data, at + 6, 2); chunks > 0; chunks--)
			{
				if (at + size - chunk < 6)
					return 0;
				const size_t chunkSize = Number(data, chunk, 4);
				if (chunkSize < 6 || chunkSize > at + size - chunk || !GoodMovieChunk(data, chunk + 6, chunk + chunkSize, (int)Number(data, chunk + 4, 2)))
					return 0;
				chunk += chunkSize;
			}
			at += size;
		}
		return frames;
	}

	// The number of samples in each bank of a SOUND.DAT, empty: a wrong file.
	std::vector<int> SoundBanks(const std::vector<uint8_t>& data)
	{
		constexpr size_t header = 32, qualities = 6, first = 3, last = 4; // 822 and 811, 2654F0
		if (data.size() < 16 || data.size() > INT32_MAX)
			return {};
		size_t at = Number(data, data.size() - 4, 4);
		if (at > data.size() - 16)
			return {};
		const int count = (int16_t)Number(data, at + 2 * first, 2);
		for (size_t quality = 0; quality < qualities; quality++)
			if (const int banks = (int16_t)Number(data, at + 2 * quality, 2); quality >= first && quality <= last ? banks != count : banks > 0)
				return {};
		at += 2 * qualities;
		if (count < 1 || (data.size() - at) / (16 * qualities) < (size_t)count)
			return {};
		std::vector<int> samples;
		for (int bank = 0; bank < count; bank++)
			for (size_t quality = first; quality <= last; quality++)
			{
				const size_t entry = at + 16 * (qualities * bank + quality);
				const size_t names = Number(data, entry, 4), sounds = Number(data, entry + 4, 4), namesSize = Number(data, entry + 8, 4), soundsSize = Number(data, entry + 12, 4);
				if (names > data.size() || namesSize > data.size() - names || sounds > data.size() || soundsSize > data.size() - sounds || namesSize % header || namesSize < 2 * header || namesSize > 95 * header || soundsSize < 8)
					return {};
				for (size_t i = 1; i < namesSize / header; i++)
				{
					const size_t from = Number(data, names + header * i + 18, 4), size = Number(data, names + header * i + 26, 4);
					if (from > soundsSize || size > soundsSize - from || size < 44 || std::memcmp(&data[sounds + from], "RIFF", 4) != 0 || Number(data, sounds + from + 40, 4) > size - 44)
						return {};
				}
				const int here = (int)(namesSize / header) - 1;
				if (quality == first)
					samples.push_back(here);
				else if (samples.back() != here)
					return {};
			}
		return samples;
	}

	class Reader
	{
	public:
		Reader(DlcData& data, std::vector<std::string>& errors, std::vector<std::string>& warnings) : m_data(data), m_errors(errors), m_warnings(warnings) {}

		void Load()
		{
			Manifest();
			Texts();
			Dialogs();
			Campaign();
			CheckText("dlc.json: title", m_title, m_data.title);
			for (const char* folder : { "creatures/", "spells/", "projectiles/", "effects/", "environments/" })
				if (!m_data.package.Names(folder).empty())
					m_warnings.push_back(std::string(folder) + ": new things are not in this version of the game yet");
		}

	private:
		bool Has(const std::string& place, const std::string& name)
		{
			if (m_data.package.Has(name))
				return true;
			const std::string similar = m_data.package.Similar(name);
			m_errors.push_back(place + ": the file " + name + " is missing" + (similar.empty() ? "" : ", there is " + similar));
			return false;
		}

		// false: an error was reported
		bool Parse(const std::string& file, Json& json)
		{
			std::string text;
			if (!Has("DLC", file))
				return false;
			if (!m_data.package.ReadText(file, text) || text.size() > 16 * 1024 * 1024)
			{
				m_errors.push_back(file + ": cannot be read");
				return false;
			}
			// a key written twice would hide the first one
			std::vector<std::set<std::string>> keys;
			bool good = true;
			const auto check = [&](int depth, Json::parse_event_t event, Json& parsed)
			{
				if (event == Json::parse_event_t::object_start)
					keys.emplace_back();
				else if (event == Json::parse_event_t::object_end)
					keys.pop_back();
				else if (event == Json::parse_event_t::key && !keys.back().insert(parsed.get<std::string>()).second)
				{
					m_errors.push_back(file + ": the key " + parsed.get<std::string>() + " is there twice");
					good = false;
				}
				if (depth > 64)
					throw std::runtime_error("nested too deep");
				return true;
			};
			try
			{
				json = Json::parse(text, check);
			}
			catch (const Json::parse_error& error)
			{
				const size_t at = std::min(error.byte, text.size());
				std::string message = error.what();
				const size_t reason = message.find(": ");
				m_errors.push_back(file + ":" + std::to_string(1 + std::count(text.begin(), text.begin() + at, '\n')) + ": " +
					(reason == std::string::npos ? message : message.substr(reason + 2)));
				return false;
			}
			catch (const std::exception& error)
			{
				m_errors.push_back(file + ": " + error.what());
				return false;
			}
			return good;
		}

		// "text:name" must be in the texts; returns the name
		void CheckText(const std::string& place, const std::string& value, std::string& name)
		{
			if (value.empty())
				return;
			if (value.compare(0, 5, "text:") != 0)
			{
				m_errors.push_back(place + ": must be text:name of a text from texts/");
				return;
			}
			name = value.substr(5);
			NeedText(place, name);
		}

		void NeedText(const std::string& place, const std::string& name)
		{
			if (!m_data.texts[m_data.defaultLanguage].count(name))
				m_errors.push_back(place + ": the text " + name + " is not in texts/" + m_data.defaultLanguage + ".json");
		}

		void Sound(const std::string& place, const std::string& name)
		{
			std::vector<uint8_t> file;
			if (!Has(place, name) || !m_data.package.Read(name, file))
				return;
			const std::string start(file.begin(), file.begin() + (std::min<size_t>)(4, file.size()));
			if (start != "OggS" && start != "RIFF")
				m_errors.push_back(name + ": not an OGG or WAV file");
		}

		// the same on every system
		static bool IsFolderName(const std::string& name)
		{
			return IsName(name) && std::none_of(name.begin(), name.end(), [](char c) { return c >= 'A' && c <= 'Z'; }) && DlcPackage::NameError(name).empty();
		}

		void Manifest()
		{
			Json json;
			if (!Parse("dlc.json", json))
				return;
			const Node root(&json, "dlc.json", m_errors);
			if (!root.Object({ "format", "id", "version", "title", "authors", "game", "default_language", "save_folder", "logo", "menu_music", "requires" }))
				return;
			root.Need("format").Int(1, 1, 1);
			size_t known = m_errors.size();
			m_data.id = root.Need("id").Text();
			if (known == m_errors.size() && (!IsFolderName(m_data.id) || m_data.id == "mc1" || m_data.id == "mc2"))
				root.Error("wrong id " + m_data.id + ", only small letters, digits and _");
			m_data.saveFolder = m_data.id;
			if (const Node folder = root.Find("save_folder"))
			{
				known = m_errors.size();
				m_data.saveFolder = folder.Text();
				if (known == m_errors.size() && !IsFolderName(m_data.saveFolder))
					folder.Error("wrong name " + m_data.saveFolder + ", only small letters, digits and _");
			}
			m_data.version = root.Need("version").Text();
			m_title = root.Need("title").Text();
			if (const Node authors = root.Find("authors"))
				for (const Node& author : authors.Items())
					m_data.authors.push_back(author.Text());
			if (root.Need("game").Text("mc2") != "mc2")
				root.Error("game: only mc2 is supported");
			m_data.defaultLanguage = root.Need("default_language").Text();
			if (const Node logo = root.Find("logo"))
			{
				m_data.logo = logo.Text();
				const DlcPoint size = PictureSize("dlc.json: logo", m_data.logo);
				if (size.x > DlcLogoWidth || size.y > DlcLogoHeight)
					m_errors.push_back(m_data.logo + ": the logo may have at most " + std::to_string(DlcLogoWidth) + " x " + std::to_string(DlcLogoHeight) + " pixels");
			}
			if (const Node music = root.Find("menu_music"))
			{
				m_data.menuMusic = music.Text();
				Sound("dlc.json: menu_music", m_data.menuMusic);
			}
			if (const Node needed = root.Find("requires"))
				for (const Node& feature : needed.Items())
				{
					const std::string name = feature.Text("core");
					if (!knownFeatures.count(name))
						feature.Error("this version of the game does not know " + name);
				}
		}

		void Texts()
		{
			for (const std::string& file : m_data.package.Names("texts/"))
			{
				const std::string language = file.substr(6, file.rfind('.') - 6);
				if (file.size() < 5 || file.compare(file.size() - 5, 5, ".json") != 0 || !IsName(language))
				{
					m_errors.push_back(file + ": must be texts/<language>.json");
					continue;
				}
				Json json;
				if (!Parse(file, json))
					continue;
				for (const auto& item : Node(&json, file, m_errors).Members())
					m_data.texts[language][item.first] = item.second.Text();
			}
			if (!m_data.defaultLanguage.empty() && !m_data.texts.count(m_data.defaultLanguage))
				m_errors.push_back("dlc.json: default_language: the file texts/" + m_data.defaultLanguage + ".json is missing");
			// a mistake in a name would leave the text untranslated without a word
			for (const auto& language : m_data.texts)
				for (const auto& text : language.second)
					if (!m_data.texts[m_data.defaultLanguage].count(text.first))
						m_warnings.push_back("texts/" + language.first + ".json: " + text.first + " is not in the default language");
		}

		void Dialogs()
		{
			Json json;
			if (!m_data.package.Has("dialogs.json") || !Parse("dialogs.json", json))
				return;
			for (const auto& item : Node(&json, "dialogs.json", m_errors).Members())
			{
				const Node& node = item.second;
				if (!node.Object({ "speaker", "seconds", "portrait" }))
					continue;
				DlcDialog dialog;
				dialog.speaker = node.Need("speaker").Text();
				if (const Node seconds = node.Need("seconds"))
				{
					const double value = seconds.Raw().is_number() ? seconds.Raw().get<double>() : 0;
					if (!(value > 0 && value <= 600))
						seconds.Error("must be a number above 0, at most 600");
					else
						dialog.ticks = (int)std::ceil(value * Mcs::TicksPerSecond - 1e-6);
				}
				if (const Node portrait = node.Find("portrait"))
				{
					dialog.portrait = portrait.Text();
					Has("dialogs.json: " + item.first, dialog.portrait);
				}
				NeedText("dialogs.json: " + item.first, item.first);
				m_data.dialogs[item.first] = dialog;
			}
		}

		void Campaign()
		{
			Json json;
			if (!Parse("campaign.json", json))
				return;
			const Node root(&json, "campaign.json", m_errors);
			if (!root.Object({ "start", "map", "levels", "movies" }))
				return;
			DlcPoint size;
			const Node map = root.Find("map");
			if (map && map.Object({ "picture", "frame" }))
			{
				m_data.mapPicture = map.Need("picture").Text();
				size = PictureSize("campaign.json: map", m_data.mapPicture);
				if (size.x && (size.x != DlcMapWidth || size.y != DlcMapHeight))
					m_errors.push_back(m_data.mapPicture + ": the map has to have " + std::to_string(DlcMapWidth) + " x " + std::to_string(DlcMapHeight) + " pixels");
				if (const Node frame = map.Find("frame"))
				{
					m_data.mapFrame = frame.Text();
					const DlcPoint frameSize = PictureSize("campaign.json: map", m_data.mapFrame);
					if (frameSize.x && (frameSize.x != DlcFrameWidth || frameSize.y != DlcFrameHeight))
						m_errors.push_back(m_data.mapFrame + ": the frame has to have " + std::to_string(DlcFrameWidth) + " x " + std::to_string(DlcFrameHeight) + " pixels");
				}
			}
			const Node levels = root.Need("levels");
			if (!levels)
				return;
			const auto members = levels.Members();
			if (members.empty())
				levels.Error("there is no level");
			for (const auto& item : members)
			{
				DlcLevel level;
				level.name = item.first;
				const Node& node = item.second;
				if (node.Object({ "title", "description", "next", "place" }))
				{
					CheckText("campaign.json: levels: " + item.first + ": title", node.Need("title").Text(), level.title);
					if (const Node description = node.Find("description"))
						CheckText("campaign.json: levels: " + item.first + ": description", description.Text(), level.description);
					if (const Node next = node.Find("next"))
					{
						level.next = next.Text();
						if (!levels.Raw().contains(level.next))
							next.Error("there is no level " + level.next);
					}
					if (const Node place = node.Find("place"))
					{
						level.hasPlace = true;
						level.place = place.Point(INT16_MAX);
						if (!map)
							place.Error("the campaign has no map");
						else if (size.x && (level.place.x >= size.x || level.place.y >= size.y))
							place.Error("outside the picture of the map");
					}
				}
				if (map && !level.hasPlace && level.name == root.Need("start").Text())
					node.Error("place: the first level has to be on the map");
				Level(level);
				m_data.levels.push_back(std::move(level));
			}
			const std::string start = root.Need("start").Text();
			m_data.startLevel = std::max(0, m_data.FindLevel(start));
			if (!start.empty() && m_data.FindLevel(start) < 0)
				root.Error("start: there is no level " + start);
			if (const Node movies = root.Find("movies"))
			{
				static const std::set<std::string> known = { "mc2:intro", "mc2:cut1", "mc2:cut2", "mc2:cut3", "mc2:cut4", "mc2:cut5", "mc2:cut6" };
				for (const auto& item : movies.Members(false))
				{
					const size_t colon = item.first.find(':');
					const std::string when = item.first.substr(0, colon), name = item.second.Text();
					if (item.first != "intro" && ((when != "before" && when != "after") || colon == std::string::npos))
						item.second.Error("intro, before:<level> or after:<level> is expected");
					else if (item.first != "intro" && m_data.FindLevel(item.first.substr(colon + 1)) < 0)
						item.second.Error("there is no level " + item.first.substr(colon + 1));
					else if (known.count(name))
						m_data.movies[item.first] = name;
					else if (name.compare(0, 4, "mc2:") == 0)
						item.second.Error("there is no movie " + name);
					else
					{
						m_data.movies[item.first] = name;
						if (!m_data.ownMovies.count(name))
							Movie(name, m_data.ownMovies[name]);
					}
				}
			}
		}

		void Movie(const std::string& folder, DlcOwnMovie& movie)
		{
			const std::string file = folder + "/movie.json";
			Json json;
			if (!Parse(file, json))
				return;
			const Node root(&json, file, m_errors);
			if (!root.Object({ "picture", "sound", "music", "music_loop", "music_duck", "events", "texts" }))
				return;
			std::vector<uint8_t> data;
			int frames = 0;
			std::vector<int> banks;
			movie.picture = folder + "/" + root.Need("picture").Text();
			if (Has(file + ": picture", movie.picture) && m_data.package.Read(movie.picture, data) && (frames = MovieFrames(data)) == 0)
				m_errors.push_back(movie.picture + ": not a movie of 320 x 200 as INTRO/CUT1.DAT of the original game");
			if (const Node sound = root.Find("sound"))
			{
				movie.sound = folder + "/" + sound.Text();
				if (Has(file + ": sound", movie.sound) && m_data.package.Read(movie.sound, data) && (banks = SoundBanks(data)).empty())
					m_errors.push_back(movie.sound + ": not a file of sounds as SOUND/SOUND.DAT of the original game");
			}
			if (const Node music = root.Find("music"))
			{
				movie.music = folder + "/" + music.Text();
				Sound(file + ": music", movie.music);
			}
			if (const Node loop = root.Find("music_loop"); loop.Is(Json::value_t::boolean, "true or false"))
				movie.musicLoop = loop.Raw().get<bool>();
			if (const Node duck = root.Find("music_duck"))
			{
				const double value = duck.Raw().is_number() ? duck.Raw().get<double>() : -1;
				if (value < 0 || value > 1)
					duck.Error("must be a number from 0 to 1");
				else
					movie.musicDuck = value;
			}
			if (const Node texts = root.Find("texts"))
				for (const auto& language : texts.Members())
					for (const Node& line : language.second.Items())
						movie.texts[language.first].push_back(line.Text());
			if (!frames || (!movie.sound.empty() && banks.empty()))
				return;
			for (const auto& language : root.Need("events").Members())
			{
				auto& events = movie.events[language.first];
				int bank = -1, last = 0;
				for (const Node& item : language.second.Items())
				{
					const std::vector<Node> parts = item.Items();
					if (parts.size() != 3)
					{
						item.Error("must be [frame, letter, number]");
						continue;
					}
					const int frame = parts[0].Int(-1, frames - 1, 0);
					const std::string key = parts[1].Text();
					if (frame < 0) // the end of the table in the original game
						break;
					if (frame < last)
						item.Error("the frames must go up");
					last = frame;
					int most = INT16_MAX;
					if (key.size() != 1 || std::string("AEFGHMOPRSTUVWXY").find(key[0]) == std::string::npos)
						item.Error("unknown letter " + key);
					else if (key == "E")
						most = (int)banks.size() - 1;
					else if (key == "U")
						most = (int)movie.texts[language.first].size() - 1;
					else if (std::string("FGHOPRST").find(key[0]) != std::string::npos)
						most = bank < 0 ? 0 : banks[bank];
					const int index = parts[2].Int(0, most, 0);
					if (key == "E" && most >= 0)
						bank = index;
					events.push_back({ frame, key.empty() ? ' ' : key[0], index });
				}
			}
			if (!movie.events.count(m_data.defaultLanguage))
				m_errors.push_back(file + ": events: there is no " + m_data.defaultLanguage + ", the default language");
		}

		DlcPoint PictureSize(const std::string& place, const std::string& name)
		{
			DlcPoint size;
			std::vector<uint8_t> data;
			if (name.empty() || !Has(place, name))
				return size;
			static const uint8_t head[] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n', 0, 0, 0, 13, 'I', 'H', 'D', 'R' };
			if (!m_data.package.Read(name, data) || data.size() < 33 || memcmp(data.data(), head, sizeof(head)) != 0)
			{
				m_errors.push_back(name + ": is not a PNG picture");
				return size;
			}
			const auto get = [&data](size_t at) { return (uint32_t)data[at] << 24 | (uint32_t)data[at + 1] << 16 | (uint32_t)data[at + 2] << 8 | (uint32_t)data[at + 3]; };
			if (get(16) == 0 || get(20) == 0 || get(16) > 8192 || get(20) > 8192)
				m_errors.push_back(name + ": the picture may have at most 8192 x 8192 pixels");
			else
				size = { (int)get(16), (int)get(20) };
			return size;
		}

		void Level(DlcLevel& level)
		{
			const std::string folder = "levels/" + level.name + "/";
			Json json;
			if (Parse(folder + "level.json", json))
				LevelJson(level, Node(&json, folder + "level.json", m_errors));
			if (!Has("DLC", folder + "level.mcs"))
				return;
			std::vector<Mcs::Error> errors;
			level.script = Mcs::Compile(folder + "level.mcs", [this](const std::string& path, std::string& text) { return m_data.package.ReadText(path, text); },
				DlcApi(), Mcs::Kind::Level, errors);
			for (const Mcs::Error& error : errors)
				m_errors.push_back(error.Text());
			if (level.script)
				CheckNames(level);
		}

		void LevelJson(DlcLevel& level, const Node& root)
		{
			if (!root.Object({ "map_type", "terrain", "player", "wizards", "markers", "regions", "walls", "groups", "pictures", "things", "spell_looks" }))
				return;
			level.mapType = root.Need("map_type").Text("day");
			if (level.mapType != "day" && level.mapType != "night" && level.mapType != "cave")
				root.Error("map_type: " + level.mapType + " is not day, night or cave; own environments are not in this version of the game yet");
			const Node terrain = root.Need("terrain");
			if (terrain && terrain.Object({ "generator", "cave_height", "land", "rooms", "spikes", "sunk" }))
			{
				if (const Node height = terrain.Find("cave_height"))
				{
					level.caveHeight = height.Int(0, 255, 0);
					if (level.mapType != "cave")
						height.Error("is only for caves");
				}
				Generator(level.generator, terrain.Need("generator"));
			}
			const Node player = root.Need("player");
			if (player && player.Object({ "start", "spells", "spell_level" }))
			{
				level.start = player.Need("start").Point();
				const std::string spells = player.Need("spells").Text("all");
				level.allSpells = spells == "all";
				if (spells != "all" && spells != "none")
					player.Error("spells: must be \"all\" or \"none\"");
				level.spellLevel = player.Find("spell_level").Int(1, 3, 1);
			}
			if (const Node wizards = root.Find("wizards"))
			{
				if (const Node all = wizards.Find("default")) // for the wizards without own values
				{
					Wizard(level.wizards[0], all);
					std::fill(std::begin(level.wizards), std::end(level.wizards), level.wizards[0]);
				}
				for (const auto& item : wizards.Members())
				{
					const auto known = std::find(std::begin(DlcWizardNames) + 1, std::end(DlcWizardNames), item.first);
					if (known != std::end(DlcWizardNames))
						Wizard(level.wizards[known - std::begin(DlcWizardNames)], item.second);
					else if (item.first != "default")
						wizards.Error("there is no wizard " + item.first);
				}
			}
			if (const Node markers = root.Find("markers"))
				for (const auto& item : markers.Members())
					level.markers[item.first] = item.second.Point();
			if (const Node regions = root.Find("regions"))
				for (const auto& item : regions.Members())
					Region(level.regions[item.first], item.second);
			if (const Node walls = root.Find("walls"))
				for (const auto& item : walls.Members())
					Wall(level.walls[item.first], item.second);
			if (const Node things = root.Find("things"))
				for (const auto& item : things.Members())
				{
					if (!item.second.Object({ "picture", "height" }))
						continue;
					const Node picture = item.second.Need("picture");
					std::string type = m_data.id + ":" + item.first;
					for (const std::string& one : Texts(picture))
					{
						DlcThing& thing = level.things.emplace_back();
						thing.type = std::move(type);
						type.clear();
						thing.picture = one;
						thing.height = item.second.Find("height").Int(16, 8000, thing.height);
						const DlcPoint size = PictureSize("levels/" + level.name + "/level.json: things", thing.picture);
						thing.pictureWidth = size.x;
						thing.pictureHeight = size.y;
						if (size.x > 256 || size.y > 256)
							m_errors.push_back(thing.picture + ": the picture of a thing may have at most 256 x 256 pixels");
					}
					if (!type.empty())
						picture.Error("must be a picture or a list of pictures");
				}
			if (const Node groups = root.Find("groups"))
				for (const auto& item : groups.Members())
				{
					std::vector<DlcGroupItem>& group = level.groups[item.first];
					for (const Node& node : item.second.Items())
						Item(group, level, node);
				}
			const std::string file = "levels/" + level.name + "/level.json";
			size_t count = 0;
			if (const Node pictures = root.Find("pictures"))
			{
				for (const auto& item : pictures.Members(false))
				{
					if (item.first != "mc2:mine")
					{
						pictures.Error("this version of the game can not change the picture of " + item.first);
						continue;
					}
					std::vector<std::string>& files = level.pictures[item.first];
					files = Texts(item.second);
					for (const std::string& one : files)
						PictureSize(file + ": pictures", one);
					count += files.size();
				}
			}
			if (count + level.things.size() > DlcMostPictures)
				root.Error("a level may have at most " + std::to_string(DlcMostPictures) + " pictures of things");
			if (const Node looks = root.Find("spell_looks"))
				for (const auto& item : looks.Members(false))
				{
					const auto known = std::find(DlcSpells.begin(), DlcSpells.end(), item.first);
					if (known == DlcSpells.end())
					{
						looks.Error("there is no spell " + item.first);
						continue;
					}
					if (!item.second.Object({ "icon", "level_icons", "name" }))
						continue;
					DlcSpellLook look;
					const auto pictures = [&](const Node& node, std::vector<std::string>& to)
					{
						for (const Node& one : node.Items())
						{
							to.push_back(one.Text());
							PictureSize(file + ": spell_looks", to.back());
						}
						if (to.size() != 3)
							node.Error("must be three pictures, of the levels of the spell");
					};
					if (const Node icon = item.second.Find("icon"))
					{
						if (icon.Raw().is_array())
							pictures(icon, look.icons);
						else
							PictureSize(file + ": spell_looks", look.icons.emplace_back(icon.Text()));
					}
					if (const Node icons = item.second.Find("level_icons"))
						pictures(icons, look.levelIcons);
					if (const Node name = item.second.Find("name"))
						CheckText(file + ": spell_looks", name.Text(), look.name);
					level.spellLooks[(int)(known - DlcSpells.begin())] = look;
				}
			if (const Node land = terrain.Find("land"))
				for (const Node& item : land.Items())
				{
					if (!item.Object({ "in", "height", "shore" }))
						continue;
					DlcAddedLand added;
					added.region = item.Need("in").Text();
					added.height = item.Need("height").Int(1, 196, 1);
					added.shore = item.Find("shore").Int(1, 64, 12);
					if (!level.regions.count(added.region))
						item.Error("in: there is no region " + added.region);
					else
						level.land.push_back(added);
				}
			if (const Node rooms = terrain.Find("rooms"))
			{
				if (level.mapType != "cave")
					rooms.Error("is only for caves");
				for (const Node& item : rooms.Items())
				{
					if (!item.Object({ "in", "floor", "ceiling", "rough" }))
						continue;
					DlcRoom room;
					room.region = item.Need("in").Text();
					room.floor = item.Need("floor").Int(0, 240, 1);
					room.ceiling = item.Need("ceiling").Int(1, 250, 250);
					room.rough = item.Find("rough").Int(0, 8, 2);
					if (room.ceiling - room.floor < 8)
						item.Error("the ceiling must be at least 8 above the floor");
					if (!level.regions.count(room.region))
						item.Error("in: there is no region " + room.region);
					else
						level.rooms.push_back(room);
				}
			}
			if (const Node spikes = terrain.Find("spikes"))
			{
				if (level.rooms.empty())
					spikes.Error("need rooms");
				for (const Node& item : spikes.Items())
				{
					if (!item.Object({ "at", "radius", "floor", "ceiling" }))
						continue;
					DlcSpike spike;
					spike.radius = item.Need("radius").Int(1, 16, 1);
					spike.floor = item.Find("floor").Int(0, 250, 0);
					spike.ceiling = item.Find("ceiling").Int(0, 250, 0);
					const Node at = item.Need("at");
					if (!at)
						continue;
					const bool more = at.Raw().is_array() && !at.Raw().empty() && at.Raw()[0].is_array();
					for (const DlcPoint& point : more ? at.Points(1) : std::vector<DlcPoint>{ at.Point() })
					{
						spike.at = point;
						level.spikes.push_back(spike);
					}
				}
			}
			if (const Node sunk = terrain.Find("sunk"))
				for (const auto& item : sunk.Members())
				{
					DlcSunk& land = level.sunk[item.first];
					std::vector<std::string>& except = land.except;
					const bool good = item.second.Object({ "except", "around" });
					if (good && item.second.Find("around"))
					{
						land.hasAround = true;
						land.around = item.second.Find("around").Point();
						if (item.second.Find("except"))
							item.second.Error("has except and around, the land that moves must be all under the sea");
					}
					const Node regions = good ? item.second.Find("except") : Node(nullptr, "", m_errors);
					if (regions)
						for (const Node& region : regions.Items())
						{
							except.push_back(region.Text());
							if (!level.regions.count(except.back()))
								region.Error("there is no region " + except.back());
						}
				}
			if (level.sunk.size() > 1)
				terrain.Error("sunk: a level can have only one land");
		}

		void Generator(DlcGenerator& generator, const Node& node)
		{
			if (!node || !node.Object({ "seed", "offset", "raise", "gnarl", "rivers", "river_height", "high_height", "high_slope", "low_height", "low_slope", "steep_slope", "flat_slope" }))
				return;
			generator.seed = node.Need("seed").Int(0, 65535, 0);
			generator.raise = node.Need("raise").Int(-32768, 32767, 0);
			generator.gnarl = node.Need("gnarl").Int(0, 65535, 0);
			struct Item { const char* key; int& value; int most; };
			for (const Item& item : { Item{ "offset", generator.offset, 65535 }, { "rivers", generator.river, 1000 }, { "river_height", generator.lriver, 255 },
				{ "high_height", generator.source, 255 }, { "high_slope", generator.rkSte, 255 }, { "low_height", generator.snFlt, 255 },
				{ "low_slope", generator.bhLin, 255 }, { "steep_slope", generator.bhFlt, 255 }, { "flat_slope", generator.snLin, 255 } })
				item.value = node.Find(item.key).Int(0, item.most, item.value);
		}

		void Region(DlcRegion& region, const Node& node)
		{
			if (!node.Object({ "circle", "rect", "polygon" }))
				return;
			if (node.Raw().size() != 1)
			{
				node.Error("needs one of circle, rect, polygon");
				return;
			}
			if (const Node circle = node.Find("circle"))
			{
				const std::vector<Node> items = circle.Items();
				if (items.size() != 3)
					circle.Error("must be [x, y, radius]");
				else
				{
					region.points.push_back({ items[0].Int(0, 255, 0), items[1].Int(0, 255, 0) });
					region.radius = items[2].Int(1, 127, 1);
				}
			}
			else if (const Node rect = node.Find("rect"))
			{
				region.shape = DlcRegion::Shape::Rect;
				const std::vector<Node> items = rect.Items();
				if (items.size() != 4)
					rect.Error("must be [x1, y1, x2, y2]");
				else
				{
					region.points.push_back({ items[0].Int(0, 255, 0), items[1].Int(0, 255, 0) });
					region.points.push_back({ items[2].Int(0, 255, 0), items[3].Int(0, 255, 0) });
				}
			}
			else
			{
				region.shape = DlcRegion::Shape::Polygon;
				region.points = node.Find("polygon").Points(3);
			}
		}

		void Wall(DlcWall& wall, const Node& node)
		{
			if (!node.Object({ "lines", "height" }))
				return;
			wall.height = node.Find("height").Int(1, 255, wall.height);
			if (const Node lines = node.Need("lines"))
				for (const Node& line : lines.Items())
					wall.lines.push_back(line.Points(2));
		}

		void Wizard(DlcWizard& wizard, const Node& node)
		{
			if (!node.Object({ "spells", "spell_level", "aggression", "perception", "reflexes", "life" }))
				return;
			if (const Node spells = node.Find("spells"))
			{
				if (spells.Raw().is_string())
				{
					const std::string text = spells.Text();
					wizard.spells = text == "all" ? 0xffffffff : 0;
					if (text != "all" && text != "none")
						spells.Error("must be \"all\", \"none\" or a list of spells");
				}
				else
				{
					wizard.spells = 0;
					for (const Node& spell : spells.Items())
					{
						const auto known = std::find(DlcSpells.begin(), DlcSpells.end(), spell.Text());
						if (known == DlcSpells.end())
							spell.Error("there is no spell " + spell.Text());
						else
							wizard.spells |= 1u << (known - DlcSpells.begin());
					}
				}
			}
			wizard.aggression = node.Find("aggression").Int(0, 255, wizard.aggression);
			wizard.perception = node.Find("perception").Int(0, 255, wizard.perception);
			wizard.reflexes = node.Find("reflexes").Int(0, 255, wizard.reflexes);
			wizard.life = node.Find("life").Int(1, 1000, wizard.life);
			wizard.spellLevel = node.Find("spell_level").Int(1, 3, wizard.spellLevel);
		}

		void Item(std::vector<DlcGroupItem>& group, const DlcLevel& level, const Node& node)
		{
			if (!node.Object({ "type", "at", "in", "count", "name", "yaw", "to", "mana", "height", "spell" }))
				return;
			DlcGroupItem item;
			item.type = node.Need("type").Text("mc2:");
			const size_t colon = item.type.find(':');
			const std::string source = colon == std::string::npos ? m_data.id : item.type.substr(0, colon);
			if (source != "mc2" && source != "mc1" && source != m_data.id)
				node.Error("type: " + item.type + ": there is no " + source);
			if (colon == std::string::npos)
				item.type = m_data.id + ":" + item.type;
			const bool own = std::any_of(level.things.begin(), level.things.end(), [&](const DlcThing& thing) { return thing.type == item.type; });
			if (source == m_data.id && !own)
				m_warnings.push_back("levels/" + level.name + "/level.json: there is no " + item.type + " in things, new creatures are not in this version of the game yet");
			if (node.Find("at") && !node.Find("in"))
			{
				const Node at = node.Find("at");
				if (at.Raw().is_array() && !at.Raw().empty() && at.Raw()[0].is_array())
					item.at = at.Points(1);
				else
					item.at.push_back(at.Point());
				if (node.Find("count"))
					node.Error("count belongs to in, at has a list of places");
			}
			else if (node.Find("in") && !node.Find("at"))
			{
				item.region = node.Find("in").Text();
				item.count = node.Find("count").Int(1, 200, 1);
				if (!level.regions.count(item.region))
					node.Error("in: there is no region " + item.region);
			}
			else
				node.Error("needs at or in");
			item.name = node.Find("name").Text();
			item.yaw = node.Find("yaw").Int(0, 2047, 0);
			if (const Node to = node.Find("to"))
			{
				item.hasTarget = true;
				item.target = to.Point();
			}
			if (const Node mana = node.Find("mana"))
			{
				item.mana = mana.Int(1, 100000000, item.mana);
				if (item.type != "mc2:volcano")
					mana.Error("is only for mc2:volcano");
			}
			if (item.type == "mc2:spell")
			{
				const Node spell = node.Need("spell");
				const auto known = std::find(DlcSpells.begin(), DlcSpells.end(), spell.Text());
				if (known == DlcSpells.end())
					spell.Error("there is no spell " + spell.Text());
				else
					item.spell = (int)(known - DlcSpells.begin());
			}
			else if (const Node spell = node.Find("spell"))
				spell.Error("is only for mc2:spell");
			if (const Node height = node.Find("height"))
			{
				item.height = height.Int(0, 8000, 0);
				if (item.type != "mc2:fire" && item.type != "mc2:bonfire" && item.type != "mc2:smoke" && item.type != "mc2:black_smoke")
					height.Error("is only for fire and smoke");
			}
			group.push_back(std::move(item));
		}

		static std::vector<std::string> Texts(const Node& node) // one or a list
		{
			std::vector<std::string> texts;
			if (node && node.Raw().is_array())
				for (const Node& one : node.Items())
					texts.push_back(one.Text());
			else if (node)
				texts.push_back(node.Text());
			return texts;
		}

		// Names written in the script directly: a mistake is found now and not in the middle of the game.
		void CheckNames(const DlcLevel& level)
		{
			enum class What { Dialog, Text, Group, Wall, Marker, Sunk, Region, Sound };
			static const std::map<std::string, What> functions = {
				{ "say", What::Dialog }, { "tell", What::Dialog }, { "spawn", What::Group }, { "dead", What::Group }, { "alive", What::Group }, { "group", What::Group },
				{ "walls.open", What::Wall }, { "walls.close", What::Wall }, { "marker", What::Marker }, { "terrain.raise", What::Sunk }, { "terrain.sink", What::Sunk },
				{ "in_region", What::Region }, { "objective.set", What::Text }, { "sound", What::Sound } };
			for (const Mcs::Function& function : level.script->functions)
				for (size_t i = 0; i < function.code.size(); i++)
				{
					const Mcs::Instruction& call = function.code[i];
					if ((call.op != Mcs::Op::CallApi && call.op != Mcs::Op::CallMethod) || (size_t)call.b > i || call.b < 1)
						continue;
					const auto known = functions.find(call.op == Mcs::Op::CallApi ? DlcApi().functions[call.a].name : DlcApi().methods[call.a].name);
					size_t start = i; // of the arguments
					int arguments = call.b;
					for (; arguments && start; start--)
					{
						const Mcs::Op op = function.code[start - 1].op;
						if (op == Mcs::Op::Const || op == Mcs::Op::LoadLocal || op == Mcs::Op::LoadGlobal || op == Mcs::Op::LoadValue)
							arguments--;
						else if (op != Mcs::Op::GetProperty)
							break;
					}
					const Mcs::Instruction& first = function.code[start];
					if (known == functions.end() || arguments || first.op != Mcs::Op::Const || level.script->constants[first.a].type != Mcs::Type::Text)
						continue;
					const std::string& name = *level.script->constants[first.a].text;
					const char* missing = nullptr;
					switch (known->second)
					{
					case What::Dialog: missing = m_data.dialogs.count(name) ? nullptr : "line in dialogs.json"; break;
					case What::Text: missing = m_data.texts[m_data.defaultLanguage].count(name) ? nullptr : "text in the default language"; break;
					case What::Group: missing = level.groups.count(name) ? nullptr : "group in level.json"; break;
					case What::Wall: missing = level.walls.count(name) ? nullptr : "wall in level.json"; break;
					case What::Marker: missing = level.markers.count(name) ? nullptr : "marker in level.json"; break;
					case What::Sunk: missing = level.sunk.count(name) ? nullptr : "sunk land in level.json"; break;
					case What::Sound: missing = m_data.package.Has("sounds/" + name + ".ogg") || m_data.package.Has("sounds/" + name + ".wav") ? nullptr : "OGG or WAV in sounds/"; break;
					case What::Region: missing = level.regions.count(name) ? nullptr : "region in level.json"; break;
					}
					if (missing)
						m_errors.push_back(level.script->files[function.file] + ":" + std::to_string(call.line) + ": there is no " + missing + " with the name " + name);
				}
		}

		DlcData& m_data;
		std::vector<std::string>& m_errors;
		std::vector<std::string>& m_warnings;
		std::string m_title;
	};
}

DlcPoint DlcRegion::Middle() const
{
	DlcPoint sum;
	for (const DlcPoint& point : points)
	{
		sum.x += point.x;
		sum.y += point.y;
	}
	const int count = std::max(1, (int)points.size());
	return { sum.x / count, sum.y / count };
}

bool DlcData::Load(const std::string& path, std::vector<std::string>& errors, std::vector<std::string>& warnings)
{
	*this = DlcData();
	std::string error;
	if (!package.Open(path, error))
	{
		errors.push_back(error);
		return false;
	}
	Reader(*this, errors, warnings).Load();
	return errors.empty();
}

int DlcData::FindLevel(const std::string& name) const
{
	for (size_t i = 0; i < levels.size(); i++)
		if (levels[i].name == name)
			return (int)i;
	return -1;
}

std::string DlcData::Text(const std::string& name, const std::string& language) const
{
	for (const std::string& from : { language, defaultLanguage })
	{
		const auto list = texts.find(from);
		if (list == texts.end())
			continue;
		const auto text = list->second.find(name);
		if (text != list->second.end())
			return text->second;
	}
	return name;
}
