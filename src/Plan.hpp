#pragma once
#include "Places.hpp"
#include <Geode/Geode.hpp>
#include <array>
#include <string>
#include <vector>

// Remembers which levels are on which path.
namespace plan {
	// TRY THIS: change a name here to rename a path!
	constexpr std::array<const char*, 3> PATHS = { "Nerve Control", "Timings", "Fast" };

	struct PlanLevel {
		int id = 0;
		std::string name;
		bool skipped = false;

		int after = 0; // the level this one is joined to, or 0 if it's the first
		int side = 0;  // -1 is left, 1 is right, 0 is straight on
		bool placed = false;
		places::Spot spot;

		// What the difficulty face looks like.
		int face = 0;
		int glow = 0;
		int stars = 0;
	};

	enum class Where { Left, Right, Between };

	// The levels on a path. A level always comes later in the list than the one it's joined to.
	const std::vector<PlanLevel>& levels(int path);

	// Which path a level is on, or -1 if it isn't on one.
	int pathOf(int levelID);

	// The level that has this ID on a path, or nullptr.
	const PlanLevel* find(int path, int levelID);

	// Joins a level to another one. Between pushes along everything that was already after it.
	// If after is 0, the level goes first.
	void add(int path, int after, Where where, GJGameLevel* level);
	void remove(int levelID);

	bool hasLevelsAfter(int path, int levelID);

	void setSkipped(int levelID, bool skipped);

	bool isBeaten(int levelID);

	// You need to beat or skip every level on the way to this one.
	bool isUnlocked(int path, const PlanLevel& level);

	// Checks the difficulties again, in case a level got a new rating.
	void updateFaces();

	int exp();

	// Call this when you beat a level. Gives back how much exp you got.
	// Each level only pays once.
	int earnExp(GJGameLevel* level);
}