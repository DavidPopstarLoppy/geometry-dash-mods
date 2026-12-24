#pragma once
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
	};

	// The levels on a path, in order.
	const std::vector<PlanLevel>& levels(int path);

	// Which path a level is on, or -1 if it isn't on one.
	int pathOf(int levelID);

	void add(int path, int levelID, const std::string& name);
	void remove(int levelID);

	bool isBeaten(int levelID);

	// The first level is always unlocked. The rest need every level before them beaten.
	bool isUnlocked(int path, int spot);
}