#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

// Works out how much Pack Score you get.
namespace bonus {
	// TRY THIS: change these numbers to change the bonuses!
	constexpr int DAILY_TIMES = 2;
	constexpr int WEEKLY_TIMES = 3;
	constexpr int EVENT_TIMES = 4;
	constexpr int DEMON_EXTRA = 5;
	constexpr int MAIN_LEVEL_PER_STAR = 2;
	constexpr int PER_MAP_COIN = 3;
	constexpr int GAUNTLET_EXTRA = 25;
	constexpr int LEVEL_PLAN_EXTRA = 3;

	struct Reward {
		double score = 0;
		std::vector<std::string> reasons; // like "Daily x2" and "Demon +5"
	};

	// If this level is in a gauntlet you haven't finished, gives back that gauntlet.
	GJMapPack* unfinishedGauntlet(GJGameLevel* level);

	// Call this after beating a level. The gauntlet is the one from before you beat it, if any.
	Reward forLevel(GJGameLevel* level, GJMapPack* gauntlet);

	// Gives Pack Score for Map Coins that haven't been counted yet.
	void countMapCoins();
}