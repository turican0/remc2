#include "GameRenderInterface.h"
#include "LevelStructs.h"
#include "Terrain.h"
#include "../utilities/Maths.h"
#include "Basic.h"
#include "Effects.h"
#include "TextureMaps.h"
#include "../dlc/DlcGame.h"

// MC1 helpers shared by all renderers

RenderGame renderGame = RenderGame::MC2;

// 30D90: the original takes the noise of the stereogram from DOS memory (linear 24080h, off_9359C), the port from
// this generator; dosbox-x-remc1 writes the same there (REMC1_NOISE) to compare
static const uint8_t* Mc1StereogramNoise()
{
	static uint8_t noise[0x2100];
	static bool ready = false;
	if (!ready)
	{
		uint16_t seed = 0x1A2B;
		for (uint8_t& value : noise)
		{
			seed = (uint16_t)(seed * 0x24A1 + 0x24DF);
			value = (uint8_t)(seed >> 8);
		}
		ready = true;
	}
	return noise;
}

int Mc1ProjectionScale(uint16_t width, uint16_t height, int fov)
{
	return (int)((uint32_t)(Maths::IntegerSqrt_7277A(width * width + height * height) * fov) >> 8);
}

bool Mc1TerrainTypeFlat(uint8_t terrainType)
{
	return terrainType == 8 || terrainType == 9;
}

bool mc1FarReflections = false;

bool Mc1StereogramMode()
{
	return RenderMc1() && world_D41A0.m_GameSettings.m_Display.m_uiScreenSize == 2 && !world_D41A0.m_GameSettings.graphics_0x2192.xxxx_0x2193;
}

void Mc1DrawStereogram(uint8_t* screen, const uint8_t* depth, uint16_t width, uint16_t height, int pitch)
{
	const uint8_t* noiseBase = Mc1StereogramNoise();
	int half = width / 2;
	// 64 pixels of noise in the middle of every row
	uint8_t* row = screen + half - 0x40;
	for (int line = height; line; line--)
	{
		rand2_17B4E0 = (uint16_t)(rand2_17B4E0 * 0x24A1 + 0x24DF);
		const uint8_t* source = noiseBase + ((line & 0x1F) << 8) + rand2_17B4E0 % 7;
		for (int i = 0; i < 0x40; i++)
			row[i] = source[i];
		row += pitch;
	}
	// to the right: the pixel the depth shifts back
	uint8_t* target = screen + half;
	const uint8_t* shift = depth + half;
	for (int line = height; line; line--)
	{
		for (int i = 0; i < half; i++)
			target[i] = target[i - shift[i]];
		target += pitch;
		shift += pitch;
	}
	// to the left: from the pixel the depth shifts forward, starting the depth of the middle back
	target = screen + half;
	shift = depth + half;
	for (int line = height; line; line--)
	{
		uint8_t middle = shift[0];
		uint8_t* pixel = target - middle;
		const uint8_t* pixelShift = shift;
		for (int i = half - middle; i; i--)
		{
			pixel--;
			*pixel = pixel[pixelShift[-1]];
			pixelShift--;
		}
		target += pitch;
		shift += pitch;
	}
}

const RenderSpriteSource* renderSprites = nullptr;

type_entity_0x6E8E* RenderEntity(uint16_t index)
{
	return renderSprites ? renderSprites->entity(index) : Entities_EA3E4[index];
}

int RenderEntityCount()
{
	return renderSprites ? renderSprites->entityCount() : 1000;
}

Type_Sprite** RenderLoadedTmap(uint16_t tmap)
{
	if (!renderSprites && tmap >= DlcFirstTmap)
		return DlcTmap(tmap);
	return renderSprites ? renderSprites->loadedTmap(tmap) : m_ptrLoadedSprites_F66F0x[tmap];
}

bool RenderLoadTmap(uint16_t tmap)
{
	if (!renderSprites && tmap >= DlcFirstTmap)
		return DlcTmap(tmap) != nullptr;
	return renderSprites ? renderSprites->loadTmap(tmap) : MainInitTmaps_71520(tmap);
}

void RenderTmapUsed(uint16_t tmap)
{
	if (renderSprites)
		renderSprites->tmapUsed(tmap);
	else if (tmap < DlcFirstTmap)
		tmapGroupLastUse_F5730[str_TMAPS00TAB_BEGIN_BUFFER[tmap].group_8] = gameState_D41A4.FrameTimingIndex_26;
}

type_animations1* RenderTmapAnimation(uint16_t tmap)
{
	return renderSprites ? renderSprites->animation(tmap) : GetAnimationByIndex_724F0(animations_E9C08x, tmap);
}

Type_SpriteDef_D951C* RenderSpriteDef(int16_t index)
{
	if (!renderSprites && index >= DlcFirstSprite)
		return DlcSpriteDef(index);
	return renderSprites ? renderSprites->spriteDef(index) : &spriteDefsTable_D951C[index];
}

int16_t RenderSpriteIndex(const type_entity_0x6E8E* entity)
{
	if (const int16_t own = renderSprites ? 0 : DlcSprite(entity))
		return own;
	// port: a mana sphere at rest away from the players skips SetManaSphereColorAndRot 36920 in 35940 (as 27030 in MC1),
	// so it kept the colour of its old owner until a player came near it; drawn in the colour of its owner now, the
	// sprite of the game (its size and box) unchanged. MC1 does the same in its own source (Mc1Render.cpp)
	const int16_t index = entity->spriteIndex_0x5A_90;
	if (renderSprites || entity->class_0x3F_63 != 10 || entity->model_0x40_64 != 39)
		return index;
	int size;
	if (index >= 52 && index < 60) // without an owner: 8 sizes
		size = index - 52;
	else if (index >= 105 && index < 169) // 8 colours of 8 sizes
		size = (index - 105) % 8;
	else
		return index;
	const type_entity_0x6E8E* owner = Entities_EA3E4[entity->playerEntityIndex_0x94_148];
	if (owner > Entities_EA3E4[0] && owner->class_0x3F_63 == 3 && !owner->playerData_0xA4_164x)
		return index;
	const int first = GetManaSphereColorIndexFromEntityId_369F0(entity->playerEntityIndex_0x94_148);
	return first ? (int16_t)(first + size) : index;
}
