#pragma once
#include "Links.hpp"
#include <Geode/Geode.hpp>
#include <array>
#include <string>
#include <vector>

// Remembers which levels are on which path.
namespace plan {
	// TRY THIS: change a name here to rename a path!
	constexpr std::array<const char*, 4> PATHS = { "Nerve Control", "Timings", "Fast", "General" };

	// The last one isn't on the main map. It has a whole map to itself.
	constexpr int GENERAL = 3;
	constexpr bool isGeneral(int path) { return path == GENERAL; }

	enum class Where { Left, Right, Between };

	// True if this is the owner's computer. Everyone else plays the owner's map and can't change it.
	bool canEdit();

	// Switches to a newer map if one was downloaded. Call this when the map isn't on the screen yet.
	void useNewestMap();

	const std::vector<PlanLevel>& levels(int path);

	// The same level can be on both maps, so most of these need to know which map you mean.

	// Which path a level is on, or -1 if it isn't on that map.
	int pathOf(int levelID, bool general);

	// The level that has this ID, or nullptr.
	const PlanLevel* find(int levelID, bool general);

	// Joins a new level to another one. Between puts it before everything that was already after it.
	// If after is 0, the level goes first.
	void add(int path, int after, Where where, GJGameLevel* level);

	// Puts a new level somewhere on one of the maps, not joined to anything.
	// On the main map, it goes on the closest path.
	void addAt(places::Spot spot, GJGameLevel* level, bool general);
	void remove(int levelID, bool general);

	bool hasLevelsAfter(int levelID, bool general);

	// Moves a level on the map. Call saveAll when it's finished moving.
	void move(int levelID, bool general, places::Spot spot);
	void saveAll();

	// Joins two levels, or takes them apart if they're already joined.
	// Gives back the level that now comes second, or nullptr if they came apart.
	const PlanLevel* connect(int first, int second, bool general);

	void setSkipped(int levelID, bool general, bool skipped);

	bool isBeaten(int levelID);

	// You need to beat or skip every level on one of the ways to this one.
	bool isUnlocked(const PlanLevel& level);

	// The ID of each locked level, and if it's on the General map.
	std::vector<std::pair<int, bool>> lockedLevels();

	// Checks the difficulties again, in case a level got a new rating.
	void updateFaces();

	// TRY THIS: change how much exp each demon gives!
	constexpr int EASY_DEMON_EXP = 10;
	constexpr int MEDIUM_DEMON_EXP = 12;
	constexpr int HARD_DEMON_EXP = 15;
	constexpr int INSANE_DEMON_EXP = 20;
	constexpr int EXTREME_DEMON_EXP = 25;

	int exp();

	// Call this when you beat a level. Gives back how much exp you got.
	// Each level only pays once.
	int earnExp(GJGameLevel* level);

	// Gives exp for levels on the maps that were already beaten, even if they're locked, and says so.
	void claimExp();
}