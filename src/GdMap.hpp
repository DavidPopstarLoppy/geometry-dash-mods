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
}
