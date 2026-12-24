#pragma once
#include <Geode/Geode.hpp>
#include <string>

namespace ds {
	// How many Deserved Stars a level is worth (0 if it isn't rated).
	double worth(GJGameLevel* level);

	// Records a beaten level. Returns the DS earned, or 0 if it was already counted.
	double award(GJGameLevel* level);

	// Goes through every level the game remembers and counts the beaten ones.
	void countBeatenLevels();

	double total();
	int levelCount();

	// Turns 12.750000 into "12.75" and 10.000000 into "10".
	std::string text(double amount);

	cocos2d::CCSprite* star(float size);
}