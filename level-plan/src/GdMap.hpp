#pragma once
#include "GdMapData.hpp"

// Gets the GD Map from https://gdmap.xyz, made by Turbulentt.
// The map is theirs, so it isn't inside this mod. Every computer downloads it from their website instead.
namespace gdmap {
	enum class Status { Nothing, Working, Ready, Failed };

	// Gets the map ready. Uses the one on this computer if it isn't too old.
	void load();
	Status status();
	const Map& map(); // only when it's Ready

	// Skipping a level opens the ones after it, but doesn't give Map Exp or count as beaten.
	std::vector<int> skips(); // level IDs
	void setSkipped(int levelID, bool skipped);

	// Map Exp is separate from Level Plan Exp, but levels give the same amounts.
	// It isn't saved. It gets counted from the levels you've beaten, so it's always right.
	int expFor(const Level& level);
	int expFor(int levelID); // 0 if it isn't on the map, or the map isn't Ready
}
