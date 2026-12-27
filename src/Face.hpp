#pragma once
#include "Links.hpp"
#include <Geode/Geode.hpp>

// The pictures that both the Level Plan and the GD Map use.
namespace face {
	constexpr float SIZE = 24;

	// A difficulty face with its stars under it. Locked ones are dark and have a lock.
	cocos2d::CCNode* create(const plan::PlanLevel& level, bool unlocked);

	// The little box with a name that shows up above a level.
	cocos2d::CCNode* nameTag(const std::string& name, const std::string& status);

	// Keeps the name just above the level, but always on the screen.
	void placeTag(cocos2d::CCNode* tag, cocos2d::CCPoint level, float zoom);

	// Opens the level's page. If the game forgot the level, this searches for it instead.
	void openPage(int levelID);

	bool isPopupOpen();
}
