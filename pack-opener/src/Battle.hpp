#pragma once
#include "Packs.hpp"
#include "Rules.hpp"
#include <optional>

// Saves your battle, and remembers who's on your team.
namespace battle {
	// TRY THIS: change the bonus for having 3 fighters from the same pack!
	constexpr double SAME_PACK = 1.25;

	rules::Battle& current();
	void save();

	std::optional<packs::Thing> fighter(int slot);
	void setFighter(int slot, packs::Thing thing);
	void setTrainedFighter(int slot, int id); // someone trained in the dojo
	int trainedFighter(int slot); // that number again, or 0 if it's a normal fighter
	double teamBonus(); // SAME_PACK while at least 3 fighters are from the same pack, or 1
	double damage(int slot); // with its training and the team bonus, but without your buffs
	bool hasTeam();
	int teamSize();  // 3 spots, or 4 with the Yellow Gem
	int teamCount(); // how many of them have a fighter
	const char* gemName(rules::Gem gem);
	std::string gemAbout(rules::Gem gem);

	// The dojo calls these, so a fighter gets its place back after training.
	void startTraining(packs::Thing thing, int id);
	void stopTraining(packs::Thing thing, int id);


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
