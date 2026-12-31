#include "Rules.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <random>

using rules::Battle;

std::function<double()> rules::roll = [] {
	static std::mt19937 random(std::random_device {}());
	return std::uniform_real_distribution(0., 1.)(random);
};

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

int rules::autoFuses(int owned, int spare, int startAt, int keep, int fuseCount) {
	if (spare < std::max(startAt, fuseCount)) return 0;
	// Fighters on your team count as kept, because you still have them.
	return std::max(std::min(spare, owned - std::max(keep, 0)), 0) / fuseCount;
}

std::vector<double> Battle::fullHealth() const {
	auto monsters = LEVELS[(level - 1) % LEVELS.size()];
	// Every time the levels repeat, the monsters have 10 times more HP.
	double times = std::pow(10, (level - 1) / static_cast<int>(LEVELS.size())) * healthTimes();
	for (auto& hp : monsters) hp = std::max(tidy(hp * times), .001);
	return monsters;
}

double Battle::healthTimes() const {
	return std::max(1 / std::pow(BUFF, healthBuffs) - skill(Skill::Health) * HEALTH_SKILL, LOWEST_HEALTH);
}

double Battle::attackTimes() const {
	return std::pow(BUFF, attackBuffs) * (1 + skill(Skill::Damage) * DAMAGE_SKILL) * expAttack();
}

double Battle::reward() const {
	return tidy(level * SCORE_PER_LEVEL * std::pow(BUFF, scoreBuffs) * prizeTimes() * bossTimes());
}

double Battle::monsterReward() const {
	return tidy(level * (MONSTER_PER_LEVEL + skill(Skill::MonsterPrize) * MONSTER_SKILL) * std::pow(BUFF, scoreBuffs) * bossTimes());
}

int Battle::skillPoints() const {
	int used = 0;
	for (int times : skills) used += times;
	int times = best / LEVELS_PER_POINT;
	return std::max(times * (times + 1) / 2 - used, 0); // 1 + 2 + 3...
}

double Battle::levelTimes() const {
	return std::pow(2, best / LEVELS_PER_DOUBLE);
}

bool Battle::has(Gem gem) const {
	return std::ranges::find(equipped, gem) != equipped.end();
}

bool Battle::owns(Gem gem) const {
	return std::ranges::find(gems, gem) != gems.end();
}

bool Battle::choosingGem() const {
	// The first one is after level 25, then there's 1 every 15 levels until you have them all.
	int beaten = level - 1;
	int earned = beaten < FIRST_GEM ? 0 : 1 + (beaten - FIRST_GEM) / LEVELS_PER_GEM;
	earned = std::min(earned, static_cast<int>(GEMS.size()));
	return !choosing && static_cast<int>(gems.size()) < earned;
}

bool Battle::isBoosted() const {
	return has(Gem::Red) && turnNumber == 1;
}

int rules::expForLevels(int levels) {
	return levels * (levels + 1) / 2; // 1 + 2 + 3...
}

void rules::start(Battle& battle) {
	battle.health = battle.fullHealth();
	battle.shields.assign(battle.health.size(), false);
	battle.weak.assign(battle.health.size(), false);
	if (battle.level > SHIELDS_AFTER) {
		for (size_t i = 0; i < battle.shields.size(); i++) battle.shields[i] = roll() < battle.shieldChance();
	}
	if (battle.weakChance() <= 0) return;
	for (size_t i = 0; i < battle.weak.size(); i++) battle.weak[i] = roll() < battle.weakChance();
}

static bool allBeaten(const Battle& battle) {
	return std::ranges::all_of(battle.health, [](double hp) { return hp <= 0; });
}

static void hurt(Battle& battle, int monster, double damage) {
	battle.health[monster] = std::max(tidy(battle.health[monster] - damage), 0.0);
}

static rules::Hit strike(Battle& battle, int monster, double damage) {
	rules::Hit hit;
	hit.monster = monster;
	hit.boosted = battle.isBoosted();
	bool weak = battle.isWeak(monster);
	hit.blocked = battle.shields[monster] && rules::roll() < rules::BLOCK_CHANCE - (weak ? rules::WEAK_SHIELD : 0);
	hit.critical = !hit.blocked && battle.skill(rules::Skill::Critical) && rules::roll() < battle.criticalChance();
	if (!hit.blocked) hit.damage = tidy(
		damage * battle.attackTimes() * (hit.boosted ? rules::RED_TIMES : 1) * (hit.critical ? battle.criticalTimes() : 1)
			* (weak ? rules::WEAK_TIMES : 1)
	);
	hurt(battle, monster, hit.damage);
	hit.left = battle.health[monster];
	battle.turnDamage += hit.damage;
	return hit;
}

rules::Turn rules::attack(Battle& battle, int fighter, int monster, double damage, int teamCount) {
	Turn turn;
	if (battle.choosing || battle.choosingGem() || damage <= 0) return turn;
	if (fighter < 0 || fighter >= battle.teamSize() || battle.attacks[fighter] < 1) return turn;
	if (monster < 0 || monster >= static_cast<int>(battle.health.size()) || battle.health[monster] <= 0) return turn;
	if (battle.shields.size() != battle.health.size()) battle.shields.resize(battle.health.size(), false);

	battle.attacks[fighter]--;
	battle.turnAttacks++;
	turn.hits.push_back(strike(battle, monster, damage));

	// The Green Gem attacks again for free. If that monster is beaten, it goes for the next one.
	if (battle.has(Gem::Green) && !allBeaten(battle) && roll() < GREEN_CHANCE) {
		int target = monster;
		while (battle.health[target] <= 0) target = (target + 1) % battle.health.size();
		turn.hits.push_back(strike(battle, target, damage));
	}

	// The end of the turn, when the Blue Gem hits every monster. Shields can't block this.
	if (battle.turnAttacks >= teamCount) {
		double blast = tidy(battle.turnDamage * BLUE_PART);
		if (battle.has(Gem::Blue) && blast > 0) {
			for (int i = 0; i < static_cast<int>(battle.health.size()); i++) {
				if (battle.health[i] <= 0) continue;
				double damage = tidy(blast * (battle.isWeak(i) ? WEAK_TIMES : 1));
				hurt(battle, i, damage);
				turn.blast.push_back({ i, damage, battle.health[i] });
			}
		}
		battle.turnDamage = 0;
		battle.turnAttacks = 0;
		battle.turnNumber = 1 - battle.turnNumber;
	}

	for (auto hits : { &turn.hits, &turn.blast }) {
		for (auto& hit : *hits) if (hit.left <= 0) hit.score = battle.monsterReward();
	}

	if (!allBeaten(battle)) return turn;
	turn.won = true;
	turn.reward = battle.reward();
	if (battle.level > battle.best) {
		battle.best = battle.level;
		turn.newExp = battle.level;
		battle.exp += turn.newExp;
		if (battle.best % LEVELS_PER_POINT == 0) turn.newPoints = battle.best / LEVELS_PER_POINT;
		turn.newDouble = battle.best % LEVELS_PER_DOUBLE == 0;
	}
	battle.choosing = battle.level % LEVELS_PER_BUFF == 0;
	battle.level++;
	if (battle.choosing) { // they come out after you pick a buff
		battle.health.clear();
		battle.shields.clear();
		battle.weak.clear();
	}
	else start(battle);
	return turn;
}

bool rules::pickGem(Battle& battle, Gem gem) {
	if (!battle.choosingGem() || battle.owns(gem)) return false;
	battle.gems.push_back(gem);
	equip(battle, gem);
	return true;
}

bool rules::equip(Battle& battle, Gem gem) {
	if (!battle.owns(gem) || battle.has(gem) || static_cast<int>(battle.equipped.size()) >= GEM_SPOTS) return false;
	battle.equipped.push_back(gem);
	return true;
}

void rules::unequip(Battle& battle, Gem gem) {
	std::erase(battle.equipped, gem);
}

bool rules::pick(Battle& battle, Buff buff) {
	if (!battle.choosing) return false;
	if (buff == Buff::Health && battle.healthIsMax()) return false; // it wouldn't do anything
	if (buff == Buff::Attack) battle.attackBuffs++;
	else if (buff == Buff::Score) battle.scoreBuffs++;
	else battle.healthBuffs++;
	battle.choosing = false;
	start(battle);
	return true;
}

int rules::skillMax(Skill skill) {
	bool once = skill == Skill::Critical || skill == Skill::OtherScore || skill == Skill::Shields;
	return once ? 1 : SKILL_MAX;
}

bool rules::isUnlocked(const Battle& battle, Skill skill) {
	auto has = [&](Skill before) {
		// If Monster HP is already as low as it goes, you can't buy that skill, so it doesn't lock the next one.
		return battle.skill(before) > 0 || !canBuy(battle, before);
	};
	if (battle.skill(skill) > 0) return true; // you already have it
	switch (skill) {
		case Skill::Critical: return has(Skill::Damage);
		case Skill::OtherScore: return has(Skill::Prize);
		case Skill::Shields: return has(Skill::Health);
		case Skill::MoreCritical: return has(Skill::Critical);
		case Skill::Weakness: return has(Skill::Shields);
		case Skill::MonsterPrize: return has(Skill::OtherScore);
		default: return true;
	}
}

bool rules::canBuy(const Battle& battle, Skill skill) {
	if (battle.skill(skill) >= skillMax(skill)) return false;
	return skill != Skill::Health || !battle.healthIsMax(); // it wouldn't do anything
}

// The monsters that are already out change too.
static void changeSkills(Battle& battle, const rules::Skills& skills) {
	double before = battle.healthTimes();
	battle.skills = skills;
	double change = battle.healthTimes() / before;
	for (auto& hp : battle.health) if (hp > 0) hp = std::max(tidy(hp * change), .001);
}

bool rules::buy(Battle& battle, Skill skill) {
	if (battle.skillPoints() < 1 || !isUnlocked(battle, skill) || !canBuy(battle, skill)) return false;
	auto skills = battle.skills;
	skills[static_cast<int>(skill)]++;
	changeSkills(battle, skills);
	return true;
}

bool rules::respec(Battle& battle) {
	if (battle.skills == Skills {}) return false;
	changeSkills(battle, {});
	return true;
}

void rules::reset(Battle& battle) {
	Battle fresh;
	fresh.best = battle.best;
	fresh.exp = battle.exp;
	fresh.skills = battle.skills;
	battle = fresh;
	start(battle);
}
