#include "DlcPlay.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "DlcApi.h"
#include "../engine/Basic.h"
#include "../engine/Castle.h"
#include "../engine/Effects.h"
#include "../engine/Events.h"
#include "../engine/EventsFunctions.h"
#include "../engine/Level.h"
#include "../engine/Player.h"
#include "../engine/Sound.h"
#include "../engine/Spells.h"
#include "../engine/Terrain.h"
#include "../engine/engine_support.h"
#include "../engine/read_config.h"
#include "../portability/Config.h"
#include "../portability/port_sdl_sound.h"
#include "../utilities/Maths.h"

using namespace Mcs;

namespace
{
	constexpr int firstEntity = 1, lastEntity = 999;
	constexpr int lineGap = 10; // ticks between two texts
	constexpr int wizardRoom = 60; // free entities a new wizard needs, each spell is one
	constexpr int spheresAtOnce = 3; // of a volcano in a tick, as 213CF0
	constexpr int freePlaces = 200; // entities a volcano leaves for the others
	constexpr int largestSphere = 36768; // DB538, more does not show
	constexpr int onGround = 96; // height of the things that move with the land
	constexpr int objectiveTicks = 200; // its text stays on the screen, as 23A820
	constexpr int nearTiles = 2, followTiles = 3, guardTiles = 6, fleeTiles = 24; // distances of the orders

	struct EntityType { const char* name; uint8_t type, model, building = 0; }; // building: index in BUILD0-0.DAT
	constexpr EntityType entityTypes[] = {
		{ "mc2:dragon", 5, 0 }, { "mc2:goat", 5, 1 }, { "mc2:bee", 5, 2 }, { "mc2:worm", 5, 3 }, { "mc2:archer", 5, 4 },
		{ "mc2:skeleton", 5, 9 }, { "mc2:emu", 5, 10 }, { "mc2:builder", 5, 12 }, { "mc2:villager", 5, 13 }, { "mc2:trader", 5, 14 },
		{ "mc2:wyvern", 5, 16 }, { "mc2:manticore", 5, 17 }, { "mc2:sentinel", 5, 18 }, { "mc2:firefly", 5, 19 }, { "mc2:spider", 5, 20 },
		{ "mc2:devil", 5, 21 }, { "mc2:moon_dweller", 5, 23 }, { "mc2:cymmerian", 5, 25 }, { "mc2:zombie", 5, 26 }, { "mc2:hydra", 5, 27 },
		{ "mc2:portal", 10, 34 }, { "mc2:exit", 14, 3 }, { "mc2:castle", 3, 2 }, { "mc2:wizard", 3, 1 }, { "mc2:volcano", 10, 9 },
		{ "mc2:tree", 2, 0 }, { "mc2:standing_stone", 2, 1 }, { "mc2:dolmen", 2, 2 }, { "mc2:statue", 2, 3 }, { "mc2:barrel", 2, 7 }, { "mc2:vase", 2, 8 },
		{ "mc2:fire", 10, 6 }, { "mc2:bonfire", 10, 6 }, { "mc2:explosion", 10, 1 }, { "mc2:smoke", 10, 59 }, { "mc2:black_smoke", 10, 60 },
		{ "mc2:tent", 10, 45, 22 }, { "mc2:large_tent", 10, 45, 19 }, { "mc2:cottage", 10, 45, 26 }, { "mc2:house", 10, 45, 29 },
		{ "mc2:large_house", 10, 45, 30 }, { "mc2:longhouse", 10, 45, 31 }, { "mc2:round_house", 10, 45, 42 }, { "mc2:tower_house", 10, 45, 50 },
		{ "mc2:church", 10, 45, 39 }, { "mc2:gatehouse", 10, 45, 33 }, { "mc2:monastery", 10, 45, 34 }, { "mc2:cathedral", 10, 45, 43 },
		{ "mc2:temple", 10, 45, 40 }, { "mc2:obelisk", 10, 45, 37 }, { "mc2:marble_tower", 10, 45, 53 }, { "mc2:marble_wall_x", 10, 45, 52 },
		{ "mc2:marble_wall_y", 10, 45, 51 }, { "mc2:stone_towers", 10, 45, 23 }, { "mc2:burnt_towers", 10, 45, 24 }, { "mc2:ruined_tower", 10, 45, 28 },
		{ "mc2:ruins", 10, 45, 49 }, { "mc2:mound", 10, 45, 57 }, { "mc2:sand_heap", 10, 45, 75 }, { "mc2:rock", 10, 45, 71 },
	};

	const EntityType* FindType(const std::string& name)
	{
		for (const EntityType& type : entityTypes)
			if (name == type.name)
				return &type;
		return nullptr;
	}

	const std::string& TextOf(const Value& value, const char* what)
	{
		if (value.type != Type::Text)
			throw ScriptError{ std::string(what) + " must be a text, not " + TypeName(value.type) };
		return *value.text;
	}

	int IntOf(const Value& value, const char* what)
	{
		if (value.type != Type::Int)
			throw ScriptError{ std::string(what) + " must be an integer, not " + TypeName(value.type) };
		return value.x;
	}

	class Bytes // of a saved game
	{
	public:
		explicit Bytes(std::vector<uint8_t>& data) : m_data(data) {}
		void Number(uint32_t value) { for (int i = 0; i < 4; i++) m_data.push_back((uint8_t)(value >> 8 * i)); }
		void Text(const std::string& text) { Number((uint32_t)text.size()); m_data.insert(m_data.end(), text.begin(), text.end()); }
		void Block(const std::vector<uint8_t>& block) { Number((uint32_t)block.size()); m_data.insert(m_data.end(), block.begin(), block.end()); }
	private:
		std::vector<uint8_t>& m_data;
	};

	class SavedBytes
	{
	public:
		explicit SavedBytes(const std::vector<uint8_t>& data) : m_data(data) {}
		uint32_t Number()
		{
			uint32_t value = 0;
			for (int i = 0; i < 4; i++)
				value |= (uint32_t)Next() << 8 * i;
			return value;
		}
		std::vector<uint8_t> Block()
		{
			const uint32_t size = Number();
			if (size > m_data.size() - m_at)
			{
				good = false;
				return {};
			}
			m_at += size;
			return std::vector<uint8_t>(m_data.begin() + (m_at - size), m_data.begin() + m_at);
		}
		std::string Text() { const std::vector<uint8_t> block = Block(); return std::string(block.begin(), block.end()); }
		bool good = true;
	private:
		uint8_t Next()
		{
			if (m_at < m_data.size())
				return m_data[m_at++];
			good = false;
			return 0;
		}
		const std::vector<uint8_t>& m_data;
		size_t m_at = 0;
	};
}

bool DlcPlayable(const std::string& type) { return FindType(type) != nullptr; }

// The codes of the extended fonts (tools/makeczmc2), the western ones are of the code page 437.
std::string DlcGameLetters(const std::string& text)
{
	static const std::map<uint32_t, uint8_t> letters = {
		{ 0xc7, 128 }, { 0xfc, 129 }, { 0xe2, 131 }, { 0xe4, 132 }, { 0xe0, 133 }, { 0xe5, 134 }, { 0xe7, 135 }, { 0xea, 136 }, { 0xeb, 137 }, { 0xe8, 138 },
		{ 0xef, 139 }, { 0xee, 140 }, { 0xec, 141 }, { 0xc4, 142 }, { 0xc5, 143 }, { 0xf4, 147 }, { 0xf6, 148 }, { 0xf2, 149 }, { 0xfb, 150 }, { 0xf9, 151 },
		{ 0xd6, 153 }, { 0xdc, 154 }, { 0xf1, 164 }, { 0xd1, 165 }, { 0xbf, 168 }, { 0xa1, 173 },
		{ 0xe9, 219 }, { 0xc9, 219 }, { 0x16f, 169 }, { 0x16e, 186 }, { 0x164, 170 }, { 0x165, 171 }, { 0x10d, 172 }, { 0x10c, 176 }, { 0xe1, 214 }, { 0xc1, 213 },
		{ 0xed, 216 }, { 0xcd, 217 }, { 0xf3, 220 }, { 0xd3, 220 }, { 0xfa, 218 }, { 0xda, 212 }, { 0x17e, 180 }, { 0x17d, 175 }, { 0x11b, 209 }, { 0x11a, 178 },
		{ 0x10f, 183 }, { 0x10e, 182 }, { 0x148, 187 }, { 0x147, 184 }, { 0x161, 206 }, { 0x160, 188 }, { 0xfd, 189 }, { 0xdd, 190 }, { 0x159, 192 }, { 0x158, 207 },
		{ 0x107, 193 }, { 0x106, 195 }, { 0x142, 208 }, { 0x141, 198 }, { 0x15b, 197 }, { 0x15a, 196 }, { 0x17a, 203 }, { 0x179, 194 }, { 0x17c, 205 }, { 0x17b, 204 },
		{ 0x105, 200 }, { 0x104, 199 }, { 0x119, 202 }, { 0x118, 201 }, { 0x144, 211 }, { 0x143, 210 }, { ',', 221 },
		{ 0x2013, '-' }, { 0x2014, '-' }, { 0x2018, '\'' }, { 0x2019, '\'' }, { 0x201c, '"' }, { 0x201d, '"' }, { 0x201e, '"' }, { 0xa0, ' ' },
	};
	std::string result;
	for (size_t i = 0; i < text.size();)
	{
		const uint8_t first = (uint8_t)text[i++];
		uint32_t code = first;
		const int more = first >= 0xf0 ? 3 : first >= 0xe0 ? 2 : first >= 0xc0 ? 1 : 0;
		if (more)
			code = first & (0x3f >> more);
		for (int j = 0; j < more && i < text.size(); j++)
			code = code << 6 | ((uint8_t)text[i++] & 0x3f);
		const auto letter = letters.find(code);
		if (letter != letters.end())
			result += (char)letter->second;
		else if (code == 0x2026)
			result += "...";
		else
			result += code < 128 ? (char)code : '?';
	}
	return result;
}

DlcPlay::DlcPlay(const DlcData& data, const DlcLevel& level, std::map<std::string, int>& campaign)
	: m_data(data), m_level(level), m_campaign(campaign), m_machine{ *this, DlcApi() }, m_serials(lastEntity + 1)
{
	m_machine.random = (uint16_t)level.generator.seed;
	m_script = std::make_unique<Instance>(m_machine, level.script);
}

DlcPlay::~DlcPlay()
{
	if (!m_shown.empty())
		EndPlayingCdTrackSegment();
}

void DlcPlay::Start()
{
	m_land.Start(m_level, { mapTerrainType_10B4E0, mapHeightmap_11B4E0, mapShading_12B4E0, mapAngle_13B4E0 });
}

void DlcPlay::Tick()
{
	if (!m_started)
	{
		m_started = true;
		if (m_level.groups.count("start"))
			Spawn("start");
		m_script->Start(DlcApi().FindEvent("start"));
	}
	m_time++;
	MoveLand();
	m_falling.erase(std::remove_if(m_falling.begin(), m_falling.end(), [this](EntityRef ref) { return !Thing(ref); }), m_falling.end());
	for (const EntityRef& ref : m_falling)
		Thing(ref)->life_0x8 = -1; // each death takes one of its levels
	MoveVolcanoes();
	if (!m_lines.empty() && --m_lines.front().ticks <= 0)
		m_lines.pop_front();
	ShowLines();
	ShowObjective();
	m_orders.erase(std::remove_if(m_orders.begin(), m_orders.end(), [this](const Order& order) { return !Obey(order); }), m_orders.end());
	const bool ran = !m_script->Failed();
	m_script->Tick();
	if (ran && m_script->Failed())
		Logger->error("DLC: {}", m_script->LastError().Text());
}

// What stands on the ground comes up with it.
void DlcPlay::MoveLand()
{
	std::vector<int> before(lastEntity + 1);
	for (int i = firstEntity; i <= lastEntity; i++)
		if (Entities_EA3E4[i]->class_0x3F_63)
			before[i] = GetTerrainAlt_10C40(&Entities_EA3E4[i]->position_0x4C_76);
	if (!m_land.Tick())
		return;
	for (int i = firstEntity; i <= lastEntity; i++)
	{
		type_entity_0x6E8E* entity = Entities_EA3E4[i];
		if (!entity->class_0x3F_63)
			continue;
		const int16_t risen = (int16_t)(GetTerrainAlt_10C40(&entity->position_0x4C_76) - before[i]);
		if (entity->class_0x3F_63 == 3 && entity->model_0x40_64 == 2)
			entity->axis_0x9A_154x.z += risen; // the ground the next levels of the castle are built on
		if (entity->position_0x4C_76.z - before[i] <= onGround)
			entity->position_0x4C_76.z += risen;
	}
}

void DlcPlay::NotYet(const std::string& name)
{
	if (!m_reported[name])
		Logger->warn("DLC: {} is not in this version of the game yet", name);
	m_reported[name] = true;
}

// ---- things ----

EntityRef DlcPlay::Ref(const type_entity_0x6E8E* entity) const
{
	EntityRef ref;
	ref.index = (uint32_t)(entity - world_D41A0.entities_0x6E8E);
	ref.serial = m_serials[ref.index];
	return ref;
}

type_entity_0x6E8E* DlcPlay::Thing(EntityRef ref) const
{
	if (ref.index < firstEntity || ref.index > lastEntity || m_serials[ref.index] != ref.serial)
		return nullptr;
	type_entity_0x6E8E* entity = Entities_EA3E4[ref.index];
	if (entity->class_0x3F_63 == 3 && entity->model_0x40_64 == 1 && !world_D41A0.players_0x2BDE[entity->playerData_0xA4_164x->playerColorIndex_0x38_56].playerActive_0x006_2BE4_11236)
		return nullptr; // left the realm, its entity waits for another one
	return entity->class_0x3F_63 && !(entity->flags_0xc_12_15.byte[1] & 4) ? entity : nullptr;
}

type_entity_0x6E8E* DlcPlay::Player() const
{
	return Entities_EA3E4[world_D41A0.players_0x2BDE[world_D41A0.LevelIndex_0xc].playerIndex_0x00a_2BE4_11240];
}

type_entity_0x6E8E* DlcPlay::Castle(const type_entity_0x6E8E* wizard) const
{
	if (wizard->class_0x3F_63 != 3 || wizard->model_0x40_64 > 1 || !wizard->playerData_0xA4_164x->CastleEntityIndex_0x3A_58)
		return nullptr;
	type_entity_0x6E8E* castle = Entities_EA3E4[wizard->playerData_0xA4_164x->CastleEntityIndex_0x3A_58];
	return castle->class_0x3F_63 == 3 && castle->model_0x40_64 == 2 ? castle : nullptr;
}

bool DlcPlay::Alive(EntityRef ref)
{
	const type_entity_0x6E8E* entity = Thing(ref);
	return entity && (entity->class_0x3F_63 != 5 || entity->life_0x8 >= 0);
}

axis_3d DlcPlay::Ground(int x, int y) const
{
	axis_3d place;
	place.x = (uint16_t)x;
	place.y = (uint16_t)y;
	place.z = 0;
	place.z = (int16_t)GetTerrainAlt_10C40(&place);
	return place;
}

axis_3d DlcPlay::Place(const Value& value) const
{
	if (value.type == Type::Pos)
	{
		axis_3d place = Ground(value.x, value.y);
		place.z = (int16_t)value.z;
		return place;
	}
	if (value.type != Type::Entity)
		throw ScriptError{ std::string("a place must be a pos or a thing, not ") + TypeName(value.type) };
	const type_entity_0x6E8E* entity = Thing(value.entity);
	if (!entity)
		throw ScriptError{ "the thing does not exist any more" };
	return entity->position_0x4C_76;
}

DlcPoint DlcPlay::RandomTile(const DlcRegion& region)
{
	std::vector<DlcPoint> inside, free;
	for (int i = 0; i < DlcLand::Size; i++)
	{
		const DlcPoint tile = { i & 255, i >> 8 };
		if (!m_land.Inside(region, tile.x * 256 + 128, tile.y * 256 + 128))
			continue;
		inside.push_back(tile);
		if (m_land.Free(tile.x, tile.y))
			free.push_back(tile);
	}
	const std::vector<DlcPoint>& tiles = free.empty() ? inside : free;
	if (tiles.empty())
		return m_land.Place(region.points[0]);
	m_machine.random = (uint16_t)(9377 * m_machine.random + 9439);
	return tiles[(size_t)m_machine.random * tiles.size() >> 16];
}

type_entity_0x6E8E* DlcPlay::Create(const std::string& type, axis_3d place, const DlcGroupItem* item, bool quiet)
{
	const EntityType* known = FindType(type);
	if (!known)
	{
		NotYet(type);
		return nullptr;
	}
	if (world_D41A0.freeEntityCount_0x35 < 1)
		RebuildEntityLists_49F90(); // the places of the dead are free again
	type_entity_0x6E8E* entity = type == "mc2:wizard" ? AddWizard(item ? item->name : std::string(), place) : CreateEntity_4A190(&place, known->type, known->model);
	if (entity && known->building)
		InitBuildingEntity_49A30(entity, known->building);
	if (entity && (type == "mc2:bonfire" || type == "mc2:smoke" || type == "mc2:black_smoke"))
		entity->life_0x8 = entity->maxLife_0x4 = INT32_MAX; // burns on
	if (entity && type == "mc2:bonfire") // hurts nobody
		entity->flags_0xc_12_15.byte[2] |= 1;
	if (entity && item && item->height)
	{
		if (known->model == 6)
			entity->param2_0x2C_44 = (int16_t)item->height; // 212760 adds it to the ground
		entity->position_0x4C_76.z += (int16_t)item->height;
	}
	if (entity && type == "mc2:volcano")
		m_volcanoes.push_back({ Ref(entity), place, item ? item->mana : DlcGroupItem().mana });
	if (entity && type == "mc2:exit")
		entity->flags_0xc_12_15.byte[0] &= 0xFE; // 2502B0
	if (entity && type == "mc2:portal")
		entity->axis_0x9A_154x = entity->position_0x4C_76; // carries nobody until it has a target
	if (!entity && !quiet)
		Logger->warn("DLC: there is no room for another {}", type);
	return entity;
}

// ---- wizards ----

// Every wizard has its slot, look and colour. The game wants no empty slot below the last one, the wizards that are not here wait there dead.
type_entity_0x6E8E* DlcPlay::AddWizard(const std::string& name, axis_3d place)
{
	if (gameState_D41A4.setting_byte1_22 & Setting::MULTIPLAYER_MODE)
		return nullptr;
	const auto free = [](int slot) { return !world_D41A0.players_0x2BDE[slot].playerActive_0x006_2BE4_11236; };
	int slot = (int)(std::find(std::begin(DlcWizardNames) + 1, std::end(DlcWizardNames), name) - std::begin(DlcWizardNames));
	const bool known = slot < DlcWizardCount && free(slot);
	if (!known)
		for (slot = 1; slot < DlcWizardCount && !free(slot);)
			slot++;
	if (slot == DlcWizardCount)
		return nullptr;
	while (world_D41A0.NumberOfPlayers_0xe < slot)
	{
		if (!WakeWizard(world_D41A0.NumberOfPlayers_0xe, place))
			return nullptr;
		RemoveWizard(world_D41A0.NumberOfPlayers_0xe - 1);
	}
	if (!WakeWizard(slot, place))
		return nullptr;
	type_str_0x2BDE& player = world_D41A0.players_0x2BDE[slot];
	std::string shown = known || name.empty() ? DlcWizardNames[slot] : DlcGameLetters(name);
	shown[0] = (char)toupper((uint8_t)shown[0]);
	snprintf(player.WizardName_0x39f_2BFA_12157, sizeof(player.WizardName_0x39f_2BFA_12157), "%s", shown.c_str());
	return Entities_EA3E4[player.playerIndex_0x00a_2BE4_11240];
}

// The same as the game does at the start of a level or after a death.
bool DlcPlay::WakeWizard(int slot, axis_3d place)
{
	RebuildEntityLists_49F90();
	if (world_D41A0.freeEntityCount_0x35 < wizardRoom)
		return false;
	type_str_0x2BDE& player = world_D41A0.players_0x2BDE[slot];
	world_D41A0.playerStarts_0x2362[slot] = place;
	world_D41A0.playerInputs_0x6E3E[slot].PlayerAction_byte0 = 0;
	InitialiseSpells_54A50(slot, slot);
	UpdatePlayerWizard_5C950(&player, Entities_EA3E4[player.playerIndex_0x00a_2BE4_11240]);
	player.playerActive_0x006_2BE4_11236 = 1;
	player.endState_0x04f_2C2D_11309 = 0;
	world_D41A0.NumberOfPlayers_0xe = (int16_t)std::max<int>(world_D41A0.NumberOfPlayers_0xe, slot + 1);
	type_entity_0x6E8E* wizard = Entities_EA3E4[player.playerIndex_0x00a_2BE4_11240];
	m_serials[player.playerIndex_0x00a_2BE4_11240]++; // another one for the script
	wizard->life_0x8 = wizard->maxLife_0x4 = 10000 * m_level.wizards[slot].life / 100; // the game sets it only for a new one
	wizard->targetId_0x96_150 = 0;
	wizard->yaw_0x1C_28 = wizard->roll_0x20_32 = 0;
	memset((void*)&wizard->mail_0x5E_94, 0, sizeof(wizard->mail_0x5E_94));
	place.z = (int16_t)(GetTerrainAlt_10C40(&place) + 256);
	CopyEntityPosition_57CF0(wizard, &place);
	return true;
}

// Goes away without a word, as banished.
void DlcPlay::RemoveWizard(int slot)
{
	type_str_0x2BDE& player = world_D41A0.players_0x2BDE[slot];
	type_entity_0x6E8E* wizard = Entities_EA3E4[player.playerIndex_0x00a_2BE4_11240];
	DropCastle(wizard);
	for (int spell = 0; spell < (int)DlcSpells.size(); spell++)
		TakeSpell(wizard, spell);
	for (int i = firstEntity; i <= lastEntity; i++)
	{
		type_entity_0x6E8E* sphere = Entities_EA3E4[i];
		if (sphere->class_0x3F_63 == 10 && sphere->model_0x40_64 == 39 && sphere->playerEntityIndex_0x94_148 == player.playerIndex_0x00a_2BE4_11240)
		{
			sphere->playerEntityIndex_0x94_148 = 0;
			SetManaSphereColorAndRot_36920(sphere);
		}
	}
	wizard->life_0x8 = -1;
	wizard->flags_0xc_12_15.byte[0] |= 0x20;
	wizard->actionIndex_0x45_69 = 3; // 23F7C0
	wizard->param_0x10_16 = INT32_MAX; // no return to the castle
	player.playerActive_0x006_2BE4_11236 = 0;
	player.endState_0x04f_2C2D_11309 = 0;
}

bool DlcPlay::Spawned(const type_entity_0x6E8E* entity) const
{
	const EntityRef ref = Ref(entity);
	return std::any_of(m_groups.begin(), m_groups.end(), [&](const auto& group) { return std::find(group.second.begin(), group.second.end(), ref) != group.second.end(); });
}

bool DlcPlay::Held(type_entity_0x6E8E* wizard)
{
	if (std::find(m_held.begin(), m_held.end(), Ref(wizard)) == m_held.end())
		return false;
	memset((void*)&wizard->mail_0x5E_94, 0, sizeof(wizard->mail_0x5E_94));
	return true;
}

void DlcPlay::TakeSpell(type_entity_0x6E8E* wizard, int spell)
{
	type_str_611& spells = wizard->playerData_0xA4_164x->str_611;
	type_entity_0x6E8E* entity = Entities_EA3E4[spells.SpellsEnabled_0x333_819x.SpellEnabled[spell]];
	if (entity->class_0x3F_63 == 15 && entity->parentId_0x28_40 == wizard - world_D41A0.entities_0x6E8E)
		DisableEntityDrawing04_57F10(entity);
	spells.SpellsEnabled_0x333_819x.SpellEnabled[spell] = 0;
	spells.availableSpells_0x3E9_1001x.SpellIndex[spell] = 0;
	spells.pickedUpSpells_0x403_1027x.SpellIndex[spell] = 0;
	if (spells.SpellIndexLeft_0x451_1105 == spell)
		spells.SpellIndexLeft_0x451_1105 = -1;
	if (spells.SpellIndexRight_0x453_1107 == spell)
		spells.SpellIndexRight_0x453_1107 = -1;
}

void DlcPlay::DropCastle(const type_entity_0x6E8E* wizard)
{
	const type_entity_0x6E8E* castle = Castle(wizard);
	if (castle && std::find(m_falling.begin(), m_falling.end(), Ref(castle)) == m_falling.end())
		m_falling.push_back(Ref(castle));
}

// ---- volcanoes ----

// The mana fountain of the last level (212940, 213CF0), but its mana does not vanish.
void DlcPlay::MoveVolcanoes()
{
	if (m_volcanoes.empty())
		return;
	bool growing = false, foreign = false;
	for (int i = firstEntity; i <= lastEntity; i++)
		if (Entities_EA3E4[i]->class_0x3F_63 == 10 && Entities_EA3E4[i]->model_0x40_64 == 9)
			(std::any_of(m_volcanoes.begin(), m_volcanoes.end(), [&](const Volcano& one) { return one.mountain == Ref(Entities_EA3E4[i]); }) ? growing : foreign) = true;
	world_D41A0.altSpawnMode_0x36E03 = growing && !foreign; // hurts nobody
	for (Volcano& volcano : m_volcanoes)
	{
		if (type_entity_0x6E8E* mountain = Thing(volcano.mountain))
		{
			if (mountain->levelPar3_0x46_70 == 1 && mountain->life_0x8 == 4)
				mountain->life_0x8 = 3; // the next step would make the fountain
			continue;
		}
		const auto random = [this](int range) { m_machine.random = (uint16_t)(9377 * m_machine.random + 9439); return m_machine.random % range; };
		axis_3d top = volcano.place;
		top.z = (int16_t)(GetTerrainAlt_10C40(&top) + 96);
		for (int i = 0; i < spheresAtOnce && volcano.mana > 0; i++)
		{
			if (world_D41A0.freeEntityCount_0x35 < freePlaces)
			{
				RebuildEntityLists_49F90();
				if (world_D41A0.freeEntityCount_0x35 < freePlaces && !JoinSpheres())
					break; // goes on when somebody takes a sphere
			}
			type_entity_0x6E8E* sphere = CreateEntity_4A190(&top, 10, 39);
			if (!sphere)
				break;
			sphere->mana_0x90_144 = std::min<int>(volcano.mana, 512 + random(2049)); // as 213CF0
			volcano.mana -= sphere->mana_0x90_144;
			sphere->actSpeed_0x82_130 = (int16_t)(64 + random(240)); // not so far as 213CF0, this mana is to be collected
			sphere->param2_0x2C_44 = (int16_t)(128 + random(128));
			sphere->yaw_0x1C_28 = sphere->roll_0x20_32 = (int16_t)random(2048);
			axis_3d speed = { 0, 0, 0 };
			MoveEntity_57FA0(&speed, sphere->yaw_0x1C_28, 0, sphere->actSpeed_0x82_130);
			sphere->axis_0x9A_154x.x = speed.x;
			sphere->axis_0x9A_154x.y = speed.y;
			SetManaSphereColorAndRot_36920(sphere);
		}
	}
	m_volcanoes.erase(std::remove_if(m_volcanoes.begin(), m_volcanoes.end(), [](const Volcano& one) { return one.mana <= 0; }), m_volcanoes.end());
}

// Two spheres on the ground become one, no mana is lost and a place for the next one is free.
bool DlcPlay::JoinSpheres()
{
	std::vector<type_entity_0x6E8E*> resting;
	for (int i = firstEntity; i <= lastEntity; i++)
	{
		type_entity_0x6E8E* one = Entities_EA3E4[i];
		if (one->class_0x3F_63 == 10 && one->model_0x40_64 == 39 && !one->playerEntityIndex_0x94_148 && !one->actSpeed_0x82_130
			&& !(one->flags_0xc_12_15.byte[0] & 0x40) && !(one->flags_0xc_12_15.byte[1] & 0x24))
			resting.push_back(one);
	}
	for (size_t i = 0; i < resting.size(); i++)
	{
		type_entity_0x6E8E* one = resting[(i + m_time) % resting.size()], * nearest = nullptr;
		int64_t best = INT64_MAX;
		for (type_entity_0x6E8E* other : resting)
		{
			const int64_t x = (int16_t)(other->position_0x4C_76.x - one->position_0x4C_76.x), y = (int16_t)(other->position_0x4C_76.y - one->position_0x4C_76.y);
			if (other == one || x * x + y * y >= best || other->mana_0x90_144 + one->mana_0x90_144 > largestSphere)
				continue;
			best = x * x + y * y;
			nearest = other;
		}
		if (!nearest)
			continue;
		MergeManaSpheres_36D50(nearest, one);
		SetManaSphereColorAndRot_36920(nearest);
		return true;
	}
	return false;
}

// ---- groups ----

// As MoveCreature_1B8C0, which kills what has no way out.
static bool CanWalk(type_entity_0x6E8E* entity)
{
	int ways = 0;
	for (const DlcPoint& step : { DlcPoint{ 0, 0 }, DlcPoint{ 1, 0 }, DlcPoint{ -1, 0 }, DlcPoint{ 0, 1 }, DlcPoint{ 0, -1 } })
	{
		axis_3d place = entity->position_0x4C_76;
		place.x += (int16_t)(step.x * 256);
		place.y += (int16_t)(step.y * 256);
		ways += !CheckPositionCollision_102D0(entity, &place, 1) && GetTileSlope_1B7A0(&place) < entity->typeParams_0xA0_160x->maxSlope_160_0x10_16;
		if (!ways)
			return false;
	}
	return ways >= 4;
}

Value DlcPlay::Spawn(const std::string& name)
{
	const auto group = m_level.groups.find(name);
	if (group == m_level.groups.end())
		throw ScriptError{ "there is no group " + name };
	std::vector<EntityRef>& created = m_groups[name];
	std::vector<Value> result;
	for (const DlcGroupItem& item : group->second)
		for (int i = 0; i < (item.at.empty() ? item.count : (int)item.at.size()); i++)
		{
			type_entity_0x6E8E* entity = nullptr;
			for (int tries = item.at.empty() ? 8 : 1; tries && !entity; tries--) // some creatures do not come where something stands
			{
				const DlcPoint tile = item.at.empty() ? RandomTile(m_level.regions.at(item.region)) : m_land.Place(item.at[i]);
				entity = Create(item.type, Ground(tile.x * 256 + 128, tile.y * 256 + 128), &item, tries > 1);
			}
			if (!entity)
				continue;
			for (int tries = item.at.empty() && entity->class_0x3F_63 == 5 ? 30 : 0; tries && !CanWalk(entity); tries--)
			{
				const DlcPoint tile = RandomTile(m_level.regions.at(item.region));
				axis_3d place = Ground(tile.x * 256 + 128, tile.y * 256 + 128);
				CopyEntityPosition_57CF0(entity, &place);
				for (uint16_t part = entity->nextLinkedId_0x34_52; part; part = Entities_EA3E4[part]->nextLinkedId_0x34_52)
					CopyEntityPosition_57CF0(Entities_EA3E4[part], &place);
			}
			if (item.yaw)
				entity->yaw_0x1C_28 = entity->roll_0x20_32 = (int16_t)item.yaw;
			if (item.hasTarget)
			{
				const DlcPoint target = m_land.Place(item.target);
				entity->axis_0x9A_154x = Ground(target.x * 256 + 128, target.y * 256 + 128);
			}
			created.push_back(Ref(entity));
			result.push_back(Value::Entity(created.back()));
		}
	return Value::List(std::move(result));
}

std::vector<EntityRef> DlcPlay::Living(const std::string& group)
{
	if (!m_level.groups.count(group))
		throw ScriptError{ "there is no group " + group };
	std::vector<EntityRef> living;
	for (const EntityRef& ref : m_groups[group])
		if (Alive(ref))
			living.push_back(ref);
	return living;
}

std::vector<EntityRef> DlcPlay::Things(const Value& what)
{
	std::vector<EntityRef> things;
	if (what.type == Type::Entity)
		things.push_back(what.entity);
	else if (what.type == Type::Text)
		things = Living(*what.text);
	else if (what.type == Type::List)
		for (const Value& item : *what.list)
			for (const EntityRef& ref : Things(item))
				things.push_back(ref);
	else if (what.type != Type::Null)
		throw ScriptError{ std::string("must be a thing, a list or a group, not ") + TypeName(what.type) };
	return things;
}

// ---- texts ----

int DlcPlay::Queue(const std::string& line)
{
	const auto dialog = m_data.dialogs.find(line);
	if (dialog == m_data.dialogs.end())
		throw ScriptError{ "there is no line " + line };
	m_lines.push_back({ line, dialog->second.ticks + lineGap });
	m_shown.push_back(m_lines.back());
	if (world_D41A0.objectiveBoxCounter_0x36E04 > 2) // one text at a time, the objective is shown after the line
	{
		world_D41A0.objectiveBoxCounter_0x36E04 = 0;
		m_newObjective = true;
	}
	if (m_shown.size() == 1)
		Speak(line);
	int ticks = 0;
	for (const Line& waiting : m_lines)
		ticks += waiting.ticks;
	return ticks;
}

// A longer dubbing is played to its end.
void DlcPlay::ShowLines()
{
	if (m_shown.empty())
		return;
	Line& line = m_shown.front();
	if (--line.ticks == lineGap && IsCdTrackPlaying())
		line.ticks++;
	if (line.ticks > 0)
		return;
	m_shown.pop_front();
	if (!m_shown.empty())
		Speak(m_shown.front().name);
}

void DlcPlay::Speak(const std::string& line)
{
	if (DlcSpeak(m_data, line))
		FadeDownSoundVolume_59A50(); // comes back in 23A820
}

bool DlcSpeak(const DlcData& data, const std::string& text)
{
	std::vector<uint8_t> sound;
	for (const char* type : { ".ogg", ".wav" })
	{
		const std::string name = "voice/" + gameLanguage + "/" + text + type;
		if (!data.package.Has(name) || !data.package.Read(name, sound))
			continue;
		if (PlaySpeech(sound, gameState_D41A4.soundVolume_6))
			return true;
		Logger->warn("DLC: {} can not be played", name);
	}
	return false;
}

std::string DlcPlay::Text() const
{
	if (m_shown.empty() || m_shown.front().ticks <= lineGap)
		return std::string();
	return DlcGameLetters(m_data.Text(m_shown.front().name, gameLanguage));
}

// ---- objective ----

void DlcPlay::SetObjective(const std::vector<Value>& arguments)
{
	Objective objective;
	objective.text = TextOf(arguments[0], "the text");
	if (m_data.Text(objective.text, gameLanguage) == objective.text)
		throw ScriptError{ "there is no text " + objective.text };
	if (arguments.size() > 1 && arguments[1].type == Type::Text)
	{
		objective.group = *arguments[1].text;
		const auto region = m_level.regions.find(objective.group);
		if (m_level.groups.count(objective.group))
			objective.goal = Goal::Group;
		else if (region != m_level.regions.end())
		{
			objective.goal = Goal::Place;
			const DlcPoint tile = m_land.Place(region->second.Middle());
			objective.place = Ground(tile.x * 256 + 128, tile.y * 256 + 128);
		}
		else
			throw ScriptError{ "there is no group or region " + objective.group };
	}
	else if (arguments.size() > 1 && arguments[1].type == Type::Entity)
	{
		objective.goal = Goal::Thing;
		objective.thing = arguments[1].entity;
	}
	else if (arguments.size() > 1 && arguments[1].type != Type::Null)
	{
		objective.goal = Goal::Place;
		objective.place = Place(arguments[1]);
	}
	if (type_entity_0x6E8E* smoke = Thing(m_beacon))
		DisableEntityDrawing04_57F10(smoke);
	m_beacon = EntityRef();
	if (!m_objective.text.empty())
		PrepareEventSound_6E450(world_D41A0.LevelIndex_0xc, -1, 61);
	m_objective = std::move(objective);
	m_newObjective = true;
}

void DlcPlay::ShowObjective()
{
	if (m_newObjective && m_shown.empty())
	{
		world_D41A0.objectiveBoxCounter_0x36E04 = objectiveTicks;
		m_newObjective = false;
	}
	if (m_objective.goal == Goal::Place && !Thing(m_beacon))
		if (const type_entity_0x6E8E* smoke = Create("mc2:smoke", Ground(m_objective.place.x, m_objective.place.y), nullptr, true))
			m_beacon = Ref(smoke);
}

std::string DlcPlay::ObjectiveText() const
{
	return m_objective.text.empty() ? std::string() : DlcGameLetters(m_data.Text(m_objective.text, gameLanguage));
}

void DlcPlay::Targets(std::vector<axis_3d>& places, bool& ground)
{
	ground = m_objective.goal == Goal::Place;
	if (ground)
		places.push_back(m_objective.place);
	else if (m_objective.goal == Goal::Thing && Alive(m_objective.thing))
		places.push_back(Thing(m_objective.thing)->position_0x4C_76);
	else if (m_objective.goal == Goal::Group)
		for (const EntityRef& ref : Living(m_objective.group))
			places.push_back(Thing(ref)->position_0x4C_76);
}

// ---- orders ----

void DlcPlay::GiveOrder(const std::vector<Value>& arguments)
{
	static const std::map<std::string, Command> commands = { { "attack", Command::Attack }, { "go", Command::Go }, { "guard", Command::Guard },
		{ "follow", Command::Follow }, { "flee", Command::Flee }, { "free", Command::Free } };
	const auto command = commands.find(TextOf(arguments[1], "the command"));
	if (command == commands.end())
		throw ScriptError{ "there is no command " + *arguments[1].text };
	Order order{ {}, command->second, {}, {} };
	if (order.command != Command::Free)
	{
		if (arguments.size() < 3)
			throw ScriptError{ command->first + " needs a target" };
		if (arguments[2].type == Type::Null)
			return; // what is gone can not be attacked
		order.place = Place(arguments[2]);
		if (order.command != Command::Go && order.command != Command::Guard)
		{
			if (arguments[2].type != Type::Entity)
				throw ScriptError{ command->first + " needs a thing, not " + TypeName(arguments[2].type) };
			order.target = arguments[2].entity;
		}
	}
	for (const EntityRef& ref : Things(arguments[0]))
	{
		const type_entity_0x6E8E* entity = Thing(ref);
		if (!entity || entity->class_0x3F_63 != 5)
			continue;
		m_orders.erase(std::remove_if(m_orders.begin(), m_orders.end(), [&](const Order& old) { return old.thing == ref; }), m_orders.end());
		order.thing = ref;
		if (order.command != Command::Free && !(order.target == ref))
			m_orders.push_back(order);
	}
}

// The creature keeps its own actions (of the model * 8: 1 wanders, 2 attacks, 3 follows, 6 runs away), the order
// only turns it and gives it the target.
bool DlcPlay::Obey(const Order& order)
{
	type_entity_0x6E8E* entity = Thing(order.thing);
	if (!entity || entity->life_0x8 < 0)
		return false;
	const type_entity_0x6E8E* target = nullptr;
	if (order.command != Command::Go && order.command != Command::Guard)
	{
		target = Thing(order.target);
		if (!target || target->life_0x8 < 0)
			return false;
	}
	axis_3d place = target ? target->position_0x4C_76 : order.place;
	const int distance = (int)std::sqrt((double)Maths::DistanceSquaredXY_584D0(&entity->position_0x4C_76, &place));
	if (order.command == Command::Go && distance < nearTiles * 256)
		return false;
	const int action = entity->actionIndex_0x45_69 - entity->model_0x40_64 * 8;
	if (action < 0 || action > 6 || action == 4 || action == 5)
		return true; // dies
	if (order.command == Command::Guard && distance < guardTiles * 256)
		return true;
	if (order.command == Command::Follow && distance < followTiles * 256)
		return true;
	if (order.command == Command::Flee && distance > fleeTiles * 256)
		return true;

	const uint16_t index = target && order.command == Command::Attack ? (uint16_t)order.target.index : 0;
	const bool reaches = index && Maths::Distance3D_583F0(&entity->position_0x4C_76, &place) < (uint32_t)entity->typeParams_0xA0_160x->range_160_0x1c_28;
	if (action == 2)
	{
		entity->targetId_0x96_150 = index; // it stops when the target is too far
		return true;
	}
	if (reaches && !entity->mail_0x5E_94.channel[0].source)
	{
		entity->mail_0x5E_94.channel[0].source = index; // a hit without damage, each creature starts its attack itself
		entity->mail_0x5E_94.channel[0].amount.dword = 0;
	}
	if (action != 1)
		entity->actionIndex_0x45_69 = (uint8_t)(entity->model_0x40_64 * 8 + 1);
	entity->leaderId_0x32_50 = 0;
	entity->roll_0x20_32 = order.command == Command::Flee ? Maths::GetYawAngle_581E0(&place, &entity->position_0x4C_76)
		: Maths::GetYawAngle_581E0(&entity->position_0x4C_76, &place);
	return true;
}

// ---- the script ----

Value DlcPlay::GetValue(Instance& script, int value)
{
	const std::string& name = DlcApi().values[value].name;
	if (name == "self")
		return Value::Entity(script.Self());
	if (name == "player")
		return Value::Entity(Ref(Player()));
	if (name == "players")
	{
		std::vector<Value> players;
		for (int i = 0; i < world_D41A0.NumberOfPlayers_0xe; i++)
			if (!world_D41A0.players_0x2BDE[i].IsAiPlayer_0x009_2BE4_11239)
				players.push_back(Value::Entity(Ref(Entities_EA3E4[world_D41A0.players_0x2BDE[i].playerIndex_0x00a_2BE4_11240])));
		return Value::List(std::move(players));
	}
	return Value::Int(m_time);
}

Value DlcPlay::GetProperty(Instance&, EntityRef ref, int property)
{
	const std::string& name = DlcApi().properties[property].name;
	const type_entity_0x6E8E* entity = Thing(ref);
	if (!entity)
		throw ScriptError{ "the thing does not exist any more" };
	const auto thing = [this](uint16_t index) { return index && Entities_EA3E4[index]->class_0x3F_63 ? Value::Entity(Ref(Entities_EA3E4[index])) : Value(); };
	if (name == "pos")
		return Value::Pos(entity->position_0x4C_76.x, entity->position_0x4C_76.y, entity->position_0x4C_76.z);
	if (name == "castle")
	{
		const type_entity_0x6E8E* castle = Castle(entity);
		return castle ? Value::Entity(Ref(castle)) : Value();
	}
	if (name == "castle_level")
	{
		const type_entity_0x6E8E* castle = Castle(entity);
		return Value::Int(castle ? castle->param_0x10_16 : 0);
	}
	if (name == "type")
	{
		for (const EntityType& type : entityTypes)
			if (type.type == entity->class_0x3F_63 && type.model == entity->model_0x40_64)
				return Value::Text(type.name);
		return Value();
	}
	if (name == "group")
	{
		for (const auto& group : m_groups)
			if (std::find(group.second.begin(), group.second.end(), ref) != group.second.end())
				return Value::Text(group.first);
		return Value();
	}
	if (name == "controls" && entity->class_0x3F_63 == 3 && entity->model_0x40_64 == 1)
		return Value::Bool(std::find(m_held.begin(), m_held.end(), ref) == m_held.end());
	if (name == "yaw") return Value::Int(entity->yaw_0x1C_28);
	if (name == "pitch") return Value::Int(entity->pitch_0x1E_30);
	if (name == "speed") return Value::Int(entity->actSpeed_0x82_130);
	if (name == "life") return Value::Int(entity->life_0x8);
	if (name == "max_life") return Value::Int(entity->maxLife_0x4);
	if (name == "mana") return Value::Int(entity->mana_0x90_144);
	if (name == "max_mana") return Value::Int(entity->maxMana_0x8C_140);
	if (name == "target") return thing(entity->targetId_0x96_150);
	if (name == "owner") return thing(entity->id_0x1A_26);
	NotYet("." + name);
	return Value();
}

void DlcPlay::SetProperty(Instance&, EntityRef ref, int property, const Value& value)
{
	const std::string& name = DlcApi().properties[property].name;
	type_entity_0x6E8E* entity = Thing(ref);
	if (!entity)
		throw ScriptError{ "the thing does not exist any more" };
	const auto number = [&](int least, int most) { return std::clamp(IntOf(value, name.c_str()), least, most); };
	if (name == "pos")
	{
		axis_3d place = Place(value);
		CopyEntityPosition_57CF0(entity, &place);
	}
	else if (name == "yaw") entity->yaw_0x1C_28 = (int16_t)(number(INT32_MIN, INT32_MAX) & 0x7ff);
	else if (name == "pitch") entity->pitch_0x1E_30 = (int16_t)(number(INT32_MIN, INT32_MAX) & 0x7ff);
	else if (name == "speed") entity->actSpeed_0x82_130 = (int16_t)number(-32768, 32767);
	else if (name == "life") entity->life_0x8 = number(-1, INT32_MAX);
	else if (name == "max_life") entity->maxLife_0x4 = number(1, INT32_MAX);
	else if (name == "mana") entity->mana_0x90_144 = number(0, INT32_MAX);
	else if (name == "max_mana") entity->maxMana_0x8C_140 = number(0, INT32_MAX);
	else if (name == "controls" && entity->class_0x3F_63 == 3 && entity->model_0x40_64 == 1)
	{
		if (value.type != Type::Bool)
			throw ScriptError{ std::string("controls must be true or false, not ") + TypeName(value.type) };
		m_held.erase(std::remove_if(m_held.begin(), m_held.end(), [&](EntityRef held) { return held == ref || !Thing(held); }), m_held.end());
		if (!value.x)
			m_held.push_back(ref);
	}
	else NotYet("." + name + " =");
}

CallResult DlcPlay::Call(Instance&, int function, const std::vector<Value>& arguments)
{
	const std::string& name = DlcApi().functions[function].name;
	CallResult result;
	const auto text = [&](size_t i) -> const std::string& { return TextOf(arguments[i], "the name"); };
	if (name == "spawn")
		result.value = Spawn(text(0));
	else if (name == "create")
	{
		const std::string& type = text(0);
		type_entity_0x6E8E* entity = Create(type, Place(arguments[1]));
		if (entity && type == "mc2:castle")
			entity->id_0x1A_26 = (uint16_t)(Player() - world_D41A0.entities_0x6E8E);
		if (entity)
			result.value = Value::Entity(Ref(entity));
	}
	else if (name == "remove" || name == "kill")
	{
		if (arguments[0].type == Type::Text && m_groups.count(text(0))) // the eruption ends too
			for (const EntityRef& ref : m_groups[text(0)])
				m_volcanoes.erase(std::remove_if(m_volcanoes.begin(), m_volcanoes.end(), [&](const Volcano& one) { return one.mountain == ref; }), m_volcanoes.end());
		for (const EntityRef& ref : Things(arguments[0]))
			if (type_entity_0x6E8E* entity = Thing(ref))
			{
				const bool wizard = entity->class_0x3F_63 == 3 && entity->model_0x40_64 <= 1;
				if (name == "kill")
				{
					entity->life_0x8 = -1;
					if (wizard)
						entity->playerData_0xA4_164x->invulnerableTimer_0x159_345 = 0;
				}
				else if (wizard && entity->model_0x40_64 == 1)
					RemoveWizard(entity->playerData_0xA4_164x->playerColorIndex_0x38_56);
				else if (entity->class_0x3F_63 != 3)
					DisableEntityDrawing04_57F10(entity);
			}
	}
	else if (name == "dead")
	{
		const bool living = !Living(text(0)).empty();
		result.value = Value::Bool(!living && m_groups.count(text(0)) && !m_groups[text(0)].empty());
	}
	else if (name == "alive")
		result.value = Value::Int((int)Living(text(0)).size());
	else if (name == "group" || name == "all")
	{
		std::vector<Value> things;
		if (name == "group")
			for (const EntityRef& ref : Living(text(0)))
				things.push_back(Value::Entity(ref));
		else if (const EntityType* type = FindType(text(0)))
			for (int i = firstEntity; i <= lastEntity; i++)
				if (Entities_EA3E4[i]->class_0x3F_63 == type->type && Entities_EA3E4[i]->model_0x40_64 == type->model && Alive(Ref(Entities_EA3E4[i])))
					things.push_back(Value::Entity(Ref(Entities_EA3E4[i])));
		if (things.size() > MaxListItems)
			things.resize(MaxListItems);
		result.value = Value::List(std::move(things));
	}
	else if (name == "pos" || name == "marker")
	{
		DlcPoint tile;
		if (name == "pos")
			tile = { IntOf(arguments[0], "x"), IntOf(arguments[1], "y") };
		else if (m_level.markers.count(text(0)))
			tile = m_level.markers.at(text(0));
		else
			throw ScriptError{ "there is no marker " + text(0) };
		tile = m_land.Place(tile);
		const axis_3d place = Ground(tile.x * 256 + 128, tile.y * 256 + 128);
		result.value = Value::Pos(place.x, place.y, place.z);
	}
	else if (name == "distance")
	{
		const axis_3d a = Place(arguments[0]), b = Place(arguments[1]);
		const double x = (int16_t)(a.x - b.x), y = (int16_t)(a.y - b.y);
		result.value = Value::Int((int)std::sqrt(x * x + y * y));
	}
	else if (name == "angle")
	{
		axis_3d a = Place(arguments[0]), b = Place(arguments[1]);
		result.value = Value::Int(Maths::GetYawAngle_581E0(&a, &b));
	}
	else if (name == "sin" || name == "cos")
		result.value = Value::Int(Maths::sin_DB750[(IntOf(arguments[0], "the angle") & 0x7ff) + (name == "cos" ? 0x200 : 0)]);
	else if (name == "log")
	{
		const Value& value = arguments[0];
		Logger->info("DLC: {}", value.type == Type::Text ? *value.text : value.type == Type::Int ? std::to_string(value.x)
			: value.type == Type::Bool ? (value.x ? "true" : "false") : TypeName(value.type));
	}
	else if (name == "level.complete")
	{
		type_entity_0x6E8E* wizard = Player();
		if (wizard->actionIndex_0x45_69 != 12 && wizard->life_0x8 >= 0)
		{
			m_next = arguments.empty() ? std::string() : text(0);
			wizard->actionIndex_0x45_69 = 12; // 2502B0: he flies into the exit
			wizard->levelPar3_0x46_70 = 0;
		}
	}
	else if (name == "campaign.get")
		result.value = Value::Int(m_campaign.count(text(0)) ? m_campaign[text(0)] : 0);
	else if (name == "campaign.set")
		m_campaign[text(0)] = IntOf(arguments[1], "the value");
	else if (name == "terrain.height" || name == "terrain.is_water")
	{
		axis_3d place = Place(arguments[0]);
		result.value = name == "terrain.height" ? Value::Int(GetTerrainAlt_10C40(&place)) : Value::Bool(TerrainTileIsWater_104D0(&place) == 1);
	}
	else if (name == "terrain.raise" || name == "terrain.sink")
	{
		std::string error;
		DlcPoint at;
		if (arguments.size() > 2)
		{
			const axis_3d place = Place(arguments[2]);
			at = { place.x >> 8, place.y >> 8 };
		}
		const int ticks = IntOf(arguments[1], "the time");
		if (name == "terrain.raise" ? !m_land.Raise(text(0), ticks, arguments.size() > 2 ? &at : nullptr, error) : !m_land.Sink(text(0), ticks, error))
			throw ScriptError{ error };
	}
	else if (name == "walls.open" || name == "walls.close")
	{
		if (!m_level.walls.count(text(0)))
			throw ScriptError{ "there is no wall " + text(0) };
		m_land.MoveWall(text(0), name == "walls.open");
	}
	else if (name == "tell")
		Queue(text(0));
	else if (name == "say")
		result.wait = Queue(text(0));
	else if (name == "hush")
	{
		m_lines.clear();
		m_shown.clear();
		EndPlayingCdTrackSegment();
	}
	else if (name == "order")
		GiveOrder(arguments);
	else if (name == "objective.set")
		SetObjective(arguments);
	else if (name == "objective.done")
	{
		if (type_entity_0x6E8E* smoke = Thing(m_beacon))
			DisableEntityDrawing04_57F10(smoke);
		m_beacon = EntityRef();
		m_objective = Objective();
		m_newObjective = false;
	}
	else
		NotYet(name + "()");
	return result;
}

Value DlcPlay::CallMethod(Instance&, EntityRef ref, int method, const std::vector<Value>& arguments)
{
	const std::string& name = DlcApi().methods[method].name;
	type_entity_0x6E8E* entity = Thing(ref);
	if (!entity || entity->class_0x3F_63 != 3 || entity->model_0x40_64 > 1)
		throw ScriptError{ "only a wizard has " + name };
	if (name == "in_region")
	{
		const auto region = m_level.regions.find(TextOf(arguments[0], "the region"));
		if (region == m_level.regions.end())
			throw ScriptError{ "there is no region " + *arguments[0].text };
		return Value::Bool(m_land.Inside(region->second, entity->position_0x4C_76.x, entity->position_0x4C_76.y));
	}
	if (name == "teleport")
	{
		axis_3d place = Place(arguments[0]);
		place.z = (int16_t)(std::max<int>(place.z, GetTerrainAlt_10C40(&place)) + entity->typeParams_0xA0_160x->minHeight_160_0xc_12);
		CopyEntityPosition_57CF0(entity, &place);
		return Value();
	}
	if (name == "destroy_castle")
	{
		DropCastle(entity);
		return Value();
	}
	if (name == "take_all_spells")
	{
		for (int spell = 0; spell < (int)DlcSpells.size(); spell++)
			TakeSpell(entity, spell);
		return Value();
	}
	if (name == "give_all_spells")
	{
		GiveAllSpells_Cheat(entity);
		type_str_611& spells = entity->playerData_0xA4_164x->str_611;
		for (int spell = 0; spell < (int)DlcSpells.size(); spell++)
			spells.availableSpells_0x3E9_1001x.SpellIndex[spell] = spells.SpellsEnabled_0x333_819x.SpellEnabled[spell] != 0;
		return Value();
	}
	if (name == "has_spell" || name == "take_spell")
	{
		const int spell = (int)(std::find(DlcSpells.begin(), DlcSpells.end(), TextOf(arguments[0], "the spell")) - DlcSpells.begin());
		if (spell == (int)DlcSpells.size())
			throw ScriptError{ "there is no spell " + *arguments[0].text };
		if (name == "has_spell")
			return Value::Bool(entity->playerData_0xA4_164x->str_611.SpellsEnabled_0x333_819x.SpellEnabled[spell] != 0);
		TakeSpell(entity, spell);
		return Value();
	}
	NotYet("." + name + "()");
	return Value();
}

void DlcPlay::Native(Instance&, int, const std::vector<Value>&) {}

// ---- saved games ----

std::vector<uint8_t> DlcPlay::Save() const
{
	std::vector<uint8_t> data;
	Bytes out(data);
	out.Text(m_data.id + " " + m_level.name);
	out.Number(m_started);
	out.Number((uint32_t)m_time);
	out.Number(m_machine.random);
	for (const uint32_t serial : m_serials)
		out.Number(serial);
	out.Number((uint32_t)m_groups.size());
	for (const auto& group : m_groups)
	{
		out.Text(group.first);
		out.Number((uint32_t)group.second.size());
		for (const EntityRef& ref : group.second)
		{
			out.Number(ref.index);
			out.Number(ref.serial);
		}
	}
	out.Number((uint32_t)m_lines.size());
	for (const Line& line : m_lines)
	{
		out.Text(line.name);
		out.Number((uint32_t)line.ticks);
	}
	out.Number((uint32_t)m_campaign.size());
	for (const auto& value : m_campaign)
	{
		out.Text(value.first);
		out.Number((uint32_t)value.second);
	}
	const auto ref = [&out](EntityRef entity) { out.Number(entity.index); out.Number(entity.serial); };
	out.Number((uint32_t)m_falling.size());
	for (const EntityRef& castle : m_falling)
		ref(castle);
	out.Number((uint32_t)m_held.size());
	for (const EntityRef& wizard : m_held)
		ref(wizard);
	out.Number((uint32_t)m_volcanoes.size());
	for (const Volcano& volcano : m_volcanoes)
	{
		ref(volcano.mountain);
		out.Number(volcano.place.x);
		out.Number(volcano.place.y);
		out.Number((uint32_t)volcano.mana);
	}
	out.Number((uint32_t)m_orders.size());
	for (const Order& order : m_orders)
	{
		ref(order.thing);
		out.Number((uint32_t)order.command);
		ref(order.target);
		out.Number(order.place.x);
		out.Number(order.place.y);
	}
	out.Text(m_objective.text);
	out.Number((uint32_t)m_objective.goal);
	out.Number(m_objective.place.x);
	out.Number(m_objective.place.y);
	ref(m_objective.thing);
	out.Text(m_objective.group);
	out.Number(m_newObjective);
	ref(m_beacon);
	out.Block(m_land.Save());
	out.Block(m_script->Save());
	return data;
}

bool DlcPlay::Load(const std::vector<uint8_t>& data)
{
	SavedBytes in(data);
	if (in.Text() != m_data.id + " " + m_level.name)
		return false;
	const bool started = in.Number() != 0;
	const int time = (int)in.Number();
	const uint16_t random = (uint16_t)in.Number();
	std::vector<uint32_t> serials(m_serials.size());
	for (uint32_t& serial : serials)
		serial = in.Number();
	std::map<std::string, std::vector<EntityRef>> groups;
	for (uint32_t i = in.Number(); i && in.good; i--)
	{
		std::vector<EntityRef>& group = groups[in.Text()];
		for (uint32_t j = in.Number(); j && in.good; j--)
		{
			EntityRef ref;
			ref.index = in.Number();
			ref.serial = in.Number();
			group.push_back(ref);
		}
	}
	std::deque<Line> lines;
	for (uint32_t i = in.Number(); i && in.good; i--)
	{
		const std::string name = in.Text();
		lines.push_back({ name, (int)in.Number() });
	}
	std::map<std::string, int> campaign;
	for (uint32_t i = in.Number(); i && in.good; i--)
	{
		const std::string name = in.Text();
		campaign[name] = (int)in.Number();
	}
	const auto ref = [&in] { EntityRef entity; entity.index = in.Number(); entity.serial = in.Number(); return entity; };
	std::vector<EntityRef> falling;
	for (uint32_t i = in.Number(); i && in.good; i--)
		falling.push_back(ref());
	std::vector<EntityRef> held;
	for (uint32_t i = in.Number(); i && in.good; i--)
		held.push_back(ref());
	std::vector<Volcano> volcanoes;
	for (uint32_t i = in.Number(); i && in.good; i--)
	{
		Volcano volcano;
		volcano.mountain = ref();
		volcano.place.x = (uint16_t)in.Number();
		volcano.place.y = (uint16_t)in.Number();
		volcano.place.z = 0;
		volcano.mana = (int)in.Number();
		volcanoes.push_back(volcano);
	}
	std::vector<Order> orders;
	for (uint32_t i = in.Number(); i && in.good; i--)
	{
		Order order;
		order.thing = ref();
		order.command = (Command)in.Number();
		order.target = ref();
		order.place.x = (uint16_t)in.Number();
		order.place.y = (uint16_t)in.Number();
		order.place.z = 0;
		orders.push_back(order);
	}
	Objective objective;
	objective.text = in.Text();
	objective.goal = (Goal)in.Number();
	objective.place.x = (uint16_t)in.Number();
	objective.place.y = (uint16_t)in.Number();
	objective.thing = ref();
	objective.group = in.Text();
	const bool newObjective = in.Number() != 0;
	const EntityRef beacon = ref();
	if (objective.goal == Goal::Group && !m_level.groups.count(objective.group))
		return false;
	const std::vector<uint8_t> land = in.Block(), script = in.Block();
	auto instance = std::make_unique<Instance>(m_machine, m_level.script);
	if (!in.good || !instance->Load(script) || !m_land.Load(land))
		return false;
	m_script = std::move(instance);
	m_started = started;
	m_time = time;
	m_machine.random = random;
	m_serials = std::move(serials);
	m_groups = std::move(groups);
	if (!m_shown.empty())
		EndPlayingCdTrackSegment();
	m_lines = std::move(lines);
	m_shown = m_lines; // the first one goes on without its dubbing
	m_falling = std::move(falling);
	m_held = std::move(held);
	m_volcanoes = std::move(volcanoes);
	m_orders = std::move(orders);
	m_objective = std::move(objective);
	m_newObjective = newObjective;
	m_beacon = beacon;
	m_campaign = std::move(campaign);
	return true;
}
