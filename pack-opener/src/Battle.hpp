#pragma once
#include "Packs.hpp"
#include "Rules.hpp"
#include <optional>

// Saves your battle, and remembers who's on your team.
namespace battle {
	rules::Battle& current();
	void save();

	std::optional<packs::Thing> fighter(int slot);
	void setFighter(int slot, packs::Thing thing);
	bool hasTeam();

	// How many of these you own that aren't on your team already. The slot you're changing doesn't count.
	int spare(packs::Thing thing, int slot);

	// How many times this fighter can attack. 0 if nobody is there.
	int attacks(int slot);
	int allAttacks(); // everyone's attacks together

	rules::Turn attack(int slot, int monster);
	void addAttacks(int amount); // for every fighter
	void reset(); // back to level 1, but your fighters stay

	// Like "12.5", or "1.5M" for really big numbers.
	std::string bigText(double number);
}
