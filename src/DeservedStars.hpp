#pragma once
#include <Geode/Geode.hpp>
#include <string>

namespace ds {
	// How many Deserved Stars a level gives at 100% (0 if it isn't rated anywhere, or if it's a platformer).
	double worth(GJGameLevel* level);

	// True if the game rated it, or if it's in the Rated Unrateds mod.
	bool isRated(GJGameLevel* level);

	// How many Deserved Stars you have from a level so far.
	double earnedFrom(GJGameLevel* level);

	// Records your best percent on a level. Returns the new DS it earned you.
	double award(GJGameLevel* level);

	// Goes through every level the game remembers and counts your best percents.
	void countLevels();

	double total();
	int levelCount();

	// Turns 12.750000 into "12.75" and 10.000000 into "10".
	std::string text(double amount);

	cocos2d::CCSprite* star(float size);
}