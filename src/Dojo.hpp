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
	std::optional<Trained> find(int id);
	// The trained ones of one item that aren't in the dojo, strongest first. Compressed ones count too.
	std::vector<Trained> resting(int pack, int item);

	std::vector<Trained> resting(packs::Thing thing); // only this kind

	bool put(int spot, packs::Thing thing); // takes 1 from your collection
	bool putBack(int spot, int id);         // a trained one goes in again
	void takeOut(int spot);
	bool sell(int id);

	// Fuses these trained ones, and uses normal ones for the rest of the 3. Gives back what you made.
	std::optional<Trained> fuse(packs::Thing thing, const std::vector<int>& ids);
	double damage(const Trained& trained);

	// Call this when you beat a level.
	void train(bool demon);
}
