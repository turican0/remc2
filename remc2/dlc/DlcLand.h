#pragma once
#ifndef DLC_LAND_H
#define DLC_LAND_H

// Land of a level that rises from the sea and the walls that open (docs/dlc-format.md, chapter 7.4). It changes only
// the four maps it was given and knows nothing of the engine.

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "DlcData.h"

struct DlcMaps { uint8_t *type, *height, *shading, *angle, *ceiling; }; // 256 x 256

// terrain.land of a level, into the heights of the generator
void DlcAddLand(const DlcLevel& level, uint8_t* height);
// terrain.rooms of a cave; the ceiling and the angles are not there yet when the generator has only the heights
void DlcDigRooms(const DlcLevel& level, uint8_t* height, uint8_t* ceiling, uint8_t* angle);

class DlcLand
{
public:
	static constexpr int Size = 256 * 256;
	static constexpr int Full = 65536; // risen land, closed wall
	static constexpr int WallType = 8; // surface the carpets cannot cross
	static constexpr uint8_t Built = 0x80, Sea = 8, Rock = 8; // of the angle map, in a cave the last one is rock

	// The maps hold the generated land; they get the sea and the walls that do not wait for the land.
	void Start(const DlcLevel& level, const DlcMaps& maps);
	// With `at` the whole plan of the level moves so that the point `around` of the land comes there.
	bool Raise(const std::string& name, int ticks, const DlcPoint* at, std::string& error);
	bool Sink(const std::string& name, int ticks, std::string& error);
	void MoveWall(const std::string& name, bool open);
	bool Tick(); // true: the maps were changed

	bool Risen() const { return m_risen == Full; }
	DlcPoint Place(DlcPoint planned) const { return { (planned.x + m_shift.x) & 255, (planned.y + m_shift.y) & 255 }; }
	bool Inside(const DlcRegion& region, int x, int y) const; // 1/256 of a tile, on the map
	bool Free(int x, int y) const; // tile without a wall and above the sea

	std::vector<uint8_t> Save() const;
	bool Load(const std::vector<uint8_t>& data);

private:
	struct Wall { std::vector<uint16_t> points; int height = 0, closed = Full, goal = Full; };
	using Map = std::array<uint8_t, Size>;

	bool Known(const std::string& name, std::string& error) const;
	void MakeWalls();
	void MakeStaying();
	void MakeDepth();
	void Shift(DlcPoint by);
	void Level(int x, int y);
	void Apply();
	void ApplyCave();
	void Shade(const std::vector<uint8_t>& old);

	const DlcLevel* m_level = nullptr;
	DlcMaps m_maps = {};
	Map m_height, m_type, m_angle, m_shading; // the generated land
	Map m_ceiling; // only of a cave
	Map m_land; // what of it and of the walls is in the map now
	Map m_lastType, m_lastAngle; // written last, another value is from the game
	std::array<uint8_t, Size> m_depth; // under the sea at first
	std::array<bool, Size> m_stays; // never under the sea
	std::map<std::string, Wall> m_walls;
	DlcPoint m_shift;
	int m_risen = Full, m_goal = Full, m_step = Full;
	bool m_changed = false, m_cave = false;
};

#endif //DLC_LAND_H
