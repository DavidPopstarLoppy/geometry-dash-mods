#pragma once
#include <array>
#include <functional>
#include <vector>

// The rules of the monster battle. No pictures in here, just numbers.
namespace rules {
	// TRY THIS: change how strong the buffs are, or how much Pack Score a battle level gives!
	constexpr double BUFF = 1.25;
	constexpr double LOWEST_HEALTH = .25; // the Weaker buff can't go below this
	constexpr int SCORE_PER_LEVEL = 10;
	constexpr int MONSTER_PER_LEVEL = 1; // for each monster, so 36 on level 36
	constexpr double BOSS_SCORE = 1.5;   // times more Pack Score on boss levels (10, 20, 30...)
	constexpr int LEVELS_PER_BUFF = 5;
	constexpr int TEAM_SIZE = 3;
	constexpr int MAX_TEAM = TEAM_SIZE + 1; // with the Yellow Gem

	// TRY THIS: change what the gems and shields do!
	constexpr int FIRST_GEM = 25;        // levels to beat for the first gem
	constexpr int LEVELS_PER_GEM = 15;   // and for each gem after that
	constexpr int GEM_SPOTS = 3;          // how many you can equip
	constexpr double RED_TIMES = 1.5;     // every other turn
	constexpr double BLUE_PART = .25;     // how much of the turn's damage hits everyone
	constexpr double GREEN_CHANCE = .25;  // to attack again
	constexpr int SHIELDS_AFTER = 25;     // monsters can have shields after this level
	constexpr double SHIELD_CHANCE = .15;
	constexpr double BLOCK_CHANCE = .25;

	// TRY THIS: change what the Skill Tree does!
	constexpr int LEVELS_PER_POINT = 10;    // level 10 gives 1 Skill Point, 20 gives 2, 30 gives 3...
	constexpr int SKILL_MAX = 3;            // how many times you can buy the inside and outside skills
	constexpr double DAMAGE_SKILL = .1;     // +10% damage
	constexpr double PRIZE_SKILL = .1;      // +10% Pack Score for winning a level
	constexpr double HEALTH_SKILL = .05;    // taken off the Monster HP multiplier
	constexpr int LEVELS_PER_DOUBLE = 50;   // battle levels to get x2 Pack Score forever

	constexpr double CRITICAL_CHANCE = .1;
	constexpr double CRITICAL_TIMES = 2.5;
	constexpr double OTHER_SCORE_SKILL = 2; // times more Pack Score from things that aren't battles or selling
	constexpr double SHIELD_SKILL = .075;   // taken off the chance of a shield

	constexpr double CRITICAL_SKILL = .05;  // +5% chance of a critical hit
	constexpr double WEAK_SKILL = .1;       // +10% chance that a monster is weak
	constexpr double WEAK_TIMES = 1.33;     // times more damage a weak monster takes
	constexpr double WEAK_SHIELD = .05;     // taken off the chance that its shield blocks
	constexpr int MONSTER_SKILL = 2;        // added to MONSTER_PER_LEVEL

	constexpr int BIG_COST = 2;             // Skill Points for the 6 skills in between the others
	constexpr int SHIELD_HITS = 9;          // normal hits to break a shield with Weaker Shields
	constexpr int CRITICAL_HITS = 3;        // a critical hit counts as this many, so 3 of them break it
	constexpr int LEVELS_PER_EXTRA = 25;    // Skilled Methods: level 25 gives 1 more Skill Point, 50 gives 2, 75 gives 3...

	constexpr double WARM_UP = .05;         // each attack in a level does this much more than the one before
	constexpr double WARM_UP_MAX = 1;       // up to +100%, so x2
	constexpr double BOSS_DAMAGE = 1.25;    // Boss Slayer
	constexpr double SUPER_WEAK = 1.5;      // instead of WEAK_TIMES
	constexpr double EXPLOSION = .1;        // the part of everyone else's full HP that Shield Explosion takes
	constexpr double BOSS_BOUNTY = 2.5;     // instead of BOSS_SCORE
	constexpr double GOLD_CHANCE = .1;      // Treasure Monsters
	constexpr double GOLD_TIMES = 2.5;      // times more Pack Score for beating a gold monster
	constexpr double POWER_RED = 1.75;      // Gem Power, instead of RED_TIMES, BLUE_PART and GREEN_CHANCE
	constexpr double POWER_BLUE = .35;
	constexpr double POWER_GREEN = .35;
	constexpr double BLOODSHOT = 2.5;       // times more overkill damage
	constexpr double DAMAGE_PER_SCORE = 250; // Priced Attacks: damage for 1 Pack Score

	// TRY THIS: change what Battle EXP does! Level 1 gives 1 EXP, level 2 gives 2, level 3 gives 3...
	constexpr double EXP_BONUS = .01;     // how much each of the first three adds
	constexpr int EXP_PER_ATTACK = 3;     // EXP for +0.01x attack
	constexpr int EXP_PER_SCORE = 10;     // EXP for +0.01x Pack Score
	constexpr int EXP_PER_CRITICAL = 25;  // EXP for +0.01x critical hit damage
	constexpr int EXP_PER_PRIZE = 100;    // EXP for a big prize
	constexpr int EXP_PRIZE = 1000;       // the Pack Score in it. No bonuses change this

	// New ones go at the end, because they're saved by their number.
	enum class Skill { Damage, Prize, Health, Critical, OtherScore, Shields, MoreCritical, Weakness, MonsterPrize, WeakerShields, SkilledMethods, Overkill,
		WarmUp, BossSlayer, SuperWeak, ShieldExplosion, BossBounty, Treasure, GemPower, Bloodshot, PricedAttacks };
	constexpr int SKILL_COUNT = 21;
	using Skills = std::array<int, SKILL_COUNT>; // how many times you've bought each one
	int skillMax(Skill skill); // how many times you can buy it
	int skillCost(Skill skill); // how many Skill Points it costs

	enum class Gem { Red, Blue, Green, Yellow };
	constexpr std::array GEMS = { Gem::Red, Gem::Blue, Gem::Green, Gem::Yellow };

	// A random number from 0 to 1. The tests swap this for their own numbers.
	extern std::function<double()> roll;

	// TRY THIS: change how fast things get stronger in the dojo!
	constexpr double DOJO_LEVEL = .1; // so x1 goes to x1.1, then x1.2, then x1.3
	constexpr double DOJO_DEMON = .2;
	constexpr double DOJO_MAX = 5;
	constexpr int DOJO_SPOTS = 2;

	// How many times stronger something is after one more level.
	double train(double times, bool demon);

	// Fusing averages the training, and rounds it up to the next 0.1.
	double average(const std::vector<double>& times);

	// How many times the Auto-Fuser fuses something. Spare is how many aren't on your team,
	// and it leaves you with at least as many as you want to keep.
	int autoFuses(int owned, int spare, int startAt, int keep, int fuseCount);

	enum class Buff { Attack, Score, Health };

	struct Battle {
		int level = 1;
		std::vector<double> health; // what each monster has left
		std::vector<bool> shields;  // which monsters have a shield
		std::vector<bool> weak;     // which monsters are weak
		std::vector<bool> gold;     // which monsters are gold, from Treasure Monsters
		int levelAttacks = 0;       // for Warm Up: how many attacks there have been in this level
		std::vector<int> shieldHits; // for Weaker Shields: how many hits each shield has taken
		double overkill = 0;        // hits a random monster on your first attack in this level
		double nextOverkill = 0;    // what you've got so far for the next level
		std::array<int, MAX_TEAM> attacks {}; // how many times each fighter can attack
		int attackBuffs = 0;
		int scoreBuffs = 0;
		int healthBuffs = 0;
		bool choosing = false;      // true when you need to pick a buff
		std::vector<Gem> gems;      // the ones you have
		std::vector<Gem> equipped;
		int turnNumber = 0;         // for the Red Gem: 0 is a normal turn, and 1 is a boosted turn
		double turnDamage = 0;      // for the Blue Gem
		int turnAttacks = 0;
		int best = 0;               // the highest level you've ever beaten. A reset doesn't change this
		int exp = 0;                // Battle EXP. A reset doesn't change this either
		Skills skills {};

		int skill(Skill which) const { return skills[static_cast<int>(which)]; }
		int skillPoints() const;    // the ones you haven't used yet
		int usedPoints() const;
		int pointsAt(int level) const; // how many you get for beating this level
		double expAttack() const { return 1 + exp / EXP_PER_ATTACK * EXP_BONUS; }
		double expScore() const { return 1 + exp / EXP_PER_SCORE * EXP_BONUS; } // for all Pack Score, except from selling
		double criticalTimes() const { return CRITICAL_TIMES + exp / EXP_PER_CRITICAL * EXP_BONUS; }
		double prizeTimes() const { return 1 + skill(Skill::Prize) * PRIZE_SKILL; }
		// These are for all Pack Score that isn't from battles or selling.
		double levelTimes() const;  // x2 for every 50 levels
		double otherTimes() const { return skill(Skill::OtherScore) ? OTHER_SCORE_SKILL : 1; }
		double scoreTimes() const { return levelTimes() * otherTimes() * expScore(); }
		double shieldChance() const { return SHIELD_CHANCE - skill(Skill::Shields) * SHIELD_SKILL; }
		double criticalChance() const { return skill(Skill::Critical) ? CRITICAL_CHANCE + skill(Skill::MoreCritical) * CRITICAL_SKILL : 0; }
		double weakChance() const { return skill(Skill::Weakness) * WEAK_SKILL; }
		bool isWeak(int monster) const { return monster < static_cast<int>(weak.size()) && weak[monster]; }

		bool isGold(int monster) const { return monster < static_cast<int>(gold.size()) && gold[monster]; }
		double weakTimes() const { return skill(Skill::SuperWeak) ? SUPER_WEAK : WEAK_TIMES; }
		double warmUpTimes() const; // like 1.15, and it grows with every attack
		double slayerTimes() const { return isBoss() && skill(Skill::BossSlayer) ? BOSS_DAMAGE : 1; }
		double overkillTimes() const { return skill(Skill::Bloodshot) ? BLOODSHOT : 1; }
		double redTimes() const { return skill(Skill::GemPower) ? POWER_RED : RED_TIMES; }
		double bluePart() const { return skill(Skill::GemPower) ? POWER_BLUE : BLUE_PART; }
		double greenChance() const { return skill(Skill::GemPower) ? POWER_GREEN : GREEN_CHANCE; }

		std::vector<double> fullHealth() const;
		double healthTimes() const; // like 0.8, from the health buffs
		bool healthIsMax() const { return healthTimes() <= LOWEST_HEALTH; }
		double attackTimes() const; // like 1.25, from the attack buffs, skills and EXP
		double bossBonus() const { return skill(Skill::BossBounty) ? BOSS_BOUNTY : BOSS_SCORE; }
		double bossTimes() const { return isBoss() ? bossBonus() : 1; }
		double reward() const;      // Pack Score for beating this level
		double monsterReward() const; // and for each monster that isn't gold
		bool isBoss() const { return level % 10 == 0; }
		bool has(Gem gem) const;     // true if it's equipped
		bool owns(Gem gem) const;
		bool choosingGem() const;    // true when you need to pick a gem
		bool isBoosted() const;      // true if the Red Gem works on this turn
		int teamSize() const { return has(Gem::Yellow) ? MAX_TEAM : TEAM_SIZE; }
	};

	struct Hit {
		int monster = 0;
		double damage = 0;
		double left = 0;      // the monster's HP after the hit
		bool blocked = false; // by a shield
		bool boosted = false; // by the Red Gem
		bool critical = false;
		double score = 0;     // the Pack Score you get if this beat the monster
		bool broke = false;   // it broke the shield
		double paid = 0;      // Pack Score from Priced Attacks. Nothing multiplies this
		std::vector<Hit> explosion; // what the Shield Explosion did to everyone else
	};

	struct Turn {
		std::vector<Hit> overkill; // what the Overkill skill did first
		std::vector<Hit> hits;  // 2 if the Green Gem worked, or empty if the overkill already beat everyone
		std::vector<Hit> blast; // what the Blue Gem did at the end of the turn
		bool won = false;
		double reward = 0;
		int newPoints = 0;      // the Skill Points you got
		int newExp = 0;
		double expPrize = 0;    // Pack Score from getting 100 EXP
		bool newDouble = false; // you got x2 Pack Score

		bool happened() const { return !hits.empty() || !overkill.empty(); } // false if that attack isn't allowed
	};

	int expForLevels(int levels); // all the EXP from beating levels 1 to this one

	// Brings out the monsters for this level.
	void start(Battle& battle);

	// One fighter attacks one monster. A turn is over when there's been 1 attack for each fighter on your team.
	Turn attack(Battle& battle, int fighter, int monster, double damage, int teamCount);

	bool pick(Battle& battle, Buff buff);
	bool isUnlocked(const Battle& battle, Skill skill); // the outside ones need the one before them
	bool canBuy(const Battle& battle, Skill skill); // false if it's maxed out. This doesn't check your points
	bool buy(Battle& battle, Skill skill);
	bool respec(Battle& battle); // takes away all your skills, but gives the points back
	void reset(Battle& battle); // back to level 1, but you keep your skills
	bool pickGem(Battle& battle, Gem gem); // equips it too, if there's room
	bool equip(Battle& battle, Gem gem);
	void unequip(Battle& battle, Gem gem);
}
