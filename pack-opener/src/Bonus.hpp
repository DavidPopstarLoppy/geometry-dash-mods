#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

// Works out how much Pack Score you get.
namespace bonus {
	// TRY THIS: change these numbers to change the bonuses!
	constexpr int PER_DESERVED_STAR = 2;
	constexpr int PER_SPARK = 2; // and for every Bolt, from the Rated Unrateds mod
	constexpr int DAILY_TIMES = 2;
	constexpr int WEEKLY_TIMES = 3;
	constexpr int EVENT_TIMES = 4;
	constexpr int DEMON_EXTRA = 10;
	constexpr int MAIN_LEVEL_PER_STAR = 2;
	constexpr int PER_MAP_COIN = 6;
	constexpr int GAUNTLET_EXTRA = 50;
	constexpr int LEVEL_PLAN_EXTRA = 6;
	constexpr int ORBS_PER_SCORE = 100; // Mana Orbs for 1 Pack Score
	constexpr int GOLD_PER_SCORE = 100; // Gold from Rated Unrateds for 1 Pack Score
	constexpr int PER_CROP = 3;
	constexpr int PER_USER_COIN = 5;
	constexpr int DOLLARS_PER_SCORE = 5; // dollars from selling plants for 1 Pack Score

	constexpr double PER_COLLECTABLE = .05; // 20 different collectables make it x2

	// How many times more Pack Score you get, from having lots of different collectables. Copies don't count.
	double collection();

	// The Collection bonus together with the x2 for every 50 battle levels, the x2 from the Skill Tree and your EXP.
	double times();

	// The Collection bonus together with your EXP. This one is for battles.
	double battleTimes();

	// Explains that, like "Collection x2", "Battle x2" and "Skill x2". Empty if there's no bonus.
	std::vector<std::string> timesReasons();

	// Gives you Pack Score with all of those, and gives back how much you really got.
	// Selling doesn't use this, or you could open packs and sell everything forever.
	double earn(double amount);
	double earnFromBattle(double amount, double times); // use battleTimes()

	// Gives you 1000 Pack Score for every 100 EXP that didn't pay yet. No bonuses change it.
	double payExp();

	// Pack Score for a quest that gives this many diamonds.
	constexpr int forQuest(int diamonds) {
		if (diamonds >= 20) return 15;
		if (diamonds >= 15) return 10;
		if (diamonds >= 10) return 5;
		return 0;
	}

	struct Reward {
		double score = 0;
		std::vector<std::string> reasons; // like "Daily x2" and "Demon +10"
	};

	// If this level is in a gauntlet you haven't finished, gives back that gauntlet.
	GJMapPack* unfinishedGauntlet(GJGameLevel* level);

	// True if you've beaten this level before. Dailies, weeklies, events and gauntlets
	// are counted separately from the normal version, just like the game does for stars.
	bool beatenBefore(GJGameLevel* level);

	// Call this after beating a level. The gauntlet is the one from before you beat it, if any.
	Reward forLevel(GJGameLevel* level, GJMapPack* gauntlet);

	// How many times your battle team attacks for beating this level: 2 for demons, 0 for autos and unrated levels.
	// Rated Unrateds count as rated.
	int attacks(GJGameLevel* level);

	// Call this after a level gave its attacks, so a Rated Unrated doesn't give them again on the menu.
	void remember(GJGameLevel* level, bool trained);

	// Gives Pack Score for coins, Mana Orbs, plants and farm sales that haven't been counted yet.
	void countExtras();
}