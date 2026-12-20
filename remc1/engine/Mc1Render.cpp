#include "Mc1Render.h"

#include <cstring>
#include <vector>

#include "Mc1Blocks.h"
#include "Mc1Files.h"
#include "Mc1Game.h"
#include "Mc1Scenery.h"
#include "Mc1Shared.h"
#include "Mc1TextureMaps.h"
#include "../../remc2/engine/engine_support.h"
#include "../../remc2/engine/GameRenderHD.h"
#include "../../remc2/engine/GameRenderHW.h"
#include "../../remc2/engine/GameRenderNG.h"
#include "../../remc2/engine/GameRenderOriginal.h"
#include "../../remc2/engine/GameUI.h"
#include "../../remc2/engine/globals.h"
#include "../../remc2/engine/ReadAndDecompress.h"
#include "../../remc2/engine/read_config.h"
#include "../../remc2/engine/Vr.h"
#include "../../remc2/portability/port_filesystem.h"
#include "../../remc2/shared/EventDispatcher.h"

// The MC1 world drawn by the renderer of remc2 (RenderGame::MC1 switches the differences of MC1 on).
// The renderer reads the tables, the textures, the sky and the settings of MC2: they are set from MC1 here, the sprites
// come from the source below. Not yet: the motion blur by the speed.

static GameRenderInterface* mc1Renderer = nullptr;

// the renderer of the config, as MC2 chooses it (EventsFunctions)
static GameRenderInterface* CreateMc1Renderer()
{
	// port: mc1Mode classic draws as far as the original (the grid of 2A700), enhanced by viewDistanceScale
	const uint8_t viewDistanceScale = mc1EnhancedRenderActive ? (uint8_t)::viewDistanceScale : 1;
	if (m_render == "HW")
		return new GameRenderHW(*workScreen_12EFF4_12EFE4, palette_AE428_AE418, viewDistanceScale);
	if (m_render == "Original")
		return new GameRenderOriginal();
	if (m_render == "HD")
		return new GameRenderHD(*workScreen_12EFF4_12EFE4, palette_AE428_AE418, multiThreadedRender ? numberOfRenderThreads : 0,
			assignToSpecificCores, sizePercentToThreadRender, sizePercentToThreadRenderSprites, viewDistanceScale);
	if (gameResWidth <= 640 && gameResHeight <= 480)
		return new GameRenderOriginal();
	return new GameRenderNG(viewDistanceScale, fogScale, multiThreadedRender ? numberOfRenderThreads : 0, assignToSpecificCores, sizePercentToThreadRender);
}

// the sprites (2DCB0, 2FC50): the MC1 entities as the entities of MC2, only what the sprites read (the flags 21h, the
// next in the map cell, the yaw, the position, the sprite and its frame), the tmaps of MC1 and 99BA0 as D951C
static std::vector<type_entity_0x6E8E> renderEntities;
static Type_SpriteDef_D951C renderSpriteDefs[286];

static type_entity_0x6E8E* Mc1RenderEntity(uint16_t index)
{
	return &renderEntities[index];
}

static Type_Sprite** Mc1LoadedTmap(uint16_t tmap)
{
	return loadedTmaps_12DF8C_12DF7C[tmap];
}

static bool Mc1LoadTmap(uint16_t tmap)
{
	return MainInitTmaps_59050_59560(tmap) != 0;
}

static void Mc1TmapUsed(uint16_t tmap)
{
	// the group of the tmap (+ 8 in the tab) gets the frame of the game
	uint16_t group;
	memcpy(&group, tmapsTab_12D744_12D734 + tmap * 10 + 8, sizeof(group));
	tmapLastUse_12CF00_12CEF0[group] = mc1Settings_AE408_AE3F8->frames_0x04_4;
}

static Type_SpriteDef_D951C* Mc1SpriteDef(int16_t index)
{
	return &renderSpriteDefs[index];
}

static type_animations1* Mc1TmapAnimation(uint16_t tmap)
{
	return GetAnimationByIndex_10FD0_10FD0(animations_AE3E0_AE3D0, (int16_t)tmap);
}

static int Mc1RenderEntityCount()
{
	return mc1EntityCount;
}

static const RenderSpriteSource mc1Sprites = { Mc1RenderEntity, Mc1LoadedTmap, Mc1LoadTmap, Mc1TmapUsed, Mc1SpriteDef, Mc1TmapAnimation, Mc1RenderEntityCount };

static void SetRenderSprites()
{
	const Type_Mc1Entity* entities = mc1Entities;
	renderEntities.resize(mc1EntityCount);
	for (int i = 0; i < mc1EntityCount; i++)
	{
		const Type_Mc1Entity& entity = entities[i];
		type_entity_0x6E8E& render = renderEntities[i];
		render.flags_0xc_12_15.dword = entity.flags_0x10_16 & 0x21;
		render.oldMapEntity_0x16_22 = entity.mapNext_0x14_20;
		render.yaw_0x1C_28 = entity.word_0x1E_30;
		render.position_0x4C_76.x = entity.position_0x48_72.x;
		render.position_0x4C_76.y = entity.position_0x48_72.y;
		render.position_0x4C_76.z = entity.position_0x48_72.z;
		render.spriteIndex_0x5A_90 = entity.sprite_0x56_86;
		// port: a mana ball at rest (byte_0x3A 0, away from the player) skips the sprite of 274D0 in 27030, so it
		// showed its new owner only when the player came near it; drawn in the colour of its owner now (as MC2), the
		// sprite of the game (and its box) unchanged
		if (entity.class_0x40_64 == 0x0A && entity.model_0x41_65 == 0x27 && IsManaSprite(entity.sprite_0x56_86))
		{
			int16_t step;
			render.spriteIndex_0x5A_90 = ManaSprite(&entity, &step);
		}
		render.animationFrame_0x5C_92 = (int8_t)entity.frame_0x58_88;
	}
	for (int i = 0; i < 286; i++)
	{
		const Type_Mc1SpriteDef_99BA0& def = spriteDefs_99BA0_99BA0[i];
		Type_SpriteDef_D951C& render = renderSpriteDefs[i];
		render.textureIdx_0 = def.textureIndex_0x00_0;
		render.speed_6 = def.width_0x06_6;
		render.worldSize_8 = def.height_0x08_8;
		render.lightingTableIdx_10 = def.lightingTableIdx_0x0A_10;
		render.levelSpriteGroup_11 = def.levelSpriteGroup_0x0B_11;
		render.kind_12 = def.kind_0x0C_12;
	}
	renderSprites = &mc1Sprites;
}

// the settings of MC2 the renderer reads, kept and put back after the drawing
struct SavedSettings
{
	type_D41A0_BYTESTR_0 world;
	uint8_t* skyTexture;
	uint8_t highSpeedSystem;
	bool isCave;
};

// port (HW renderer): the GPU draws the 3D view behind the screen, the screen goes over it by its alpha. MC2 marks the
// alpha of its 2D as it draws it, MC1 draws into the screen directly: the view port gets the mark FFh before the world
// (as the colour of 2A700), what is drawn over the mark and everything around the view port is shown
static const uint8_t kHwViewMark = 0xFF;
static bool hwWorldDrawn = false;
static uint16_t hwView[4] = { 0xFFFF, 0xFFFF, 0, 0 }; // x, y, width, height in the screen
// VR headset: the whole screen gets the mark, so around a smaller view port only what is drawn over it is shown (as
// MC2): the screen is the HUD panel over the eyes, its black border would frame the view inside the eyes' own
static bool hwMarkScreen = false;

static void HwBeginWorld()
{
	if (!pdwScreenAlphaBuffer)
		return;
	const uint32_t pitch = screenWidth_18062C;
	memset(pdwScreenAlphaBuffer, ALPHA_HIDDEN, pitch * screenHeight_180624);
	const uint32_t offset = (uint32_t)(ViewPortRenderBufferStart_DE558 - pdwScreenBuffer_351628);
	const uint16_t view[4] = { (uint16_t)(offset % pitch), (uint16_t)(offset / pitch), (uint16_t)viewPort.Width_DE564,
		(uint16_t)viewPort.Height_DE568 };
	hwMarkScreen = Mc1HwVr();
	if (hwMarkScreen)
		memset(pdwScreenBuffer_351628, kHwViewMark, pitch * screenHeight_180624);
	else
		for (uint32_t row = 0; row < view[3]; row++)
			memset(pdwScreenBuffer_351628 + offset + row * pitch, kHwViewMark, view[2]);
	// the view port of MC1 (the map, the screen sizes) to the GPU, MC2 sends it from ViewPort
	if (memcmp(view, hwView, sizeof(view)))
	{
		memcpy(hwView, view, sizeof(view));
		EventDispatcher::I->DispatchEvent<uint16_t, uint16_t, uint16_t, uint16_t>(EventType::E_VIEWPORT_CHANGE, view[0], view[1], view[2], view[3]);
	}
	hwWorldDrawn = true;
}

void Mc1HwAlphaBeforeBlit()
{
	if (!pdwScreenAlphaBuffer || !hwWorldDrawn)
		return;
	const uint32_t pitch = screenWidth_18062C;
	for (uint32_t y = 0; y < screenHeight_180624; y++)
	{
		uint8_t* alpha = pdwScreenAlphaBuffer + y * pitch;
		const uint8_t* pixel = pdwScreenBuffer_351628 + y * pitch;
		const bool rowInView = y >= hwView[1] && y < (uint32_t)hwView[1] + hwView[3];
		for (uint32_t x = 0; x < pitch; x++)
		{
			if (!rowInView || x < hwView[0] || x >= (uint32_t)hwView[0] + hwView[2])
				alpha[x] = hwMarkScreen && pixel[x] == kHwViewMark ? ALPHA_HIDDEN : ALPHA_VISIBLE;
			else if (!alpha[x] && pixel[x] != kHwViewMark)
				alpha[x] = ALPHA_VISIBLE;
		}
	}
}

bool Mc1HwAnaglyphStereo()
{
	return m_render == "HW";
}

bool Mc1HwVr()
{
	return m_render == "HW" && IsVrHeadsetActive();
}

// the screens without the world (the menus) are shown whole
void Mc1HwAlphaAfterBlit()
{
	if (!pdwScreenAlphaBuffer || !hwWorldDrawn)
		return;
	memset(pdwScreenAlphaBuffer, ALPHA_VISIBLE, screenWidth_18062C * screenHeight_180624);
	hwWorldDrawn = false;
}

void Mc1HwEndLevel()
{
	// port: MC2 deletes its renderer after the level (~GameRenderHW disposes the polygons), MC1 keeps it: without this
	// the GPU goes on drawing the last view of the level behind the screens after it (the results, the menus), mapped
	// from the level's screen to theirs (the low res UI at another resolution: around the 320x200 screen)
	if (!pdwScreenAlphaBuffer)
		return;
	memset(pdwScreenAlphaBuffer, ALPHA_VISIBLE, GAME_RES_MAX_WIDTH * GAME_RES_MAX_HEIGHT);
	hwWorldDrawn = false;
	hwView[0] = hwView[1] = 0xFFFF; // sent again by the next level
	EventDispatcher::I->DispatchEvent<ResourceType, RenderViews*>(EventType::E_RESOURCE_CHANGE, ResourceType::POLYGONS_DISPOSED, nullptr);
}

void DrawWorld_30D90_30DD0(uint8_t* screen, int posX, int posY, int16_t yaw, int16_t posZ, int16_t pitch, int16_t roll, int16_t fov)
{
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	// port: the regression tests without the game have no graphics of the world (as the DOSBox references with ret
	// at 2A700 / 2A740), the state compared does not depend on it
	if (PackedGameData())
		return;
	mc1FarReflections = mc1EnhancedRenderActive && mc1FarReflectionsOption; // port: enhanced, the reflection also from high up
	if (!mc1Renderer)
	{
		mc1Renderer = CreateMc1Renderer();
		// port: the textures to the HW renderer (MC2 sends them when it loads them): the 256 blocks as the atlas, the
		// sky and the tmaps loaded so far (the next ones by LoadTmapGroup_58B30)
		// the number of tiles from the size of the block file loaded (blk0-1.dat 32px: 8 x 19, blk0-0.dat 16px: 16 x 11)
		const uint32_t tileSize = state->tileTextureSize_0x21A0_8608;
		const Type_Mc1FileEntry& blocks = tileSize == 0x10 ? blockFiles16_996E0_996E0[0] : blockFiles32_99738_99738[0];
		const uint32_t tileCount = TileCountFromBytes(tileSize, (long)blocks.size_0x24);
		// the high-res graphics (Mc1Files.h): the 32px blocks as 128px tiles (256 wide, 2 a row, as MC2 block128.data),
		// the sky 1024x1024; the renderer scales the texture coordinates of the game by the tile size of the atlas
		std::vector<uint8_t> highBlocks, highSky;
		if (!mc1HighResPath.empty() && tileSize == 0x20)
			highBlocks = ReadMc1HighResFile(Mc1HighResName("blk0-1-128.data", "blk1-1-128.data"), (size_t)tileCount * 128 * 128);
		if (!mc1HighResPath.empty())
			highSky = ReadMc1HighResFile(Mc1HighResName("sky-1024.data", "sky1-0-1024.data"), 1024 * 1024);
		if (!highBlocks.empty())
			UpdateTileTextures(128, highBlocks.data(), MapType_t::Day, tileCount);
		else
			UpdateTileTextures(tileSize, blockData_AE3F0_AE3E0, MapType_t::Day, tileCount);
		if (!highSky.empty())
			UpdateSkyTexture(1024, highSky.data());
		else if (skyData_AE3D8_AE3C8)
			UpdateSkyTexture(256, skyData_AE3D8_AE3C8);
		UploadLoadedTmapTextures();
		if (pdwScreenAlphaBuffer)
			memset(pdwScreenAlphaBuffer, ALPHA_VISIBLE, screenWidth_18062C * screenHeight_180624);
		hwView[0] = hwView[1] = 0xFFFF;
	}
	renderGame = RenderGame::MC1;

	// port (VR headset): the full view only, the screen modes of F10 / Alt+H (on before the headset was found) off
	if (Mc1HwVr())
	{
		state->screenSize_0x219B_8603 = 0;
		state->vfx_0x219E_8606 = 0;
	}

	// 31311: the blur switched on for this frame (state +219Ch kept and put back at 3159E) when the wizard of the game
	// flies faster than 50h in the full view of 320x200, not in the views of 30D90 that return before it (VFX in 640,
	// the screen sizes 1 and 2 without VFX)
	uint8_t blur = state->blur_0x219C_8604;
	const bool vfxView = state->vfx_0x219E_8606 && state->screenSize_0x219B_8603 && *screenWidth_12EFF0_12EFE0 == 0x280;
	const bool sizeView = !state->vfx_0x219E_8606 && (state->screenSize_0x219B_8603 == 1 || state->screenSize_0x219B_8603 == 2);
	if (!vfxView && !sizeView && *videoMode_12F02E_12F01E == 1)
	{
		const Type_Mc1Player_340B& player = state->players_0x340B_13323[state->currentPlayer_0x08_8];
		const int16_t speed = mc1Entities[player.entityIndex_0x0A_10].word_0x7E_126;
		if (!player.mode_0x44A_1098 && mc1Settings_AE408_AE3F8->fastCpu_0x08_8 && *blurBuffer_AE404_AE3F4
			&& state->setting_0x2198_8600 == 0x28 && (speed < 0 ? -speed : speed) > 0x50)
			blur = 1;
	}

	// the tables B7934 have the layout of ColourLookupTable_F6EE0 (fades, blend 4000h, colours 14000h), the tiles 9334C
	static_assert(sizeof(tables_B7934_B7924) == sizeof(ColourLookupTable_F6EE0), "the tables of MC1 and MC2");
	memcpy(ColourLookupTable_F6EE0, &tables_B7934_B7924, sizeof(ColourLookupTable_F6EE0));
	// port (HW renderer): the shading of the GPU by these tables (the fog to the haze of MC1), MC2 sends them with its
	// palette, MC1 sets them here
	static std::vector<uint8_t> hwTables;
	if (pdwScreenAlphaBuffer && (hwTables.size() != sizeof(ColourLookupTable_F6EE0)
		|| memcmp(hwTables.data(), ColourLookupTable_F6EE0, sizeof(ColourLookupTable_F6EE0))))
	{
		hwTables.assign((const uint8_t*)ColourLookupTable_F6EE0, (const uint8_t*)ColourLookupTable_F6EE0 + sizeof(ColourLookupTable_F6EE0));
		EventDispatcher::I->DispatchEvent<ResourceType, uint8_t*>(EventType::E_RESOURCE_CHANGE, ResourceType::LOOKUPTABLE_SET, (uint8_t*)ColourLookupTable_F6EE0);
	}
	for (int i = 0; i < 256; i++)
		textureAddresses_DDF50[i] = blockPointers_9334C_9334C[i];

	static SavedSettings saved;
	saved.world = world_D41A0;
	saved.skyTexture = skyTexture_D41A8;
	saved.highSpeedSystem = gameState_D41A4.m_wHighSpeedSystem;
	saved.isCave = isCaveLevel_D41B6;

	auto& settings = world_D41A0.m_GameSettings;
	settings.m_Graphics.m_wReflections = state->reflections_0x2195_8597;
	settings.m_Graphics.m_wShadows = state->shadows_0x2196_8598;
	settings.m_Graphics.m_wSky = state->sky_0x2197_8599;
	settings.m_Graphics.m_wViewPortSize = state->setting_0x2198_8600;
	settings.m_Display.m_uiScreenSize = state->screenSize_0x219B_8603;
	settings.m_Display.xxxx_0x2191 = blur;
	settings.graphics_0x2192.xxxx_0x2193 = state->vfx_0x219E_8606;
	world_D41A0.terrain_2FECE.MapType = MapType_t::Day;
	// the waves: the turn of the player (+12h in both)
	world_D41A0.LevelIndex_0xc = 0;
	int32_t turn;
	memcpy(&turn, (uint8_t*)&state->players_0x340B_13323[state->currentPlayer_0x08_8] + 0x12, sizeof(turn));
	world_D41A0.players_0x2BDE[0].Turn_2BE0_11248 = turn;
	skyTexture_D41A8 = skyData_AE3D8_AE3C8;
	gameState_D41A4.m_wHighSpeedSystem = 0;
	isCaveLevel_D41B6 = 0;
	const uint8_t savedTileSize = TileTextureSize_D41B5;
	TileTextureSize_D41B5 = (uint8_t)state->tileTextureSize_0x21A0_8608; // the atlas of the HW renderer

	SetRenderSprites();
	// the scratch of the billboards and the sprites (E9C38 *BScreen) is AE3FC (*BScreen) in MC1
	uint8_t* savedScratch = smalltitBuffer_E9C38;
	smalltitBuffer_E9C38 = backScreen_AE3FC_AE3EC;

	(void)screen; // the work screen, as pdwScreenBuffer_351628 in remc2
	HwBeginWorld();
	// port (VR headset): the head looks around, the view only (as MC2 adds its head tracker to the camera). The carpet
	// still flies and aims where the mouse steers it; the head's roll is added by GameRenderHW
	if (Mc1HwVr())
	{
		int32_t headYaw, headPitch;
		GetVrHeadsetAxes(headYaw, headPitch);
		yaw = (int16_t)((yaw + headYaw) & 0x7FF);
		pitch = (int16_t)(pitch + headPitch);
	}
	mc1Renderer->DrawWorld_411A0(posX, posY, yaw, posZ, pitch, roll, fov);

	smalltitBuffer_E9C38 = savedScratch;
	renderSprites = nullptr;
	world_D41A0 = saved.world;
	skyTexture_D41A8 = saved.skyTexture;
	gameState_D41A4.m_wHighSpeedSystem = saved.highSpeedSystem;
	isCaveLevel_D41B6 = saved.isCave;
	TileTextureSize_D41B5 = savedTileSize;
	renderGame = RenderGame::MC2;
}

void FreeMc1Renderer()
{
	delete mc1Renderer;
	mc1Renderer = nullptr;
}
