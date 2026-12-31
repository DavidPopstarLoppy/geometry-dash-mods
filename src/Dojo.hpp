#pragma once
#include "Packs.hpp"
#include "Rules.hpp"
#include <optional>
#include <vector>

// Things in the dojo get stronger when you beat levels, and stay stronger when you take them out.
namespace dojo {
	struct Trained {
		int id = 0;       // every trained thing gets its own number
		packs::Thing thing;
		double times = 1; // how many times stronger it is
		int spot = -1;    // which dojo spot it's in, or -1 if it isn't in the dojo
	};

	std::optional<Trained> inSpot(int spot);
	bool has(packs::Thing thing); // true if you have a trained one, in the dojo or not
	std::optional<Trained> find(int id);

	// The trained ones of something that aren't in the dojo, strongest first.
	std::vector<Trained> resting(packs::Thing thing);

	bool put(int spot, packs::Thing thing); // takes 1 from your collection
	bool putBack(int spot, int id);         // a trained one goes in again
	void takeOut(int spot);
	bool sell(int id);

	// Fuses these trained ones, and uses normal ones for the rest of the 3. Gives back what you made.
	std::optional<Trained> fuse(packs::Thing thing, const std::vector<int>& ids);
	double damage(const Trained& trained);

	// True if someone is in the dojo and isn't at the max yet.
	bool isTraining();
	// Call this when you beat levels.
	void train(int levels, int demons);
}
