#include "Guess.hpp"
#include <algorithm>
#include <array>

std::vector<int> guess::numbers(const std::string& text) {
	std::vector<int> found;
	bool inNumber = false;
	for (char c : text) {
		bool isDigit = c >= '0' && c <= '9';
		if (isDigit) {
			if (!inNumber) found.push_back(0);
			if (found.back() < 100'000'000) found.back() = found.back() * 10 + (c - '0');
		}
		inNumber = isDigit;
	}
	return found;
}

guess::Result guess::stars(const Profile& profile) {
	Result result;
	double demonsLeft = std::max(profile.demons, 0);

	// Normal levels give the same Deserved Stars as stars. Autos give 1 star
	// but 0 Deserved Stars, and every demon gives 10 stars, so take those off.
	result.levels = static_cast<double>(profile.stars) + profile.moons - demonsLeft * 10;
	for (auto& kinds : { profile.normalKinds, profile.platformerKinds }) {
		auto counts = numbers(kinds);
		if (!counts.empty()) result.levels -= counts[0];
	}
	result.levels = std::max(result.levels, 0.);

	// Then add what the demons are really worth.
	constexpr std::array WORTH = {
		EASY, MEDIUM, HARD, INSANE, EXTREME,
		EASY, MEDIUM, HARD, INSANE, EXTREME,
		WEEKLY, GAUNTLET
	};
	auto counts = numbers(profile.demonKinds);
	for (size_t i = 0; i < std::min(counts.size(), WORTH.size()); i++) {
		double count = std::min<double>(counts[i], demonsLeft);
		result.demons += count * WORTH[i];
		demonsLeft -= count;
	}
	result.demons += demonsLeft * UNKNOWN;
	return result;
}
