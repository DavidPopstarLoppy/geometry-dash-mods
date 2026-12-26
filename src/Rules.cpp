#include "Rules.hpp"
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

rules::Turn rules::attack(Battle& battle, int monster, const std::vector<double>& team) {
	Turn turn;
	int count = battle.health.size();
	if (battle.choosing || battle.attacks < 1 || team.empty()) return turn;
	if (monster < 0 || monster >= count || battle.health[monster] <= 0) return turn;
	battle.attacks--;

	for (int fighter = 0; fighter < static_cast<int>(team.size()); fighter++) {
		if (team[fighter] <= 0) continue; // an empty spot
		for (int i = 0; i < count && battle.health[monster] <= 0; i++) monster = (monster + 1) % count;
		if (battle.health[monster] <= 0) break; // they're all beaten

		double damage = tidy(team[fighter] * battle.attackTimes());
		battle.health[monster] = std::max(tidy(battle.health[monster] - damage), 0.0);
		turn.hits.push_back({ fighter, monster, damage, battle.health[monster] });
	}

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
