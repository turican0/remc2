#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "../../remc2/dlc/DlcLand.h"

namespace
{
	int At(int x, int y) { return (x & 255) | (y & 255) << 8; }

	class DlcLandTest : public ::testing::Test
	{
	protected:
		std::vector<uint8_t> type = std::vector<uint8_t>(DlcLand::Size, 0), height = type, shading = type, angle = type;
		DlcLevel level;
		std::unique_ptr<DlcLand> land = std::make_unique<DlcLand>();
		std::string error;

		void SetUp() override
		{
			// an island 40 x 40 with a hill, the wall across it and a gate
			for (int y = 80; y < 120; y++)
				for (int x = 80; x < 120; x++)
				{
					height[At(x, y)] = (uint8_t)(x < 90 && y < 90 ? 60 : 20);
					type[At(x, y)] = 1;
				}
			level.mapType = "day";
			level.sunk["island"].hasAround = true;
			level.sunk["island"].around = { 100, 100 };
			level.walls["wall"].lines = { { { 82, 105 }, { 96, 105 } }, { { 104, 105 }, { 118, 105 } } };
			level.walls["gate"].lines = { { { 97, 105 }, { 103, 105 } } };
			DlcRegion yard;
			yard.shape = DlcRegion::Shape::Rect;
			yard.points = { { 95, 95 }, { 104, 104 } };
			level.regions["yard"] = yard;
		}

		DlcMaps Maps() { return { type.data(), height.data(), shading.data(), angle.data() }; }
		void Run(int ticks) { for (int i = 0; i < ticks; i++) land->Tick(); }
	};
}

TEST_F(DlcLandTest, OnlySeaAtFirst)
{
	land->Start(level, Maps());
	for (int i = 0; i < DlcLand::Size; i++)
	{
		ASSERT_EQ(height[i], 0) << i;
		ASSERT_EQ(type[i], 0) << i;
		ASSERT_EQ(angle[i], DlcLand::Sea) << i;
	}
	EXPECT_FALSE(land->Tick());
}

TEST_F(DlcLandTest, RisesWithItsWalls)
{
	const std::vector<uint8_t> planned = height;
	land->Start(level, Maps());
	ASSERT_TRUE(land->Raise("island", 100, nullptr, error));
	Run(30);
	EXPECT_GT(height[At(85, 105)], 0); // the wall is out of the sea first
	EXPECT_EQ(height[At(100, 100)], 0);
	EXPECT_FALSE(land->Risen());
	Run(72);
	EXPECT_TRUE(land->Risen());
	EXPECT_EQ(height[At(100, 100)], planned[At(100, 100)]);
	EXPECT_EQ(height[At(90, 105)], planned[At(90, 105)] + 48);
	for (int x = 82; x <= 118; x++)
		EXPECT_EQ(type[At(x, 105)], DlcLand::WallType) << x;
	EXPECT_FALSE(land->Raise("nowhere", 100, nullptr, error));
}

TEST_F(DlcLandTest, WallOpensAndCloses)
{
	level.sunk.clear();
	land->Start(level, Maps());
	EXPECT_EQ(type[At(100, 105)], DlcLand::WallType);
	EXPECT_FALSE(land->Free(100, 105));
	land->MoveWall("gate", true);
	Run(40);
	EXPECT_EQ(type[At(100, 105)], 1);
	EXPECT_EQ(height[At(100, 105)], 20);
	EXPECT_EQ(angle[At(100, 105)] & DlcLand::Built, 0);
	EXPECT_TRUE(land->Free(100, 105));
	EXPECT_EQ(type[At(90, 105)], DlcLand::WallType);
	land->MoveWall("gate", false);
	Run(40);
	EXPECT_EQ(height[At(100, 105)], 68);
	EXPECT_EQ(type[At(100, 105)], DlcLand::WallType);
}

TEST_F(DlcLandTest, ComesUpAroundTheCastle)
{
	land->Start(level, Maps());
	// a castle on the sea, near the edge of the map
	for (int y = 248; y < 252; y++)
		for (int x = 8; x < 12; x++)
		{
			height[At(x, y)] = 30;
			type[At(x, y)] = 9;
			angle[At(x, y)] = DlcLand::Built;
		}
	const DlcPoint castle = { 10, 250 };
	ASSERT_TRUE(land->Raise("island", 50, &castle, error));
	Run(60);
	ASSERT_TRUE(land->Risen());
	EXPECT_EQ(land->Place({ 100, 100 }).x, 10);
	EXPECT_EQ(land->Place({ 100, 100 }).y, 250);
	for (int y = 248; y < 252; y++)
		for (int x = 8; x < 12; x++)
		{
			EXPECT_EQ(height[At(x, y)], 50); // lifted by the flat land under it
			EXPECT_EQ(type[At(x, y)], 9);
		}
	EXPECT_EQ(height[At(-5, 235)], 60); // the hill, 85/85 in the plan
	EXPECT_EQ(type[At(0, 255)], DlcLand::WallType); // 90/105 in the plan
	EXPECT_TRUE(land->Inside(level.regions["yard"], 10 * 256, 250 * 256));
	EXPECT_FALSE(land->Inside(level.regions["yard"], 100 * 256, 100 * 256));
	EXPECT_FALSE(land->Raise("island", 50, &castle, error)); // it is up
}

TEST_F(DlcLandTest, KeepsWhatTheGameBuilt)
{
	level.sunk.clear();
	land->Start(level, Maps());
	height[At(110, 90)] = 35;
	type[At(100, 105)] = 9;
	land->MoveWall("gate", true);
	Run(40);
	EXPECT_EQ(height[At(110, 90)], 35);
	EXPECT_EQ(type[At(100, 105)], 9);
}

TEST_F(DlcLandTest, AddsLand)
{
	DlcRegion square;
	square.shape = DlcRegion::Shape::Rect;
	square.points = { { 10, 10 }, { 40, 40 } };
	level.regions["square"] = square;
	level.land = { { "square", 40, 8 } };
	std::vector<uint8_t> added(DlcLand::Size);
	added[At(25, 26)] = 90;
	DlcAddLand(level, added.data());
	EXPECT_EQ(added[At(9, 25)], 0);
	EXPECT_EQ(added[At(10, 25)], 5); // one tile from the outside
	EXPECT_EQ(added[At(13, 25)], 20);
	EXPECT_EQ(added[At(25, 25)], 40);
	EXPECT_EQ(added[At(25, 26)], 90); // higher land stays
}

TEST_F(DlcLandTest, SaveAndLoad)
{
	land->Start(level, Maps());
	const std::vector<uint8_t> plan = height;
	const DlcPoint place = { 30, 40 };
	ASSERT_TRUE(land->Raise("island", 100, &place, error));
	Run(50);
	const std::vector<uint8_t> saved = land->Save(), savedHeight = height, savedType = type, savedAngle = angle;
	land->MoveWall("gate", true);
	Run(80);
	const std::vector<uint8_t> after = height;

	auto other = std::make_unique<DlcLand>();
	height = savedHeight;
	type = savedType;
	angle = savedAngle;
	other->Start(level, Maps());
	height = savedHeight;
	type = savedType;
	angle = savedAngle;
	EXPECT_FALSE(other->Load(std::vector<uint8_t>(saved.begin(), saved.end() - 1)));
	ASSERT_TRUE(other->Load(saved));
	land = std::move(other);
	land->MoveWall("gate", true);
	Run(80);
	EXPECT_EQ(height, after);
}
