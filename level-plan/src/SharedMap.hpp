#pragma once
#include <Geode/Geode.hpp>
#include <optional>
#include <string>

// The owner's map, for everyone else to play. One copy comes with the mod, and the newest one
// is downloaded from GitHub when the game opens. Maps are numbered, and the highest number wins.
namespace sharedmap {
	// Reads a map, or gives back nothing if there's something wrong with it.
	std::optional<matjson::Value> check(const std::string& text);

	// The newest map on this computer.
	matjson::Value newest();

	// True once after a newer map was downloaded.
	bool takeUpdate();
}
