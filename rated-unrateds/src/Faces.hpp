#pragma once
#include "Ratings.hpp"

// How a difficulty looks, with the extra faces from the More Difficulties and Demons In Between mods.
// People who don't have those mods see the closest normal difficulty.
namespace faces {
	enum class Set { Normal, More, Between };
	bool isInstalled(Set set);
	std::vector<ratings::Look> all(Set set);
	Set setOf(const ratings::Look& look);

	std::string name(const ratings::Look& look);
	int sparks(const ratings::Look& look);     // how many it starts on
	int mostSparks(const ratings::Look& look); // how high you can go. The 5 normal demons can't change.
	bool canChangeSparks(const ratings::Look& look);

	// Makes a difficulty face look like this. An extra face goes on top of it, inside the same parent.
	void dress(cocos2d::CCNode* parent, GJDifficultySprite* face, const ratings::Look& look, GJDifficultyName words);
	// Takes off the extra face, and lets the More Difficulties mod show its own again.
	void undress(cocos2d::CCNode* parent, GJDifficultySprite* face);
	// Hides the face that the More Difficulties mod puts on top, like Cruel.
	void hideOthers(cocos2d::CCNode* parent, cocos2d::CCSprite* face);
	cocos2d::CCSprite* extra(cocos2d::CCNode* parent);
}
