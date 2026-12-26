#pragma once
#include "Places.hpp"
#include <functional>
#include <string>
#include <vector>

namespace plan {
	struct PlanLevel {
		int id = 0;
		std::string name;
		bool general = false; // which map it's on. The same level can be on both.
		bool skipped = false;

		std::vector<int> after; // the levels before this one, or empty if it's a first level
		int side = 0;           // -1 is left, 1 is right, 0 is straight on
		bool placed = false;
		places::Spot spot;

		// What the difficulty face looks like.
		int face = 0;
		int glow = 0;
		int stars = 0;
		int requested = 0;  // the stars the creator asked for, used if it isn't rated
		bool moons = false; // platformer levels give moons instead
	};
}

// The rules for how levels are joined together.
namespace links {
	using plan::PlanLevel;
	using Levels = std::vector<PlanLevel*>;

	PlanLevel* find(const Levels& all, int id);
	bool isAfter(const PlanLevel& level, int id);

	// Joins two levels, or takes them apart if they're already joined.
	// Gives back the level that now comes second, or nullptr if they came apart.
	PlanLevel* connect(const Levels& all, PlanLevel& first, PlanLevel& second);

	// A level is open if there's a way to it where every level is done.
	bool isOpen(const Levels& all, const PlanLevel& level, const std::function<bool(const PlanLevel&)>& isDone);

	// Joins the levels after this one to the levels before it, so it can be taken out.
	void skipOver(const Levels& all, const PlanLevel& level);
}