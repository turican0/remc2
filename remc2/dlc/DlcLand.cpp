#include "DlcLand.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace
{
	constexpr int wallTicks = 30; // a wall opens so long
	constexpr int homeRadius = 64; // tiles around the middle of the land
	constexpr int flatBorder = 2, slopeBorder = 6; // tiles around what stands where the land comes up

	uint16_t At(int x, int y) { return (uint16_t)((x & 255) | (y & 255) << 8); }

	// a steady random number of a tile; a regular pattern would show on the map
	uint32_t Noise(uint32_t value)
	{
		value = (value ^ value >> 7) * 2654435761u;
		value = (value ^ value >> 15) * 739982445u;
		return value ^ value >> 13;
	}

	// the four corners of a tile
	std::array<uint16_t, 4> Corners(int tile)
	{
		const int x = tile & 255, y = tile >> 8;
		return { At(x, y), At(x + 1, y), At(x, y + 1), At(x + 1, y + 1) };
	}

	bool InPolygon(const std::vector<DlcPoint>& points, int x, int y)
	{
		bool inside = false;
		for (size_t i = 0, j = points.size() - 1; i < points.size(); j = i++)
		{
			const int64_t xi = points[i].x * 256, yi = points[i].y * 256, xj = points[j].x * 256, yj = points[j].y * 256;
			if ((yi > y) != (yj > y) && (x - xi) * std::abs(yj - yi) < (xj - xi) * (y - yi) * (yj > yi ? 1 : -1))
				inside = !inside;
		}
		return inside;
	}

	bool InRegion(const DlcRegion& region, int x, int y)
	{
		const std::vector<DlcPoint>& points = region.points;
		switch (region.shape)
		{
		case DlcRegion::Shape::Circle:
		{
			const int64_t dx = (int16_t)(x - points[0].x * 256), dy = (int16_t)(y - points[0].y * 256), radius = region.radius * 256;
			return dx * dx + dy * dy <= radius * radius;
		}
		case DlcRegion::Shape::Rect:
			return x >= std::min(points[0].x, points[1].x) * 256 && x < (std::max(points[0].x, points[1].x) + 1) * 256
				&& y >= std::min(points[0].y, points[1].y) * 256 && y < (std::max(points[0].y, points[1].y) + 1) * 256;
		default:
			return InPolygon(points, x, y);
		}
	}
}

void DlcAddLand(const DlcLevel& level, uint8_t* height)
{
	for (const DlcAddedLand& land : level.land)
	{
		const DlcRegion& region = level.regions.at(land.region);
		std::vector<bool> inside(DlcLand::Size);
		for (int i = 0; i < DlcLand::Size; i++)
			inside[i] = InRegion(region, (i & 255) * 256, (i >> 8) * 256);
		for (int i = 0; i < DlcLand::Size; i++)
		{
			if (!inside[i])
				continue;
			int nearest = land.shore * land.shore; // square of the distance to the outside
			for (int dy = -land.shore; dy <= land.shore; dy++)
				for (int dx = -land.shore; dx <= land.shore; dx++)
					if (dx * dx + dy * dy < nearest && !inside[At((i & 255) + dx, (i >> 8) + dy)])
						nearest = dx * dx + dy * dy;
			height[i] = (uint8_t)std::max<int>(height[i], (int)(land.height * std::sqrt((double)nearest) / land.shore));
		}
	}
}

void DlcDigRooms(const DlcLevel& level, uint8_t* height, uint8_t* ceiling, uint8_t* angle)
{
	constexpr int far = 4, deep = 70; // the walls rise to the middle of the nearest room, height of the rock behind them
	if (level.rooms.empty())
		return;
	std::vector<int> floors(DlcLand::Size, -1), tops(DlcLand::Size); // -1: rock, 0: lava
	for (const DlcRoom& room : level.rooms)
	{
		const DlcRegion& region = level.regions.at(room.region);
		for (int i = 0; i < DlcLand::Size; i++)
		{
			if (!InRegion(region, (i & 255) * 256, (i >> 8) * 256))
				continue;
			const uint32_t noise = Noise(i);
			const int range = 2 * room.rough + 1;
			const int floor = room.floor ? std::clamp(room.floor + (int)(noise % range) - room.rough, 1, 240) : 0;
			const int top = std::clamp(room.ceiling + (int)(noise / 64 % range) - room.rough, floor + 4, 254);
			floors[i] = floors[i] >= 0 ? std::min(floors[i], floor) : floor;
			tops[i] = std::max(tops[i], top);
		}
	}
	for (const DlcSpike& spike : level.spikes)
		for (int dy = -spike.radius; dy <= spike.radius; dy++)
			for (int dx = -spike.radius; dx <= spike.radius; dx++)
			{
				const uint16_t at = At(spike.at.x + dx, spike.at.y + dy);
				const double part = 1 - std::sqrt((double)dx * dx + dy * dy) / spike.radius;
				if (floors[at] < 0 || part <= 0)
					continue;
				const int floor = floors[at] + (int)(spike.floor * part), top = tops[at] - (int)(spike.ceiling * part);
				floors[at] = top - floor < 4 ? -1 : floor; // where they meet there is a column of rock
				tops[at] = top;
			}
	for (int i = 0; i < DlcLand::Size; i++)
	{
		int middle = floors[i], nearest = far * far + 1;
		if (floors[i] < 0)
		{
			middle = deep;
			for (int dy = -far; dy <= far; dy++)
				for (int dx = -far; dx <= far; dx++)
				{
					const uint16_t at = At((i & 255) + dx, (i >> 8) + dy);
					if (floors[at] >= 0 && dx * dx + dy * dy < nearest)
					{
						nearest = dx * dx + dy * dy;
						middle = (floors[at] + tops[at]) / 2;
					}
				}
		}
		height[i] = (uint8_t)middle;
		if (!ceiling)
			continue;
		ceiling[i] = (uint8_t)(floors[i] >= 0 ? tops[i] : middle - 1); // as 224B40
		angle[i] = (uint8_t)(floors[i] >= 0 ? angle[i] & ~DlcLand::Rock : angle[i] | DlcLand::Rock);
	}
}

void DlcLand::Start(const DlcLevel& level, const DlcMaps& maps)
{
	m_level = &level;
	m_maps = maps;
	m_cave = level.mapType == "cave" && maps.ceiling;
	if (m_cave)
		memcpy(m_ceiling.data(), maps.ceiling, Size);
	memcpy(m_height.data(), maps.height, Size);
	memcpy(m_type.data(), maps.type, Size);
	memcpy(m_angle.data(), maps.angle, Size);
	memcpy(m_shading.data(), maps.shading, Size);
	m_land = m_height;
	m_lastType = m_type;
	m_lastAngle = m_angle;
	m_shift = DlcPoint();
	m_risen = m_goal = level.sunk.empty() ? Full : 0;
	m_step = Full;
	m_walls.clear();
	MakeWalls();
	MakeStaying();
	MakeDepth();
	Apply();
}

void DlcLand::MakeWalls()
{
	for (const auto& item : m_level->walls)
	{
		Wall& wall = m_walls[item.first];
		wall.height = item.second.height;
		wall.points.clear();
		for (const std::vector<DlcPoint>& line : item.second.lines)
			for (size_t i = 0; i + 1 < line.size(); i++)
			{
				const DlcPoint a = line[i], b = line[i + 1];
				const int steps = std::max({ std::abs(b.x - a.x), std::abs(b.y - a.y), 1 });
				for (int step = 0; step <= steps; step++)
				{
					const DlcPoint at = Place({ (int)std::floor(a.x + (b.x - a.x) * (double)step / steps + 0.5), (int)std::floor(a.y + (b.y - a.y) * (double)step / steps + 0.5) });
					for (const uint16_t point : Corners(At(at.x, at.y))) // two points wide, it has a flat top
						wall.points.push_back(point);
				}
			}
		std::sort(wall.points.begin(), wall.points.end());
		wall.points.erase(std::unique(wall.points.begin(), wall.points.end()), wall.points.end());
	}
}

void DlcLand::MakeStaying()
{
	m_stays.fill(false);
	for (const auto& land : m_level->sunk)
		for (const std::string& name : land.second.except)
			for (int i = 0; i < Size; i++)
				if (Inside(m_level->regions.at(name), (i & 255) * 256, (i >> 8) * 256))
					m_stays[i] = true;
}

// The land around the middle comes up as one piece, higher mountains far away do not hold it back.
void DlcLand::MakeDepth()
{
	Map top = m_height;
	for (const auto& wall : m_walls)
		for (const uint16_t point : wall.second.points)
			top[point] = (uint8_t)std::max<int>(top[point], std::min(255, m_height[point] + wall.second.height));
	const DlcSunk* sunk = m_level->sunk.empty() ? nullptr : &m_level->sunk.begin()->second;
	const DlcPoint home = sunk ? Place(sunk->around) : DlcPoint();
	uint8_t highest = 0;
	for (int i = 0; i < Size; i++)
		if (!sunk || !sunk->hasAround || std::max(std::abs((int8_t)((i & 255) - home.x)), std::abs((int8_t)((i >> 8) - home.y))) <= homeRadius)
			highest = std::max(highest, top[i]);
	for (int i = 0; i < Size; i++)
		m_depth[i] = std::max(highest, top[i]);
}

bool DlcLand::Inside(const DlcRegion& region, int x, int y) const
{
	return InRegion(region, (x - m_shift.x * 256) & 0xffff, (y - m_shift.y * 256) & 0xffff);
}

bool DlcLand::Free(int x, int y) const
{
	const uint16_t at = At(x, y);
	if (m_cave)
		return !(m_maps.angle[at] & Rock);
	if (m_maps.type[at] == WallType || m_lastType[at] == WallType)
		return false;
	for (const uint16_t corner : Corners(at))
		if (!m_maps.height[corner])
			return false;
	return true;
}

bool DlcLand::Known(const std::string& name, std::string& error) const
{
	if (m_level->sunk.count(name))
		return true;
	error = "there is no sunk land " + name;
	return false;
}

bool DlcLand::Raise(const std::string& name, int ticks, const DlcPoint* at, std::string& error)
{
	if (!Known(name, error))
		return false;
	if (at)
	{
		const DlcSunk& sunk = m_level->sunk.at(name);
		if (!sunk.hasAround || m_risen)
		{
			error = !sunk.hasAround ? "the land " + name + " has no around in level.json" : "the land " + name + " is not under the sea";
			return false;
		}
		Shift({ (at->x - sunk.around.x - m_shift.x) & 255, (at->y - sunk.around.y - m_shift.y) & 255 });
		Level(at->x, at->y);
	}
	m_goal = Full;
	m_step = std::max(1, Full / std::max(1, ticks));
	return true;
}

bool DlcLand::Sink(const std::string& name, int ticks, std::string& error)
{
	if (!Known(name, error))
		return false;
	m_goal = 0;
	m_step = std::max(1, Full / std::max(1, ticks));
	return true;
}

void DlcLand::MoveWall(const std::string& name, bool open)
{
	m_walls.at(name).goal = open ? 0 : Full;
}

// Everything is under the sea, so only the plan moves.
void DlcLand::Shift(DlcPoint by)
{
	for (Map* map : { &m_height, &m_type, &m_angle, &m_shading })
	{
		const Map old = *map;
		for (int i = 0; i < Size; i++)
			(*map)[At((i & 255) + by.x, (i >> 8) + by.y)] = old[i];
	}
	m_shift = Place(by);
	MakeWalls();
	MakeStaying();
}

// Flat land under what stands there already, so that it comes up as it is.
void DlcLand::Level(int x, int y)
{
	const uint8_t height = std::max<uint8_t>(m_height[At(x, y)], 1);
	constexpr int border = flatBorder + slopeBorder;
	std::vector<uint8_t> far(Size, border);
	for (int i = 0; i < Size; i++)
	{
		if (!m_maps.height[i] && !m_maps.type[i] && !(m_maps.angle[i] & Built))
			continue;
		for (int dy = -border; dy <= border; dy++)
			for (int dx = -border; dx <= border; dx++)
			{
				uint8_t& distance = far[At((i & 255) + dx, (i >> 8) + dy)];
				distance = std::min<uint8_t>(distance, (uint8_t)std::max(std::abs(dx), std::abs(dy)));
			}
	}
	for (int i = 0; i < Size; i++)
	{
		if (far[i] >= border)
			continue;
		const int slope = std::max(0, far[i] - flatBorder);
		m_height[i] = (uint8_t)std::max(1, (height * (slopeBorder - slope) + m_height[i] * slope) / slopeBorder);
		if (!m_type[i])
			m_type[i] = m_type[At(x, y)];
	}
	MakeDepth();
}

bool DlcLand::Tick()
{
	bool moves = m_changed;
	m_changed = false;
	const auto move = [&moves](int& value, int goal, int step)
	{
		if (value == goal)
			return;
		value = value < goal ? std::min(goal, value + step) : std::max(goal, value - step);
		moves = true;
	};
	move(m_risen, m_goal, m_step);
	for (auto& wall : m_walls)
		move(wall.second.closed, wall.second.goal, Full / wallTicks);
	if (moves)
		Apply();
	return moves;
}

// A wall in a cave: the floor and the ceiling meet.
void DlcLand::ApplyCave()
{
	const std::vector<uint8_t> old(m_maps.height, m_maps.height + Size);
	std::map<uint16_t, int> closed;
	for (const auto& item : m_walls)
		for (const uint16_t point : item.second.points)
			closed[point] = std::max(closed[point], item.second.closed);
	for (const auto& point : closed)
	{
		const uint16_t i = point.first;
		if (m_angle[i] & Rock)
			continue;
		const int floor = m_height[i], ceiling = m_ceiling[i], middle = (floor + ceiling) / 2;
		m_maps.height[i] = (uint8_t)(floor + (int64_t)(middle - floor) * point.second / Full);
		const int above = ceiling - (int)((int64_t)(ceiling - middle) * point.second / Full);
		const bool rock = above <= m_maps.height[i];
		m_maps.ceiling[i] = (uint8_t)(rock ? m_maps.height[i] - 1 : above);
		m_maps.angle[i] = (uint8_t)(rock ? m_maps.angle[i] | Rock : m_maps.angle[i] & ~Rock);
	}
	Shade(old);
}

void DlcLand::Apply()
{
	if (m_cave)
	{
		ApplyCave();
		return;
	}
	std::vector<uint8_t> walls(Size), old(m_maps.height, m_maps.height + Size);
	for (const auto& item : m_walls)
	{
		const uint8_t height = (uint8_t)((int64_t)item.second.height * item.second.closed / Full);
		for (const uint16_t point : item.second.points)
			walls[point] = std::max(walls[point], height);
	}
	for (int i = 0; i < Size; i++)
	{
		const int full = std::min(255, m_height[i] + walls[i]);
		const int land = m_stays[i] ? full : std::max(0, full - (int)(((int64_t)m_depth[i] * (Full - m_risen) + Full - 1) / Full));
		m_maps.height[i] = (uint8_t)std::clamp(m_maps.height[i] + land - m_land[i], 0, 255);
		m_land[i] = (uint8_t)land;
	}
	for (int i = 0; i < Size; i++)
	{
		bool wall = false, above = m_risen == Full;
		for (const uint16_t corner : Corners(i))
		{
			wall |= walls[corner] != 0;
			above |= m_land[corner] != 0;
		}
		// the ground does not change where the game built something meanwhile
		if (m_maps.type[i] != m_lastType[i] || ((m_maps.angle[i] ^ m_lastAngle[i]) & Built))
			continue;
		m_maps.type[i] = m_lastType[i] = !above ? 0 : wall ? WallType : m_type[i];
		m_maps.angle[i] = m_lastAngle[i] = !above ? 0 : wall ? (uint8_t)((m_angle[i] & ~Sea) | Built) : m_angle[i];
	}
	for (int i = 0; i < Size; i++)
	{
		const int x = i & 255, y = i >> 8;
		if (m_risen != Full && m_maps.type[i] == 0 && m_maps.type[i] == m_lastType[i]) // as MarkWaterEdges_43D50
		{
			bool open = !m_maps.type[At(x - 1, y)] && !m_maps.type[At(x, y - 1)] && !m_maps.type[At(x - 1, y - 1)];
			for (int near = 0; near < 9 && open; near++)
				open = !m_maps.height[At(x + near % 3 - 1, y + near / 3 - 1)];
			m_maps.angle[i] = m_lastAngle[i] = open ? Sea : 0;
		}
	}
	Shade(old);
}

void DlcLand::Shade(const std::vector<uint8_t>& old)
{
	for (int i = 0; i < Size; i++)
	{
		const int x = i & 255, y = i >> 8;
		const uint16_t before = At(x - 1, y - 1), after = At(x + 1, y + 1);
		if (old[before] == m_maps.height[before] && old[after] == m_maps.height[after])
			continue;
		// as ComputeTerrainShading_44D00, but a tile of flat ground always takes the same value
		int shade = (int8_t)(m_maps.height[before] - m_maps.height[after] + 32);
		if (shade == 32)
			shade = 28 + Noise(i) % 9;
		else if (shade < 28)
			shade = (shade & 3) + 28;
		else if (shade > 40)
			shade = (shade & 7) + 40;
		m_maps.shading[i] = (uint8_t)(m_level->mapType == "day" ? shade : 64 - shade);
	}
}

// ---- saved games ----

std::vector<uint8_t> DlcLand::Save() const
{
	std::vector<uint8_t> data;
	const auto number = [&data](int value) { for (int i = 0; i < 4; i++) data.push_back((uint8_t)((uint32_t)value >> 8 * i)); };
	for (const int value : { m_shift.x, m_shift.y, m_risen, m_goal, m_step, (int)m_walls.size() })
		number(value);
	for (const auto& wall : m_walls)
	{
		number(wall.second.closed);
		number(wall.second.goal);
	}
	for (const Map* map : { &m_height, &m_type, &m_angle, &m_shading, &m_land, &m_lastType, &m_lastAngle })
		data.insert(data.end(), map->begin(), map->end());
	if (m_cave)
		data.insert(data.end(), m_ceiling.begin(), m_ceiling.end());
	return data;
}

bool DlcLand::Load(const std::vector<uint8_t>& data)
{
	const size_t numbers = 6 + 2 * m_walls.size();
	if (data.size() != numbers * 4 + (m_cave ? 8 : 7) * Size)
		return false;
	std::vector<int> values(numbers);
	for (size_t i = 0; i < numbers * 4; i++)
		values[i / 4] = (int)((uint32_t)values[i / 4] | (uint32_t)data[i] << 8 * (i % 4));
	const auto amount = [](int value) { return value >= 0 && value <= Full; };
	if (values[5] != (int)m_walls.size() || values[4] < 1)
		return false;
	for (size_t i = 0; i < numbers; i++)
		if (i != 5 && !amount(values[i]))
			return false;
	m_shift = { values[0] & 255, values[1] & 255 };
	m_risen = values[2];
	m_goal = values[3];
	m_step = values[4];
	size_t next = 6;
	for (auto& wall : m_walls)
	{
		wall.second.closed = values[next++];
		wall.second.goal = values[next++];
	}
	size_t at = numbers * 4;
	for (Map* map : { &m_height, &m_type, &m_angle, &m_shading, &m_land, &m_lastType, &m_lastAngle })
	{
		memcpy(map->data(), &data[at], Size);
		at += Size;
	}
	if (m_cave)
		memcpy(m_ceiling.data(), &data[at], Size);
	MakeWalls();
	MakeStaying();
	MakeDepth();
	return true;
}
