#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <vector>

// Remembers everything about your farm.
namespace farm {
	// TRY THIS: change these numbers to change how the farm works!
	constexpr int STARS_PER_POINT = 10; // Deserved Stars for 1 Farm Point
	constexpr int SEED_PRICE = 3;       // Farm Points for 1 wheat seed
	constexpr int LEVELS_TO_GROW = 3;   // levels to beat before wheat is ready
	constexpr int WHEAT_PRICE = 2;      // dollars for 1 wheat

	constexpr int PLOTS = 4;

	struct Plot {
		bool planted = false;
		std::vector<int> levels; // the levels you've beaten since planting

		bool isReady() const { return planted && levels.size() >= LEVELS_TO_GROW; }
	};

	const Plot& plot(int index);

	int points();
	int seeds();
	int wheat();
	int money();

	// These give back false if you can't do it.
	bool buySeed();
	bool plant(int index);
	bool harvest(int index);
	bool sellWheat(int amount);

	// What happened to the farm after beating a level.
	struct Growth {
		int growing = 0; // plots that grew a bit
		int ready = 0;   // plots that just finished
	};
	Growth levelBeaten(int levelID);

	cocos2d::CCSprite* picture(const char* name, float width);
}