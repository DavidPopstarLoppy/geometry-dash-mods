#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

// The levels and lines of the GD Map, and the rules for unlocking them. No pictures in here.
namespace gdmap {
	struct Level {
		int id = 0;
		std::string name;
		std::string creator;
		float x = 0;
		float y = 0;
		int face = 0;
		int glow = 0;
		int stars = 0;
		bool moons = false;
		std::vector<int> joined; // the levels joined to this one. These are places in the list, not IDs.
	};

	struct Box {
		float left, bottom, right, top;
	};

	struct Map {
		std::vector<Level> levels;
		std::vector<std::array<int, 2>> lines;
		int start = 0;

		// The map is cut into squares, so finding what's on the screen is fast.
		std::unordered_map<int64_t, std::vector<int>> levelSquares;
		std::unordered_map<int64_t, std::vector<int>> lineSquares;

		void prepare(); // call this after filling in the levels and lines
		std::vector<int> levelsIn(const Box& box) const;
		std::vector<int> linesIn(const Box& box) const;
	};

	enum class State : uint8_t { Locked, Open, Skipped, Beaten };

	// Starts at the first level. Beating or skipping a level opens every level joined to it.
	std::vector<State> unlock(const Map& map, const std::vector<bool>& beaten, const std::vector<bool>& skipped);
	inline bool isDone(State state) { return state == State::Beaten || state == State::Skipped; }

	// A small version of the map, so it opens quickly next time.
	std::string pack(const Map& map);
	std::optional<Map> unpack(std::string_view text);
}
