#include "Mc1Rewind.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "Mc1ComputerWizard.h"
#include "Mc1Entity.h"
#include "Mc1Files.h"
#include "Mc1Game.h"
#include "Mc1PlayerEvents.h"
#include "Mc1Regression.h"
#include "Mc1Save.h"
#include "Mc1Search.h"
#include "Mc1Shared.h"
#include "Mc1Sound.h"

#pragma pack(push, 1)
// a frame of the history: the input of player 0, the speed (F3) and the keys out of the input (mc1Rewind*)
typedef struct {
	Type_Mc1PlayerInput input;
	uint8_t speed;
	uint8_t actions;
} Type_Mc1RewindFrame;
#pragma pack(pop)

// the saved level: the magic, the level, StartHash, the C library rand of the start, the number of the frames, the
// frames (01 was without the rand)
static const uint8_t saveMagic[8] = { 'M', 'C', '1', 'L', 'E', 'V', '0', '2' };
constexpr size_t saveHeader = sizeof(saveMagic) + 2 + 8 + 4 + 4;

static bool startPending = false;
static bool startTaken = false;
static std::vector<uint8_t> startBytes;
static std::vector<Type_Mc1Entity*> startExtraFree;
static uint64_t startHash = 0;
static uint32_t startRand = 1; // Mc1CrtRandNext, not started again by a level
static int64_t startRecorded = 0;
static uint16_t startLevel = 0;
static std::vector<Type_Mc1RewindFrame> history;
static std::vector<Type_Mc1RewindFrame> replay;
static size_t replayAt = 0;
static uint8_t frameActions = 0;
static bool replayFinished = false;
static bool inputLockedBefore = false;
static std::chrono::steady_clock::time_point lastShown;

// all the state the frames of the game change (as the rollouts of the AI): the state, the settings, the entities,
// the maps, the search rings and the statics of the world
struct RewindPart { uint8_t* at; size_t size; };
static std::vector<RewindPart> RewindParts()
{
	return {
		{ (uint8_t*)mc1State_AE400_AE3F0, sizeof(*mc1State_AE400_AE3F0) },
		{ (uint8_t*)mc1Settings_AE408_AE3F8, sizeof(*mc1Settings_AE408_AE3F8) },
		{ (uint8_t*)mc1Entities, sizeof(Type_Mc1Entity) * (size_t)mc1EntityCount },
		{ (uint8_t*)&mc1Entities[mc1MissingEntityIndex], sizeof(Type_Mc1Entity) },
		{ DosAddressZero(), 0x1000 },
		{ mapTerrainType_CC1E0_CC1D0, 0x10000 },
		{ mapHeightmap_DC1E0_DC1D0, 0x10000 },
		{ mapShading_EC1E0_EC1D0, 0x10000 },
		{ mapAngle_FC1E0_FC1D0, 0x10000 },
		{ (uint8_t*)mapEntityIndex_10C1E0_10C1D0, 0x20000 },
		{ (uint8_t*)randSeed_12C1E0_12C1D0, 2 },
		{ playerData_B7330_B7320, sizeof(playerData_B7330_B7320) },
		{ (uint8_t*)searchRings_AD008_ACFF8, sizeof(searchRings_AD008_ACFF8) },
		{ (uint8_t*)searchStates_AC5F0_AC5E0, sizeof(searchStates_AC5F0_AC5E0) },
		{ (uint8_t*)&Mc1SearchRingOutside(), sizeof(Type_Mc1SearchRing) },
		{ (uint8_t*)&featurePosition_AE454_AE444, sizeof(featurePosition_AE454_AE444) },
		{ (uint8_t*)&playerWizard_ACF50_ACF40, sizeof(playerWizard_ACF50_ACF40) },
		{ (uint8_t*)&Mc1CrtRandNext(), sizeof(uint32_t) },
	};
}

static uint64_t Fnv(uint64_t hash, const uint8_t* data, size_t size)
{
	for (size_t i = 0; i < size; i++)
		hash = (hash ^ data[i]) * 0x100000001B3ull;
	return hash;
}

// the level start the same in another run: the state of DOS without the dword 0 and the options (2195h-21B8h, as
// LoadGame keeps them), the maps. Also without what the level before leaves and the game does not read: the track of the
// music, the entries over the tops of the two lists of the entities, the copy of the last player (InitPlayers 3DD50)
static uint64_t StartHash()
{
	const Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	const size_t free = (size_t)(state->freeTop_0x28_40 + 1);
	const size_t reuse = (size_t)(state->reuseTop_0x11F1_4593 + 1);
	std::vector<uint8_t> dos = Mc1StateDosImage();
	memset(dos.data(), 0, 4);
	memset(dos.data() + 0x2195, 0, 0x24);
	memset(dos.data() + 0x240, 0, 4);
	memset(dos.data() + 0x251 + free * 4, 0, (1000 - free) * 4);
	memset(dos.data() + 0x11F5 + reuse * 4, 0, (1000 - reuse) * 4);
	memset(dos.data() + 0x2C0A, 0, sizeof(Type_Mc1Player_340B));
	uint64_t hash = Fnv(0xCBF29CE484222325ull, dos.data(), dos.size());
	hash = Fnv(hash, mapTerrainType_CC1E0_CC1D0, 0x10000);
	hash = Fnv(hash, mapHeightmap_DC1E0_DC1D0, 0x10000);
	hash = Fnv(hash, mapShading_EC1E0_EC1D0, 0x10000);
	hash = Fnv(hash, mapAngle_FC1E0_FC1D0, 0x10000);
	return Fnv(hash, (const uint8_t*)mapEntityIndex_10C1E0_10C1D0, 0x20000);
}

static std::string SavePath(uint16_t level)
{
	char path[0x50];
	snprintf(path, sizeof(path), "c:/CARPET.CD/save/lev%05d.dat", level);
	return Mc1DataFilePath(path);
}

// the header of the saved level: the level and the start, the rand and the frames
static bool ReadSave(std::vector<Type_Mc1RewindFrame>* frames, uint32_t* rand)
{
	FILE* file = fopen(SavePath(startLevel).c_str(), "rb");
	if (!file)
		return false;
	uint8_t header[saveHeader];
	bool ok = fread(header, 1, sizeof(header), file) == sizeof(header) && !memcmp(header, saveMagic, sizeof(saveMagic));
	uint16_t level = 0;
	uint64_t hash = 0;
	uint32_t count = 0;
	if (ok)
	{
		memcpy(&level, header + 8, 2);
		memcpy(&hash, header + 10, 8);
		memcpy(&count, header + 22, 4);
		ok = level == startLevel && hash == startHash;
	}
	if (ok && rand)
		memcpy(rand, header + 18, 4);
	if (ok && frames)
	{
		frames->resize(count);
		ok = fread(frames->data(), sizeof(Type_Mc1RewindFrame), count, file) == count;
	}
	fclose(file);
	return ok;
}

static bool Active()
{
	// not in the network, the movies and the regression tests
	return !(mc1Settings_AE408_AE3F8->flags_0x00_0 & 0x16) && Mc1RegressionInput().empty();
}

void Mc1RewindLevelLoaded()
{
	startTaken = false;
	startPending = Active();
	history.clear();
	replay.clear();
	replayAt = 0;
}

void Mc1RewindFrameStart()
{
	if (!startPending)
		return;
	startPending = false;
	startTaken = true;
	startBytes.clear();
	for (const RewindPart& part : RewindParts())
		startBytes.insert(startBytes.end(), part.at, part.at + part.size);
	startExtraFree = Mc1ExtraFreeEntities();
	startHash = StartHash();
	startRand = Mc1CrtRandNext();
	startRecorded = Mc1RecordedFrames();
	startLevel = mc1Settings_AE408_AE3F8->levelIndex_0x11_17;
	history.clear();
	frameActions = 0;
}

void Mc1RewindLocalAction(uint8_t action)
{
	frameActions |= action;
}

bool Mc1RewindInput(Type_Mc1PlayerInput* input)
{
	if (replayAt >= replay.size())
		return false;
	const Type_Mc1RewindFrame& frame = replay[replayAt++];
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Player_340B& player = state->players_0x340B_13323[state->currentPlayer_0x08_8];
	*input = frame.input;
	mc1Settings_AE408_AE3F8->speedIndex_0x96_150 = frame.speed;
	frameActions = frame.actions;
	if (frame.actions & mc1RewindKill)
		mc1Entities[player.entityIndex_0x0A_10].life_0x0C_12 = -1;
	if (frame.actions & mc1RewindFail)
		player.levelResult_0x02_2 |= 4;
	if (frame.actions & mc1RewindWin)
		player.levelResult_0x02_2 |= 2;
	if (replayAt >= replay.size())
	{
		replay.clear();
		replayAt = 0;
		replayFinished = true;
		sdlInputLocked = inputLockedBefore;
	}
	return true;
}

void Mc1RewindRecord(const Type_Mc1PlayerInput* input)
{
	if (!startTaken)
		return;
	history.push_back({ *input, mc1Settings_AE408_AE3F8->speedIndex_0x96_150, frameActions });
	frameActions = 0;
}

bool Mc1RewindReplaying()
{
	return replayAt < replay.size();
}

bool Mc1RewindTakeFinished()
{
	const bool finished = replayFinished;
	replayFinished = false;
	return finished;
}

int32_t Mc1RewindProgress()
{
	return replay.empty() ? 100 : (int32_t)(replayAt * 100 / replay.size());
}

bool Mc1RewindShowFrame()
{
	const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
	if (now - lastShown < std::chrono::milliseconds(50))
		return false;
	lastShown = now;
	return true;
}

bool Mc1RewindCanSave()
{
	return startTaken && !Mc1RewindReplaying() && Active();
}

bool Mc1RewindCanLoad()
{
	return Mc1RewindCanSave() && ReadSave(nullptr, nullptr);
}

bool Mc1RewindSave()
{
	if (!Mc1RewindCanSave())
		return false;
	FILE* file = fopen(SavePath(startLevel).c_str(), "wb");
	if (!file)
		return false;
	const uint32_t count = (uint32_t)history.size();
	bool ok = fwrite(saveMagic, 1, sizeof(saveMagic), file) == sizeof(saveMagic);
	ok = ok && fwrite(&startLevel, 2, 1, file) == 1 && fwrite(&startHash, 8, 1, file) == 1;
	ok = ok && fwrite(&startRand, 4, 1, file) == 1 && fwrite(&count, 4, 1, file) == 1;
	ok = ok && fwrite(history.data(), sizeof(Type_Mc1RewindFrame), count, file) == count;
	return fclose(file) == 0 && ok;
}

bool Mc1RewindLoad()
{
	std::vector<Type_Mc1RewindFrame> frames;
	uint32_t rand = 1;
	if (!Mc1RewindCanSave() || !ReadSave(&frames, &rand))
		return false;
	// the level start back, the options of the view, the flags and the movie stay
	Type_Mc1State_AE400_AE3F0* state = mc1State_AE400_AE3F0;
	Type_Mc1Settings_AE408_AE3F8* settings = mc1Settings_AE408_AE3F8;
	uint8_t options[0x24];
	uint32_t first;
	memcpy(options, &state->reflections_0x2195_8597, sizeof(options));
	memcpy(&first, state, sizeof(first));
	const uint32_t flags = settings->flags_0x00_0;
	FILE* movieFile = settings->movieFile_0x09_9;
	const uint8_t language = settings->language_0x97_151;
	const uint8_t* from = startBytes.data();
	for (const RewindPart& part : RewindParts())
	{
		memcpy(part.at, from, part.size);
		from += part.size;
	}
	Mc1ExtraFreeEntities() = startExtraFree;
	Mc1CrtRandNext() = startRand = rand; // of the run that saved, also for the next Save
	memcpy(&state->reflections_0x2195_8597, options, sizeof(options));
	memcpy(state, &first, sizeof(first));
	settings->flags_0x00_0 = flags;
	settings->movieFile_0x09_9 = movieFile;
	settings->language_0x97_151 = language;
	StopAllSamples_5D010_5D520();
	// the frames after the start replayed (each recorded again)
	Mc1TruncateRecording(startRecorded);
	history.clear();
	frameActions = 0;
	replay = std::move(frames);
	replayAt = 0;
	replayFinished = replay.empty();
	if (!replay.empty())
	{
		inputLockedBefore = sdlInputLocked;
		sdlInputLocked = true;
	}
	return true;
}
