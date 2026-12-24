#pragma once
#include <Geode/Geode.hpp>
#include <string>
#include <vector>

// Remembers your map packs and your Map Coins.
namespace packs {
	constexpr int LEVELS_PER_PACK = 3;

	struct PackLevel {
		int id = 0;
		std::string name;
		int score = 0;
		bool beaten = false; // beaten since the pack was made
	};

	struct Pack {
		int id = 0;
		std::string name;
		int face = 0;
		std::vector<PackLevel> levels;
	};

	// How hard a level is, from 0 (auto) to 25 (extreme demon).
	int score(GJGameLevel* level);

	double average(const std::vector<PackLevel>& levels);

	// How many Map Coins these levels are worth: 1, 2 or 3, or 0 if any of them is an auto.
	int coinsFor(const std::vector<PackLevel>& levels);

	const std::vector<Pack>& all();
	const Pack* find(int id);
	void add(std::string name, int face, std::vector<PackLevel> levels);
	void remove(int id);

	// How many of its levels you've beaten since you made the pack.
	int beaten(const Pack& pack);

	// Call this when you beat a level. Gives back the packs that it counted for.
	std::vector<Pack> levelBeaten(int levelID);

	// The same 3 levels only ever pay once, even if you remake the pack.
	bool isClaimed(const Pack& pack);
	int claim(const Pack& pack);

	int totalCoins();

	// The red coin, at the size you ask for.
	cocos2d::CCSprite* coin(float size);
}