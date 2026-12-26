#pragma once
#include <array>
#include <vector>

// The rules of the monster battle. No pictures in here, just numbers.
namespace rules {
	// TRY THIS: change how strong the buffs are, or how much Pack Score a battle level gives!
	constexpr double BUFF = 1.25;
	constexpr int SCORE_PER_LEVEL = 10;
	constexpr int LEVELS_PER_BUFF = 5;
	constexpr int TEAM_SIZE = 3;

	enum class Buff { Attack, Score, Health };

	struct Battle {
		int level = 1;
		std::vector<double> health; // what each monster has left
		std::array<int, TEAM_SIZE> attacks {}; // how many times each fighter can attack
		int attackBuffs = 0;
		int scoreBuffs = 0;
		int healthBuffs = 0;
		bool choosing = false;      // true when you need to pick a buff

		std::vector<double> fullHealth() const;
		double attackTimes() const; // like 1.25, from the attack buffs
		double reward() const;      // Pack Score for beating this level
		bool isBoss() const { return level % 10 == 0; }
	};

	struct Turn {
		bool hit = false; // false if that attack isn't allowed
		double damage = 0;
		double left = 0;  // the monster's HP after the hit
		bool won = false;
		double reward = 0;
	};

	// Brings out the monsters for this level.
	void start(Battle& battle);

	// One fighter attacks one monster.
	Turn attack(Battle& battle, int fighter, int monster, double damage);

	bool pick(Battle& battle, Buff buff);
}
