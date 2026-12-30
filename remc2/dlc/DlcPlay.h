#pragma once
#ifndef DLC_PLAY_H
#define DLC_PLAY_H

// The running level of a DLC: its script, land, groups and texts in the engine.

#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "DlcData.h"
#include "DlcLand.h"
#include "McsScript.h"

#include "../engine/global_types.h"

class DlcPlay : public Mcs::Host
{
public:
	DlcPlay(const DlcData& data, const DlcLevel& level, std::map<std::string, int>& campaign);
	~DlcPlay();

	void Start(); // the land is generated, no entity exists yet
	void Tick();
	void NewEntity(size_t index) { m_serials[index]++; m_pictures.erase((int)index); }
	int SpellCost(int spell) const { const auto cost = m_costs.find(spell); return cost == m_costs.end() ? -1 : cost->second; } // -1: as in the game
	int Picture(const type_entity_0x6E8E* entity) const; // which of those of the level it has
	int OwnThing(const type_entity_0x6E8E* entity) const; // the index in the level, -1: a statue of the game
	bool Spawned(const type_entity_0x6E8E* entity) const; // belongs to a group
	const std::string& Next() const { return m_next; } // level.complete(next), may be empty
	bool Sleeps(type_entity_0x6E8E* creature); // stands still until something hits it
	bool Held(type_entity_0x6E8E* wizard); // stands still and nothing hurts him
	std::string Text() const; // on the screen now, in the letters of the game, may be empty
	std::string ObjectiveText() const;
	void Targets(std::vector<axis_3d>& places, bool& ground); // of the objective, for the map
	std::vector<uint8_t> Save() const;
	bool Load(const std::vector<uint8_t>& data, bool onlyTest = false); // the test changes nothing

	bool Alive(Mcs::EntityRef entity) override;
	Mcs::Value GetValue(Mcs::Instance& script, int value) override;
	Mcs::Value GetProperty(Mcs::Instance& script, Mcs::EntityRef entity, int property) override;
	void SetProperty(Mcs::Instance& script, Mcs::EntityRef entity, int property, const Mcs::Value& value) override;
	Mcs::CallResult Call(Mcs::Instance& script, int function, const std::vector<Mcs::Value>& arguments) override;
	Mcs::Value CallMethod(Mcs::Instance& script, Mcs::EntityRef entity, int method, const std::vector<Mcs::Value>& arguments) override;
	void Native(Mcs::Instance& script, int event, const std::vector<Mcs::Value>& arguments) override;

private:
	struct Line { std::string name; int ticks; };
	enum class Command { Attack, Go, Guard, Follow, Flee, Free, Sleep };
	struct Order { Mcs::EntityRef thing; Command command; Mcs::EntityRef target; axis_3d place; }; // the target or the place
	enum class Goal { None, Place, Thing, Group };
	struct Objective { std::string text; Goal goal = Goal::None; axis_3d place{}; Mcs::EntityRef thing; std::string group; };
	struct Volcano { Mcs::EntityRef mountain; axis_3d place; int mana; };

	Mcs::EntityRef Ref(const type_entity_0x6E8E* entity) const;
	type_entity_0x6E8E* Thing(Mcs::EntityRef entity) const;
	type_entity_0x6E8E* Player() const;
	type_entity_0x6E8E* Castle(const type_entity_0x6E8E* wizard) const;
	axis_3d Place(const Mcs::Value& value) const;
	axis_3d Ground(int x, int y) const;
	Mcs::EntityRef Nearest(const std::string& kind, axis_3d place, int range);
	bool MoveTo(type_entity_0x6E8E* thing, axis_3d place, int step);
	void Bolt(axis_3d from, axis_3d to);
	DlcPoint RandomTile(const DlcRegion& region);
	type_entity_0x6E8E* Create(const std::string& type, axis_3d place, const DlcGroupItem* item = nullptr, bool quiet = false);
	type_entity_0x6E8E* AddWizard(const std::string& name, axis_3d place);
	bool WakeWizard(int slot, axis_3d place);
	void RemoveWizard(int slot);
	void TakeSpell(type_entity_0x6E8E* wizard, int spell);
	void GiveSpell(type_entity_0x6E8E* wizard, int spell, int level, int cost); // cost -1: as in the game
	void KeepCosts();
	int PictureCount(const type_entity_0x6E8E* entity) const;
	int FirstPicture(const type_entity_0x6E8E* entity) const;
	bool LooksAt(const type_entity_0x6E8E* wizard, axis_3d place, int range, int angle) const;
	void Show(type_entity_0x6E8E* thing, bool visible);
	void Damage(type_entity_0x6E8E* thing, int amount);
	void DropCastle(const type_entity_0x6E8E* wizard);
	void MoveVolcanoes();
	bool JoinSpheres();
	Mcs::Value Spawn(const std::string& name);
	std::vector<Mcs::EntityRef> Things(const Mcs::Value& what);
	std::vector<Mcs::EntityRef> Living(const std::string& group);
	int Queue(const std::string& line); // ticks to its end
	void ShowLines();
	void Speak(const std::string& line);
	void Sound(const std::string& name, const Mcs::Value* place);
	void GiveOrder(const std::vector<Mcs::Value>& arguments);
	bool Obey(const Order& order); // false: it is over
	void SetObjective(const std::vector<Mcs::Value>& arguments);
	void ShowObjective(); // its text when it is new, the smoke at its place
	void MoveLand();
	void NotYet(const std::string& name);

	const DlcData& m_data;
	const DlcLevel& m_level;
	std::map<std::string, int>& m_campaign; // campaign.set
	DlcLand m_land;
	Mcs::Machine m_machine;
	std::unique_ptr<Mcs::Instance> m_script;
	bool m_started = false;
	std::string m_next;
	int m_time = 0;
	std::vector<uint32_t> m_serials;
	std::map<std::string, std::vector<Mcs::EntityRef>> m_groups; // created
	std::deque<Line> m_lines; // the time of the script
	std::deque<Line> m_shown; // the same with the length of the dubbing, never read by the script
	std::vector<Order> m_orders;
	Objective m_objective;
	bool m_newObjective = false; // its text was not shown yet
	Mcs::EntityRef m_beacon; // smoke
	std::vector<Mcs::EntityRef> m_falling; // castles
	std::vector<Volcano> m_volcanoes;
	std::vector<Mcs::EntityRef> m_held; // wizards
	std::map<int, int> m_costs; // of the spells of the player, other than in the game
	std::map<int, int> m_pictures; // the index of the entity, 0 is not there
	std::map<std::string, bool> m_reported;
};

bool DlcSpeak(const DlcData& data, const std::string& text); // its dubbing, false: there is none
bool DlcPlayable(const std::string& type); // mc2:goat: this version of the game can create it
std::string DlcGameLetters(const std::string& text); // UTF-8 to the letters of the fonts

#endif //DLC_PLAY_H
