#pragma once
#include <utility>
#include <vector>

// Works out where levels go on the map. (0, 0) is the middle.
namespace places {
	struct Spot {
		float x = 0;
		float y = 0;
	};

	using Line = std::pair<Spot, Spot>;

	// Where a path's name and first level go, and which way it starts off (in degrees, 90 is up).
	struct Start {
		Spot title;
		Spot first;
		float direction;
	};
	const Start& start(int path);

	// Finds an empty spot near a level. Side is -1 for left, 1 for right and 0 for straight on.
	Spot find(Spot from, float direction, int side, unsigned seed, const std::vector<Spot>& taken, const std::vector<Line>& lines);

	float directionTo(Spot from, Spot to);
}