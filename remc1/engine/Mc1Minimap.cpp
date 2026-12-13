#include "Mc1Minimap.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "Mc1Blocks.h"
#include "Mc1Files.h"
#include "Mc1Game.h"
#include "Mc1Graphics.h"
#include "Mc1Shared.h"
#include "../../remc2/engine/CommandLineParser.h"
#include "../../remc2/engine/read_config.h"

static_assert(MAP_SPANS_COUNT / 2 >= GAME_RES_MAX_HEIGHT, "the rows of the minimap in mapSpans_F4960");
int16_t (* const minimapRows_12C1F0_12C1E0)[2] = reinterpret_cast<int16_t (*)[2]>(mapSpans_F4960);

// 99B58: two palette colours of each player (the dots and the names)
const uint8_t playerColors_99B58_99B58[8][2] = {
	{ 0xB7, 0x71 }, { 0x7D, 0x7A }, { 0x9D, 0x9A }, { 0x07, 0x5A }, { 0x1D, 0x1B }, { 0xDD, 0xDA }, { 0x3C, 0x39 }, { 0x10, 0x0E },
};

static Type_Mc1Entity* Entities()
{
	return mc1Entities;
}

static int16_t ReadS16(const uint8_t* data)
{
	int16_t value;
	memcpy(&value, data, sizeof(value));
	return value;
}

// the player of a wizard (playerData + 30h)
static int16_t PlayerOf(const Type_Mc1Entity& wizard)
{
	return ReadS16(wizard.playerData_0xA0_160 + 0x30);
}

static const uint8_t* PlayerColor(int16_t player, int index)
{
	return &playerColors_99B58_99B58[0][0] + player * 2 + index;
}

// port: as MC2 (GetFixedMapWalk, MapProjection; --use_old_map_drawing the original) the terrain of the map in the
// same scale along the rows as from row to row (the original stretched the rows by height / width, so the marks
// moved over the terrain as the map turned), the walk with 8 bits of a world unit, each pixel showing the world at
// its centre, and the marks at the floor of their exact place
constexpr int32_t mapWalkFracBits = 8;

static bool FixedMapDrawing()
{
	return !CommandLineParams.DoUseOldMapDrawing();
}

static int32_t FloorDiv(int64_t value, int64_t divisor)
{
	int64_t result = value / divisor;
	if (value % divisor < 0)
		result--;
	return (int32_t)result;
}

// a world offset to the minimap (from its centre): the original (cosK, sinK of 0x10000 / scale) or exact
struct Mc1MapProjection
{
	int32_t cosK;
	int32_t sinK;
	int64_t cos;
	int64_t sin;
	int64_t divisor;

	int32_t X(int32_t dx, int32_t dy) const
	{
		return FixedMapDrawing() ? FloorDiv(dx * cos + dy * sin, divisor) : (cosK * dx - dy * sinK) >> 16;
	}

	int32_t Y(int32_t dx, int32_t dy) const
	{
		return FixedMapDrawing() ? FloorDiv(dy * cos - dx * sin, divisor) : (dx * sinK + dy * cosK) >> 16;
	}
};

void DrawMinimapTerrain_49300_49640(int32_t screenX, int32_t screenY, int32_t worldX, int32_t worldY, int32_t width, int32_t height,
	int32_t yaw, int32_t scale, int32_t /*unused*/, int32_t mode)
{
	if (*videoMode_12F02E_12F01E & 1)
	{
		screenX >>= 1;
		screenY >>= 1;
		width >>= 1;
		height >>= 1;
		scale *= 2;
	}
	// port: the rows of the minimap (a scaled one in the 640 UI) within the buffer
	if (height > GAME_RES_MAX_HEIGHT)
		height = GAME_RES_MAX_HEIGHT;
	uint8_t* screen = *workScreen_12EFF4_12EFE4 + screenX + screenY * *screenWidth_12EFF0_12EFE0;
	if (mode)
	{
		for (int32_t y = 0; y < height; y++)
		{
			minimapRows_12C1F0_12C1E0[y][0] = (int16_t)width;
			minimapRows_12C1F0_12C1E0[y][1] = 0;
		}
	}
	else
	{
		// the circle from the middle row up and down: sqrt(1 - y * y) of the distances table
		const int32_t half = height / 2;
		const int32_t step = 0x1000000 / (height >> 1);
		const int32_t radius = width >> 1;
		int32_t t = 0;
		for (int32_t i = 0; i < half; i++, t += step)
		{
			const int32_t v = tables_B7934_B7924.distances_0x14300[t >> 16] * radius >> 8;
			minimapRows_12C1F0_12C1E0[half + i][0] = minimapRows_12C1F0_12C1E0[half - 1 - i][0] = (int16_t)(radius + v);
			minimapRows_12C1F0_12C1E0[half + i][1] = minimapRows_12C1F0_12C1E0[half - 1 - i][1] = (int16_t)(radius - v);
		}
	}
	yaw &= 0x7FF;
	// the steps of the map (8.8) along a row and from row to row
	int32_t sinS = Maths::sin_DB750[yaw] * scale >> 16;
	int32_t cosS = Maths::sin_DB750[512 + yaw] * scale >> 16;
	int32_t stepY = sinS * height / width;
	int32_t stepX = cosS * height / width;
	int32_t rowX = worldX - (stepX * width - sinS * height) / 2;
	int32_t rowY = worldY - (stepY * width + cosS * height) / 2;
	int32_t fracBits = 0;
	if (FixedMapDrawing())
	{
		// world units << 16 per pixel, the same both ways; the centre of the pixel (0, 0) twice from the middle
		const int64_t sinStep = (int64_t)scale * Maths::sin_DB750[yaw];
		const int64_t cosStep = (int64_t)scale * Maths::sin_DB750[512 + yaw];
		const int32_t shift = 16 - mapWalkFracBits;
		const int64_t half = (int64_t)1 << (shift - 1);
		const int64_t column2 = 1 - 2 * (width / 2);
		const int64_t row2 = 1 - 2 * (height / 2);
		fracBits = mapWalkFracBits;
		stepX = (int32_t)((cosStep + half) >> shift);
		stepY = (int32_t)((sinStep + half) >> shift);
		sinS = stepY;
		cosS = stepX;
		rowX = ((int32_t)(uint16_t)worldX << mapWalkFracBits) + (int32_t)((column2 * cosStep - row2 * sinStep + 2 * half) >> (shift + 1));
		rowY = ((int32_t)(uint16_t)worldY << mapWalkFracBits) + (int32_t)((column2 * sinStep + row2 * cosStep + 2 * half) >> (shift + 1));
	}
	const uint8_t* fades = &tables_B7934_B7924.fades_0x0000[0][0];
	for (int32_t y = 0; y < height; y++, screen += *screenWidth_12EFF0_12EFE0, rowX -= sinS, rowY += cosS)
	{
		const int32_t start = minimapRows_12C1F0_12C1E0[y][1];
		const int32_t end = minimapRows_12C1F0_12C1E0[y][0];
		uint32_t mapX = stepX * start + rowX;
		uint32_t mapY = stepY * start + rowY;
		uint8_t* pixel = screen + start;
		uint32_t count = end - start;
		do
		{
			const uint16_t tile = (uint16_t)(((mapX >> (8 + fracBits)) & 0xFF) | ((mapY >> fracBits) & 0xFF00));
			const uint8_t color = fades[mapShading_EC1E0_EC1D0[tile] << 8 | tables_B7934_B7924.blockColors_0x14000[mapTerrainType_CC1E0_CC1D0[tile]]];
			*pixel = mode ? color : tables_B7934_B7924.blend_0x4000[*pixel][color];
			pixel++;
			mapX += stepX;
			mapY += stepY;
		} while (--count);
	}
}

// a world position to the minimap, false out of the rows
static bool MinimapPoint(const Type_Mc1Position& position, int32_t worldX, int32_t worldY, const Mc1MapProjection& projection, int32_t centreX,
	int32_t centreY, int32_t width, int32_t height, int32_t* x, int32_t* y)
{
	const int32_t dx = (int16_t)(position.x - worldX);
	const int32_t dy = (int16_t)(position.y - worldY);
	*x = projection.X(dx, dy) + centreX;
	if (*x < 0 || *x >= width)
		return false;
	*y = projection.Y(dx, dy) + centreY;
	if (*y < 0 || *y >= height)
		return false;
	return *x >= minimapRows_12C1F0_12C1E0[*y][1] && *x < minimapRows_12C1F0_12C1E0[*y][0];
}

// port: a point of the minimap within its rows
static bool InMinimap(int32_t x, int32_t y, int32_t width, int32_t height)
{
	return x >= 0 && x < width && y >= 0 && y < height && x >= minimapRows_12C1F0_12C1E0[y][1] && x < minimapRows_12C1F0_12C1E0[y][0];
}

// port: a castle out of the map at its edge, towards the castle (the way to it): the farthest point on the line from
// the centre where the flag (left, top, right, bottom from the point) fits in the rows of the map
static bool MinimapEdgePoint(const Type_Mc1Position& position, int32_t worldX, int32_t worldY, const Mc1MapProjection& projection,
	int32_t centreX, int32_t centreY, int32_t width, int32_t height, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t* x, int32_t* y)
{
	const int32_t dx = (int16_t)(position.x - worldX);
	const int32_t dy = (int16_t)(position.y - worldY);
	const int64_t toX = projection.X(dx, dy);
	const int64_t toY = projection.Y(dx, dy);
	const int32_t length = (int32_t)std::sqrt((double)(toX * toX + toY * toY));
	if (length <= 0)
		return false;
	for (int32_t r = (std::min)(length, width + height); r > 0; r--)
	{
		const int32_t px = centreX + (int32_t)(toX * r / length);
		const int32_t py = centreY + (int32_t)(toY * r / length);
		if (InMinimap(px - left, py - top, width, height) && InMinimap(px + right, py - top, width, height)
			&& InMinimap(px - left, py + bottom, width, height) && InMinimap(px + right, py + bottom, width, height))
		{
			*x = px;
			*y = py;
			return true;
		}
	}
	return false;
}

// port: the radius of the dots of the map by their size (markScale): 0 a pixel (320), 1 a cross of 5 pixels (640x480),
// then filled discs growing with the resolution
static int32_t MarkRadius(uint8_t markScale)
{
	return markScale <= 1 ? 0 : (markScale + 1) / 2;
}

// port: a dot of the map as a filled disc of the radius centred on (x, y), within the rows of the minimap: 0 a pixel,
// 1 a cross of 5 pixels, more round (x^2 + y^2 <= r^2 + r)
static void DrawMarkDisc(uint8_t* screen, uint32_t pitch, int32_t x, int32_t y, int32_t width, int32_t height, int32_t radius, uint8_t color)
{
	const int32_t limit = radius <= 1 ? radius * radius : radius * radius + radius;
	for (int32_t dy = -radius; dy <= radius; dy++)
	{
		const int32_t py = y + dy;
		if (py < 0 || py >= height)
			continue;
		for (int32_t dx = -radius; dx <= radius; dx++)
		{
			const int32_t px = x + dx;
			if (dx * dx + dy * dy > limit || px < 0 || px >= width)
				continue;
			if (px < minimapRows_12C1F0_12C1E0[py][1] || px >= minimapRows_12C1F0_12C1E0[py][0])
				continue;
			screen[px + py * pitch] = color;
		}
	}
}

void DrawMinimapEntities_48710_48A50(int32_t screenX, int32_t screenY, int32_t worldX, int32_t worldY, int32_t width, int32_t height,
	int32_t yaw, int32_t scale, int32_t /*unused*/, int32_t /*mode*/, uint8_t uiScale)
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Settings_AE408_AE3F8* settings = mc1Settings_AE408_AE3F8;
	if (*videoMode_12F02E_12F01E & 1)
	{
		screenX >>= 1;
		screenY >>= 1;
		scale *= 2;
		width >>= 1;
		height >>= 1;
		uiScale = 1; // port: the low res UI stays the original
	}
	if (height > GAME_RES_MAX_HEIGHT)
		height = GAME_RES_MAX_HEIGHT;
	uint8_t* screen = *workScreen_12EFF4_12EFE4 + screenX + screenY * *screenWidth_12EFF0_12EFE0;
	const int32_t k = 0x10000 / scale;
	const int32_t centreX = width / 2;
	const int32_t centreY = height / 2;
	yaw &= 0x7FF;
	const int32_t sinK = -(Maths::sin_DB750[yaw] * k) >> 16;
	const int32_t cosK = k * Maths::sin_DB750[512 + yaw] >> 16;
	const Mc1MapProjection projection = { cosK, sinK, Maths::sin_DB750[512 + yaw], Maths::sin_DB750[yaw], (int64_t)scale << 16 };
	const uint8_t markScale = (*videoMode_12F02E_12F01E & 1) ? 1 : (uint8_t)(MapMarkScale(uiScale) + 1);
	const uint8_t iconScale = (*videoMode_12F02E_12F01E & 1) ? 1 : MapIconScale(uiScale);
	const int32_t markOffset = CalculateScaleOffset(markScale);
	const int32_t blipShift = markOffset - CalculateScaleOffset(uiScale);
	const uint32_t pitch = *screenWidth_12EFF0_12EFE0;
	SetFont_5A3C0_5A8D0(1);
	Type_Mc1Entity& wizard = Entities()[state->players_0x340B_13323[state->currentPlayer_0x08_8].entityIndex_0x0A_10];
	// the spell 5 (playerData + 2AEh) shows the names of the players
	int32_t showNames = 0;
	if (const int16_t spell = ReadS16(wizard.playerData_0xA0_160 + 0x2AE))
		showNames = Entities()[spell].word_0x30_48;

	// the dotted line from the wizard to its castle (playerData + 32h), moving with the frames
	if (const uint16_t castle = (uint16_t)ReadS16(wizard.playerData_0xA0_160 + 0x32))
	{
		int32_t dx = (int16_t)(wizard.position_0x48_72.x - worldX);
		int32_t dy = (int16_t)(wizard.position_0x48_72.y - worldY);
		const int32_t fromX = projection.X(dx, dy) + centreX;
		const int32_t fromY = projection.Y(dx, dy) + centreY;
		const Type_Mc1Position& to = Entities()[castle].position_0x48_72;
		dx = (int16_t)(to.x - worldX);
		dy = (int16_t)(to.y - worldY);
		const int32_t toX = projection.X(dx, dy) + centreX;
		const int32_t toY = projection.Y(dx, dy) + centreY;
		const int32_t length = IntegerSqrt_410CE_4140E((toX - fromX) * (toX - fromX) + (toY - fromY) * (toY - fromY));
		const uint16_t angle = Atan2_40F87_412C7((int16_t)(toX - fromX), (int16_t)(toY - fromY)) & 0x7FF;
		for (int32_t r = ((state->players_0x340B_13323[state->currentPlayer_0x08_8].turn_0x12_18 & 3) + 4) * markScale; r <= length;
			r += 4 * markScale)
		{
			const int32_t x = (Maths::sin_DB750[angle] * r >> 16) + fromX;
			const int32_t y = (Maths::sin_DB750[512 + angle] * -r >> 16) + fromY;
			if (x < 0 || x >= width || y < 0 || y >= height)
				break;
			if (x < minimapRows_12C1F0_12C1E0[y][1] || x >= minimapRows_12C1F0_12C1E0[y][0])
				break;
			DrawCastleRopeDot(screen, nullptr, x, y, (uint16_t)width, (uint16_t)height, markScale, colorLookup_AD168_AD158[0xFFF]);
		}
	}

	// the entities: a dot (1 or 2x2 pixels) of a colour, or a sprite (castles 3Ah / 42h + the player, S and T)
	for (Type_Mc1Entity* entity = &Entities()[1]; entity < &Entities()[mc1EntityCount]; entity++)
	{
		uint8_t sprite = 0;
		uint8_t color = 0;
		int32_t size = 1;
		switch (entity->class_0x40_64)
		{
		case 2:
			switch (entity->model_0x41_65)
			{
			case 0:
				color = 0x1C;
				if (entity->actionIndex_0x46_70 != 2)
					sprite = 1;
				break;
			case 1:
			case 3:
				if (settings->colorIndex_0x5D_93[2])
				{
					color = colorLookup_AD168_AD158[0];
					sprite = 1;
				}
				break;
			default:
				color = 0x1C;
				sprite = 1;
				break;
			}
			break;
		case 3:
			if (entity->model_0x41_65 == 2)
				sprite = (uint8_t)(PlayerOf(Entities()[(int16_t)entity->id_0x18_24]) + 0x3A);
			else if (entity->model_0x41_65 == 3 && (entity->id_0x18_24 == wizard.id_0x18_24 || showNames))
				sprite = (uint8_t)(PlayerOf(Entities()[(int16_t)entity->id_0x18_24]) + 0x42);
			break;
		case 5:
			if (entity->actionIndex_0x46_70 == 0x78 || (entity->flags_0x10_16 & 1))
				break;
			if ((int16_t)entity->id_0x18_24 == (int32_t)(entity - Entities()))
				color = (entity->model_0x41_65 >= 0x0C && entity->model_0x41_65 <= 0x0E) ? colorLookup_AD168_AD158[0x0F] : colorLookup_AD168_AD158[0];
			else
				color = *PlayerColor(PlayerOf(Entities()[(int16_t)entity->id_0x18_24]), 1);
			sprite = 1;
			break;
		case 9:
		case10_owner:
		{
			const Type_Mc1Entity& owner = Entities()[(int16_t)entity->id_0x18_24];
			color = owner.class_0x40_64 == 3 ? *PlayerColor(PlayerOf(owner), 0) : colorLookup_AD168_AD158[0xF0F];
			sprite = 1;
			break;
		}
		case 10:
			switch (entity->model_0x41_65)
			{
			case 0x12:
				break;
			case 0x22:
				size = 2;
				goto case10_owner;
			case 0x27:
				// coloured by the player of the owner (blinking with colorIndex[3]), else E8h
				if (entity->owner_0x90_144 && Entities()[entity->owner_0x90_144].class_0x40_64 == 3)
					color = *PlayerColor(PlayerOf(Entities()[entity->owner_0x90_144]), settings->colorIndex_0x5D_93[3]);
				else
					color = 0xE8;
				sprite = 1;
				break;
			default:
				goto case10_owner;
			}
			break;
		case 11:
			if (entity->model_0x41_65 >= 9 && entity->model_0x41_65 <= 12)
				sprite = 'S';
			else if (entity->model_0x41_65 == 31)
				sprite = 'T';
			break;
		case 12:
			if (!(entity->flags_0x10_16 & 1))
			{
				color = colorLookup_AD168_AD158[0xF00];
				sprite = 1;
			}
			break;
		}
		if (!sprite)
			continue;
		int32_t x, y;
		if (!MinimapPoint(entity->position_0x48_72, worldX, worldY, projection, centreX, centreY, width, height, &x, &y))
		{
			// port: the flag of a castle out of the map at its edge, towards the castle (not in the 320 UI)
			if (!mc1MapEdgeFlags || sprite < 0x3A || sprite >= 0x42 || (*videoMode_12F02E_12F01E & 1))
				continue;
			const bitmap_pos_struct_t& flag = spritesIndex[sprite];
			const int32_t flagWidth = flag.width_4 * iconScale;
			const int32_t flagHeight = flag.height_5 * iconScale;
			const int32_t left = sprite < 0x3C ? 0 : flagWidth / 2;
			if (!MinimapEdgePoint(entity->position_0x48_72, worldX, worldY, projection, centreX, centreY, width, height, left, flagHeight,
				flagWidth - left, 0, &x, &y))
				continue;
		}
		uint8_t* pixel = screen + x + y * pitch;
		if (sprite <= 1)
		{
			if (markScale > 1)
			{
				// port: a cross, then a disc (MarkRadius), the big ones (size 2) a step bigger; else a block
				if (mc1MapDiscs)
					DrawMarkDisc(screen, pitch, x, y, width, height, MarkRadius(markScale) + size - 1, color);
				else
					DrawMapBlock(screen, nullptr, x - blipShift, y - blipShift, (uint16_t)width, (uint16_t)height, size * markScale, color, false);
				continue;
			}
			pixel[0] = color;
			if (size > 1)
			{
				pixel[1] = color;
				pixel[*screenWidth_12EFF0_12EFE0] = color;
				pixel[*screenWidth_12EFF0_12EFE0 + 1] = color;
			}
			continue;
		}
		const bitmap_pos_struct_t& bitmap = spritesIndex[sprite];
		auto draw = [&](int32_t drawX, int32_t drawY) {
			if (*videoMode_12F02E_12F01E & 1)
				DrawBitmap320_60CE0_611F0((int16_t)drawX, (int16_t)drawY, bitmap, 1);
			else
				DrawBitmap640_60D18_61228((int16_t)(screenX + drawX), (int16_t)(screenY + drawY), bitmap, iconScale);
		};
		if (*videoMode_12F02E_12F01E == 1)
		{
			// 320: the sprites in the coordinates of 640
			if (sprite >= 0x42 && sprite < 0x4A)
				draw(x * 2 - bitmap.width_4 / 2, y * 2 - bitmap.height_5);
			else if (sprite >= 0x3A && sprite < 0x42)
				draw(x * 2, y * 2 - bitmap.height_5);
			else if (sprite == 'S' || sprite == 'T')
				draw(x * 2 - bitmap.width_4 / 2, y * 2 - bitmap.height_5 / 2);
		}
		else if (sprite < 0x3C)
			draw(x, y - bitmap.height_5 * iconScale);
		else
			draw(x - bitmap.width_4 * iconScale / 2, y - bitmap.height_5 * iconScale);
	}

	// the names of the other players at their wizards
	if (showNames)
	{
		for (uint16_t i = 0; i < state->playerCount_0x0A_10; i++)
		{
			if (i == (uint16_t)state->currentPlayer_0x08_8)
				continue;
			const Type_Mc1Entity& other = Entities()[state->players_0x340B_13323[i].entityIndex_0x0A_10];
			if (other.life_0x0C_12 < 0)
				continue;
			int32_t x, y;
			if (!MinimapPoint(other.position_0x48_72, worldX, worldY, projection, centreX, centreY, width, height, &x, &y))
				continue;
			const char* name = state->players_0x340B_13323[i].name_0x40A_1034;
			if (*videoMode_12F02E_12F01E == 1)
				DrawText_5A180_5A690(name, (int16_t)(x * 2 + 2), (int16_t)(y * 2), *PlayerColor(PlayerOf(other), 1));
			else // port: as MC2, to the right of the dot (markScale) and at the UI scale; x + 2 at 1
				DrawText_5A180_5A690(name, (int16_t)(screenX + x - markOffset + markScale + uiScale),
					(int16_t)(screenY + y - markOffset), *PlayerColor(PlayerOf(other), 1), uiScale);
		}
	}

	// the cross in the middle, fading out to the ends
	int32_t count = width / 12;
	const int32_t step = 0x800 / count;
	const uint8_t* tables = (const uint8_t*)&tables_B7934_B7924;
	if (markScale > 1)
	{
		// port: as the MC2 cross at 2x or more, a markScale x markScale block centred on the pixel of the 1x cross and
		// four arms markScale wide of the same length, each pixel faded once (as the original, less at each step out)
		const int32_t blockX = width / 2 - 1 - markOffset;
		const int32_t blockY = height / 2 - markOffset;
		auto fadePixel = [&](int32_t px, int32_t py, int32_t level) {
			if (px < 0 || px >= width || py < 0 || py >= height)
				return;
			uint8_t* pixel = screen + px + py * pitch;
			*pixel = tables[(level & 0xFF00) + *pixel];
		};
		for (int32_t py = blockY; py < blockY + markScale; py++)
			for (int32_t px = blockX; px < blockX + markScale; px++)
				fadePixel(px, py, 0x2C00);
		for (int32_t i = 1; i <= count; i++)
		{
			const int32_t level = 0x2C00 - i * step;
			for (int32_t t = 0; t < markScale; t++)
			{
				fadePixel(blockX - i, blockY + t, level);                 // west
				fadePixel(blockX + markScale - 1 + i, blockY + t, level); // east
				fadePixel(blockX + t, blockY - i, level);                 // north
				fadePixel(blockX + t, blockY + markScale - 1 + i, level); // south
			}
		}
		return;
	}
	uint8_t* centre = screen + width / 2 + height / 2 * *screenWidth_12EFF0_12EFE0 - 1;
	int32_t fade = 0x2C00;
	*centre = tables[fade + *centre];
	uint8_t* up = centre;
	uint8_t* down = centre;
	uint8_t* right = centre;
	uint8_t* left = centre;
	for (; count; count--)
	{
		up -= *screenWidth_12EFF0_12EFE0;
		down += *screenWidth_12EFF0_12EFE0;
		fade -= step;
		const uint8_t* row = tables + (fade & 0xFF00);
		*up = row[*up];
		right[1] = row[right[1]];
		*down = row[*down];
		left[-1] = row[left[-1]];
		right++;
		left--;
	}
}
