#include "Places.hpp"
#include <algorithm>
#include <cmath>

using places::Line;
using places::Spot;

static constexpr float DEGREES = 57.29578f;

// TRY THIS: how close together levels can be!
static constexpr float SPACE = 38;

const places::Start& places::start(int path) {
	static const Start starts[] = {
		{ { -75, 5 }, { -75, 45 }, 125 }, // Nerve Control: up and left
		{ { 75, 5 }, { 75, 45 }, 40 },    // Timings: up and right
		{ { 0, -25 }, { 0, -55 }, 270 },   // Fast: down
		{ { 0, 0 }, { 0, 0 }, 90 }         // General: starts in the middle, and has no name on the map
	};
	return starts[path];
}

static float distance(Spot a, Spot b) {
	return std::hypot(a.x - b.x, a.y - b.y);
}

static float distanceToLine(Spot spot, const Line& line) {
	auto [a, b] = line;
	float x = b.x - a.x, y = b.y - a.y;
	float length = x * x + y * y;
	float along = length > 0 ? std::clamp(((spot.x - a.x) * x + (spot.y - a.y) * y) / length, 0.f, 1.f) : 0;
	return distance(spot, { a.x + x * along, a.y + y * along });
}

// Which side of a line a spot is on.
static float turn(Spot a, Spot b, Spot spot) {
	return (b.x - a.x) * (spot.y - a.y) - (b.y - a.y) * (spot.x - a.x);
}

static bool cross(const Line& a, const Line& b) {
	return turn(a.first, a.second, b.first) * turn(a.first, a.second, b.second) < 0
		&& turn(b.first, b.second, a.first) * turn(b.first, b.second, a.second) < 0;
}

float places::directionTo(Spot from, Spot to) {
	return std::atan2(to.y - from.y, to.x - from.x) * DEGREES;
}

Spot places::find(Spot from, float direction, int side, unsigned seed, const std::vector<Spot>& taken, const std::vector<Line>& lines) {
	// Lean towards the side that was picked. A bit of wobble makes it look like a star map.
	float wobble = static_cast<float>(seed % 41) - 20;
	float x = std::cos(direction / DEGREES) * .6f + side;
	float y = std::sin(direction / DEGREES) * .6f;
	float wanted = std::atan2(y, x) * DEGREES + wobble * (side == 0 ? 1.8f : 1.f);

	auto isFree = [&](Spot spot) {
		Line line { from, spot };
		for (auto& other : taken) {
			if (distance(spot, other) < SPACE) return false;
			if (distance(other, from) > 1 && distanceToLine(other, line) < 20) return false;
		}
		for (auto& other : lines) {
			bool joined = distance(other.first, from) < 1 || distance(other.second, from) < 1;
			if (cross(line, other) || (!joined && distanceToLine(spot, other) < 20)) return false;
		}
		return true;
	};

	// Try the side that was picked first. If it's full, use the closest free spot on any side.
	Spot spot;
	for (bool anySide : { false, true }) {
		for (float length = 46.f + seed % 9; length < (anySide ? 3000 : 120); length += 14) {
			for (int step = 0; step <= 22; step++) {
				// 0, 15, -15, 30, -30...
				float angle = (wanted + (step + 1) / 2 * (step % 2 ? 15 : -15)) / DEGREES;
				spot = { from.x + std::cos(angle) * length, from.y + std::sin(angle) * length };
				if (!anySide && (spot.x - from.x) * side < 0) continue;
				if (isFree(spot)) return spot;
			}
		}
	}
	return spot;
}