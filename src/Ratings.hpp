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

	struct Rating {
		int id = 0;
		std::string name, creator;
		int difficulty = 0; // its place in DIFFICULTIES
		int sparks = 0;     // or Bolts, if it's a platformer
		bool platformer = false;
		int glow = 0;       // its place in GLOWS
	};

	bool canRate(); // only the owner can

	// The newest one is last.
	const std::vector<Rating>& all();
	const Rating* find(int levelID);
	void rate(GJGameLevel* level, int difficulty, int sparks, int glow);
	void unrate(int levelID);

	bool isBeaten(int levelID);
	int total(bool bolts);

	// "1 Spark", "5 Bolts"
	std::string text(int amount, bool bolts);
	// Makes a difficulty face look like this rating.
	void paintFace(GJDifficultySprite* face, int difficulty, int glow, GJDifficultyName words);
	cocos2d::CCSprite* icon(bool bolts, float size);
	// A number with a Spark or a Bolt next to it, in the middle of the node.
	cocos2d::CCNode* count(int amount, bool bolts, float size);

	void download();
	// The Rated Unrateds screen uses this to know when new ratings came in.
	void whenUpdated(std::function<void()> callback);
}
