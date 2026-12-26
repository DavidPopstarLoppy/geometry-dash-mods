#include "Rules.hpp"
#include <algorithm>
#include <array>
#include <cmath>

using rules::Battle;

// TRY THIS: change the monsters! Each row is a level, and each number is a monster's HP.
static const std::array<std::vector<double>, 10> LEVELS = {{
	{ 1 },
	{ 2, 1 },
	{ 3, 2, 1 },
	{ 4, 4 },
	{ 10 },
	{ 7, 8 },
	{ 20 },
	{ 8, 8, 8 },
	{ 17, 17 },
	{ 50 } // the boss!
}};

// Tidy to 3 decimals, so tiny maths errors can't leave a monster with 0.0000001 HP.
static double tidy(double number) {
	return std::round(number * 1000) / 1000;
}

double rules::train(double times, bool demon) {
	return std::min(tidy(times + (demon ? DOJO_DEMON : DOJO_LEVEL)), DOJO_MAX);
}

double rules::average(const std::vector<double>& times) {
	if (times.empty()) return 1;
	double total = 0;
	for (double one : times) total += one;
	// The tidy stops a maths error from turning 1.4 into 1.5.
	return std::clamp(std::ceil(tidy(total / times.size() * 10)) / 10, 1., DOJO_MAX);
}

std::vector<double> Battle::fullHealth() const {
	auto monsters = LEVELS[(level - 1) % LEVELS.size()];
	// Every time the levels repeat, the monsters have 10 times more HP.
	double times = std::pow(10, (level - 1) / static_cast<int>(LEVELS.size())) / std::pow(BUFF, healthBuffs);
	for (auto& hp : monsters) hp = std::max(tidy(hp * times), .001);
	return monsters;
}

double Battle::attackTimes() const {
	return std::pow(BUFF, attackBuffs);
}

double Battle::reward() const {
	return tidy(level * SCORE_PER_LEVEL * std::pow(BUFF, scoreBuffs));
}

void rules::start(Battle& battle) {
	battle.health = battle.fullHealth();
}

rules::Turn rules::attack(Battle& battle, int fighter, int monster, double damage) {
	Turn turn;
	if (battle.choosing || damage <= 0) return turn;
	if (fighter < 0 || fighter >= TEAM_SIZE || battle.attacks[fighter] < 1) return turn;
	if (monster < 0 || monster >= static_cast<int>(battle.health.size()) || battle.health[monster] <= 0) return turn;

	battle.attacks[fighter]--;
	turn.hit = true;
	turn.damage = tidy(damage * battle.attackTimes());
	turn.left = battle.health[monster] = std::max(tidy(battle.health[monster] - turn.damage), 0.0);

	for (double hp : battle.health) {
		if (hp > 0) return turn;
	}
	turn.won = true;
	turn.reward = battle.reward();
	battle.choosing = battle.level % LEVELS_PER_BUFF == 0;
	battle.level++;
	if (battle.choosing) battle.health.clear(); // they come out after you pick a buff
	else start(battle);
	return turn;
}

bool rules::pick(Battle& battle, Buff buff) {
	if (!battle.choosing) return false;
	if (buff == Buff::Attack) battle.attackBuffs++;
	else if (buff == Buff::Score) battle.scoreBuffs++;
	else battle.healthBuffs++;
	battle.choosing = false;
	start(battle);
	return true;
}
