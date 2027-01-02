#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <functional>
#include <string>
#include <vector>

// The list of Rated Unrateds. The owner's list is in their save. Everyone else gets a copy from
// GitHub, which is downloaded when the game opens and then every 5 minutes.
namespace ratings {
	struct Difficulty {
		const char* name;
		int face;   // the number the game uses for the picture
		int sparks; // how many it starts on (demons always give this many)
	};
	// TRY THIS: change how many Sparks each difficulty gives!
	constexpr std::array<Difficulty, 11> DIFFICULTIES = {{
		{ "Auto", -1, 1 },
		{ "Easy", 1, 2 },
		{ "Normal", 2, 3 },
		{ "Hard", 3, 5 },
		{ "Harder", 4, 7 },
		{ "Insane", 5, 9 },
		{ "Easy Demon", 7, 10 },
		{ "Medium Demon", 8, 12 },
		{ "Hard Demon", 6, 15 },
		{ "Insane Demon", 9, 20 },
		{ "Extreme Demon", 10, 25 }
	}};
	constexpr int FIRST_DEMON = 6;
	// These are in the same order as the game's own list of glows.
	constexpr std::array<const char*, 5> GLOWS = { "Rated", "Featured", "Epic", "Legendary", "Mythic" };
	constexpr int MOST_SPARKS = 9; // for levels that aren't demons
	constexpr int UPDATE_SECONDS = 300;
	constexpr int CHECK_SECONDS = 1800; // how often to look for levels that the game rated

	// What a rating looks like.
	struct Look {
		int difficulty = -1; // its place in DIFFICULTIES
		int glow = 0;        // its place in GLOWS
		int more = 0;        // a face from the More Difficulties mod: 4, 7 or 9
		int between = 0;     // a face from the Demons In Between mod: 1 to 30
		bool layout = false; // a level without decoration
	};

	struct Rating : Look {
		int id = 0;
		std::string name, creator;
		int sparks = 0;     // or Bolts, if it's a platformer
		bool platformer = false;
	};

	bool canRate(); // only the owner can

	// The newest one is last.
	const std::vector<Rating>& all();
	const Rating* find(int levelID);
	void rate(GJGameLevel* level, const Look& look, int sparks);
	void unrate(int levelID);

	// Takes levels off the list, because the real game rated them. It's fine if they aren't on it.
	// When the owner's game does this, the new list gets shared with everyone.
	bool takeOff(const std::vector<int>& levelIDs);
	// Asks the game's server if any levels on the list got rated. Only the owner's game does this.
	void checkForRated();

	bool isBeaten(int levelID);
	int total(bool bolts);

	// Gold works like the game's mana orbs: you get some as your best percent goes up,
	// and the rest when you beat the level. Autos don't give any.
	int goldWorth(const Rating& rating);  // all the gold this level has
	int goldFrom(const Rating& rating);   // how much of it you have
	int collectGold(const Rating& rating); // saves your progress, and says how much gold is new
	int totalGold();
	cocos2d::CCSprite* goldIcon(float size);

	// Writes down the ratings and your totals, so Pack Opener and Deserved Stars can read them.
	// Also sends your totals to other players, if you have the User Data API mod.
	void tellOthers();

	// "1 Spark", "5 Bolts"
	std::string text(int amount, bool bolts);
	cocos2d::CCSprite* icon(bool bolts, float size);
	// A number with a Spark or a Bolt next to it, in the middle of the node.
	cocos2d::CCNode* count(int amount, bool bolts, float size);

	void download();
	// The Rated Unrateds screen uses this to know when new ratings came in.
	void whenUpdated(std::function<void()> callback);
}
