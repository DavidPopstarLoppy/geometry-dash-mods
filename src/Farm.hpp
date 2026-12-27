#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <string>
#include <vector>

// Remembers everything about your farm.
namespace farm {
	struct Crop {
		const char* name;
		const char* item;    // its picture, and where the amount you have is saved
		const char* seeds;   // the seed packet's picture
		const char* seedKey; // where the amount of seeds is saved
		const char* growing; // half grown picture
		const char* ripe;    // fully grown picture
		int seedPrice;       // in Farm Points
		int levels;          // levels to beat before it's ready
		int sellPrice;       // in dollars
	};

	// TRY THIS: change the last 3 numbers to change a plant: seed price, levels, dollars!
	constexpr std::array<Crop, 4> CROPS = {{
		{ "Wheat", "wheat", "wheat-seeds", "seeds", "crop-2", "crop-3", 3, 3, 2 },
		{ "Carrot", "carrot", "carrot-seeds", "carrot-seeds", "crop-bush", "carrot-ripe", 10, 5, 5 },
		{ "Potato", "potato", "potato-seeds", "potato-seeds", "crop-bush", "potato-ripe", 50, 7, 30 },
		{ "Tomato", "tomato", "tomato-seeds", "tomato-seeds", "crop-bush", "tomato-ripe", 100, 10, 75 }
	}};
	constexpr int CROP_COUNT = CROPS.size();

	constexpr int DEMON_GROWTH = 2; // how many levels a demon counts as
	constexpr int LEVELS_PER_WATER = 3; // levels to beat to fill the watering can once
	constexpr int STARS_PER_POINT = 2; // Deserved Stars for 1 Farm Point

	// The upgrades.
	enum class Upgrade { Land, Money };
	constexpr int LAND_PRICE = 25;
	constexpr int MONEY_PRICE = 100;
	constexpr double MONEY_BOOST = 1.25;

	constexpr int START_PLOTS = 4;
	constexpr int EXTRA_PLOTS = 2;
	constexpr int MAX_PLOTS = START_PLOTS + EXTRA_PLOTS;

	struct Plot {
		bool planted = false;
		int crop = 0;
		std::vector<int> levels; // the levels you've beaten since planting (demons are in here twice)

		bool isReady() const { return planted && static_cast<int>(levels.size()) >= CROPS[crop].levels; }
	};

	int plotCount();
	const Plot& plot(int index);

	int points();

	// How many more Deserved Stars you need for the next Farm Point.
	double starsToNextPoint();
	double money();
	int seeds(int crop);
	int amount(int crop);
	int waters();        // how many times you can water
	int waterProgress(); // levels beaten towards the next one
	double sellPrice(int crop); // with the money upgrade, if you have it

	bool hasUpgrade(Upgrade upgrade);
	int upgradePrice(Upgrade upgrade);

	// These give back false if you can't do it.
	bool buySeed(int crop);
	bool buyUpgrade(Upgrade upgrade);
	bool plant(int index, int crop);
	bool harvest(int index);
	bool dig(int index);   // the shovel: removes a plant
	bool water(int index); // the watering can: grows a plant by 1
	bool sell(int crop, int amount);

	// What happened to the farm after beating a level.
	struct Growth {
		int growing = 0;   // plots that grew a bit
		int ready = 0;     // plots that just finished
		int readyCrop = 0; // what finished
		int growingCrop = 0;
		bool gotWater = false;
	};
	Growth levelBeaten(int levelID, bool isDemon);

	// Like "$5" or "$2.50".
	std::string dollars(double amount);

	cocos2d::CCSprite* picture(const char* name, float width);
}