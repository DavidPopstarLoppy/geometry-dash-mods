#pragma once
#include <string>
#include <vector>

// Works out about how many Deserved Stars somebody else has. The game doesn't
// say which levels they beat, only how many of each kind, so it's a guess!
namespace guess {
	// TRY THIS: change what the guess gives for each kind of demon!
	constexpr double EASY = 10.5, MEDIUM = 12, HARD = 15, INSANE = 19, EXTREME = 24;
	constexpr double WEEKLY = 13.5;  // weekly demons can be any kind
	constexpr double GAUNTLET = 11;  // these are mostly easy ones
	constexpr double UNKNOWN = 12;   // when the profile doesn't say

	// The numbers on somebody's profile.
	struct Profile {
		int stars = 0;
		int moons = 0;
		int demons = 0;
		std::string demonKinds;      // "easy,medium,hard,insane,extreme", the same 5 for platformers, "weekly,gauntlet"
		std::string normalKinds;     // starts with how many autos
		std::string platformerKinds; // this does too
	};

	struct Result {
		double levels = 0; // from normal levels
		double demons = 0;
		double total() const { return levels + demons; }
	};

	// Turns "3,20,1" into 3, 20 and 1.
	std::vector<int> numbers(const std::string& text);

	Result stars(const Profile& profile);
}
