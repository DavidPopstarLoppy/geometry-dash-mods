#include "Battle.hpp"
#include "Bonus.hpp"
#include "Dojo.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;
using packs::Thing;

rules::Battle& battle::current() {
	static auto loaded = [] {
		auto mod = Mod::get();
		rules::Battle found;
		found.level = std::max(mod->getSavedValue<int>("battle-level", 1), 1);
		// Before v1.4.0 the whole team shared one number.
		int shared = mod->getSavedValue<int>("battle-attacks");
		for (int slot = 0; slot < rules::MAX_TEAM; slot++) {
			found.attacks[slot] = mod->getSavedValue<int>(
				fmt::format("battle-attacks-{}", slot), slot < rules::TEAM_SIZE ? shared : 0
			);
		}
		found.attackBuffs = mod->getSavedValue<int>("battle-attack-buffs");
		found.scoreBuffs = mod->getSavedValue<int>("battle-score-buffs");
		found.healthBuffs = mod->getSavedValue<int>("battle-health-buffs");
		found.choosing = mod->getSavedValue<bool>("battle-choosing");
		// Before v1.23.0 this wasn't saved, so count the levels you've beaten since your last reset.
		found.best = std::max(mod->getSavedValue<int>("battle-best"), found.level - 1);
		// Before v1.31.0 there wasn't any EXP, so count the levels you already beat.
		found.exp = mod->getSavedValue<int>("battle-exp", rules::expForLevels(found.best));
		for (size_t i = 0; i < found.skills.size(); i++) {
			found.skills[i] = std::clamp(mod->getSavedValue<int>(fmt::format("battle-skill-{}", i)), 0, rules::skillMax(static_cast<rules::Skill>(i)));
		}
		found.health = mod->getSavedValue<std::vector<double>>("battle-health");
		auto isGem = [](int number) { return number >= 0 && number < static_cast<int>(rules::GEMS.size()); };
		for (int number : mod->getSavedValue<std::vector<int>>("battle-gems")) {
			auto gem = static_cast<rules::Gem>(number);
			if (isGem(number) && !found.owns(gem)) found.gems.push_back(gem);
		}
		for (int number : mod->getSavedValue<std::vector<int>>("battle-equipped")) {
			if (isGem(number)) rules::equip(found, static_cast<rules::Gem>(number));
		}
		for (int shield : mod->getSavedValue<std::vector<int>>("battle-shields")) found.shields.push_back(shield != 0);
		found.shields.resize(found.health.size(), false);
		for (int weak : mod->getSavedValue<std::vector<int>>("battle-weak")) found.weak.push_back(weak != 0);
		found.weak.resize(found.health.size(), false);
		for (int gold : mod->getSavedValue<std::vector<int>>("battle-gold")) found.gold.push_back(gold != 0);
		found.gold.resize(found.health.size(), false);
		found.levelAttacks = mod->getSavedValue<int>("battle-level-attacks");
		found.shieldHits = mod->getSavedValue<std::vector<int>>("battle-shield-hits");
		found.shieldHits.resize(found.health.size(), 0);
		found.overkill = mod->getSavedValue<double>("battle-overkill");
		found.nextOverkill = mod->getSavedValue<double>("battle-next-overkill");
		found.turnNumber = mod->getSavedValue<int>("battle-turn-number") == 1 ? 1 : 0;
		found.turnDamage = mod->getSavedValue<double>("battle-turn-damage");
		found.turnAttacks = mod->getSavedValue<int>("battle-turn-attacks");
		if (!found.choosing && found.health.size() != found.fullHealth().size()) rules::start(found);
		return found;
	}();
	return loaded;
}

void battle::save() {
	auto mod = Mod::get();
	auto& now = current();
	mod->setSavedValue("battle-level", now.level);
	for (int slot = 0; slot < rules::MAX_TEAM; slot++) {
		mod->setSavedValue(fmt::format("battle-attacks-{}", slot), now.attacks[slot]);
	}
	mod->setSavedValue("battle-attack-buffs", now.attackBuffs);
	mod->setSavedValue("battle-score-buffs", now.scoreBuffs);
	mod->setSavedValue("battle-health-buffs", now.healthBuffs);
	mod->setSavedValue("battle-choosing", now.choosing);
	mod->setSavedValue("battle-best", now.best);
	mod->setSavedValue("battle-exp", now.exp);
	for (size_t i = 0; i < now.skills.size(); i++) mod->setSavedValue(fmt::format("battle-skill-{}", i), now.skills[i]);
	mod->setSavedValue("battle-health", now.health);
	auto numbers = [](const auto& list) {
		std::vector<int> result;
		for (auto one : list) result.push_back(static_cast<int>(one));
		return result;
	};
	mod->setSavedValue("battle-gems", numbers(now.gems));
	mod->setSavedValue("battle-equipped", numbers(now.equipped));
	mod->setSavedValue("battle-shields", numbers(now.shields));
	mod->setSavedValue("battle-weak", numbers(now.weak));
	mod->setSavedValue("battle-gold", numbers(now.gold));
	mod->setSavedValue("battle-level-attacks", now.levelAttacks);
	mod->setSavedValue("battle-shield-hits", now.shieldHits);
	mod->setSavedValue("battle-overkill", now.overkill);
	mod->setSavedValue("battle-next-overkill", now.nextOverkill);
	mod->setSavedValue("battle-turn-number", now.turnNumber);
	mod->setSavedValue("battle-turn-damage", now.turnDamage);
	mod->setSavedValue("battle-turn-attacks", now.turnAttacks);
}

// Each fighter is saved as one number. 0 means nobody, and trained ones are below 0.
static int savedCode(int slot) {
	return Mod::get()->getSavedValue<int>(fmt::format("fighter-{}", slot));
}

static void saveCode(int slot, int code) {
	Mod::get()->setSavedValue(fmt::format("fighter-{}", slot), code);
}

// A fighter that isn't trained.
static std::optional<Thing> normalFighter(int slot) {
	auto thing = packs::fromCode(savedCode(slot));
	if (!thing) return std::nullopt;
	// If you sold or fused it, it can't fight anymore.
	int before = 0;
	for (int i = 0; i < slot; i++) {
		if (savedCode(i) == savedCode(slot)) before++;
	}
	if (packs::owned(*thing) <= before) return std::nullopt;
	return thing;
}

static std::optional<dojo::Trained> trained(int slot) {
	int code = savedCode(slot);
	if (code >= 0) return std::nullopt;
	// It can't be in two spots. That could happen if you take off the Yellow Gem and put it back on.
	for (int i = 0; i < slot; i++) if (savedCode(i) == code) return std::nullopt;
	auto found = dojo::find(-code);
	// It can't fight while it's in the dojo.
	if (!found || found->spot != -1) return std::nullopt;
	return found;
}

int battle::teamSize() {
	return current().teamSize();
}

int battle::teamCount() {
	int count = 0;
	for (int slot = 0; slot < teamSize(); slot++) if (fighter(slot)) count++;
	return count;
}

std::optional<Thing> battle::fighter(int slot) {
	if (slot >= teamSize()) return std::nullopt;
	if (auto found = trained(slot)) return found->thing;
	return normalFighter(slot);
}

void battle::setFighter(int slot, Thing thing) {
	saveCode(slot, packs::toCode(thing));
}

void battle::setTrainedFighter(int slot, int id) {
	saveCode(slot, -id);
}

int battle::trainedFighter(int slot) {
	auto found = trained(slot);
	return found ? found->id : 0;
}

double battle::teamBonus() {
	// This looks at your team every time, so the bonus stops as soon as the team changes.
	std::vector<int> fromPack(packs::all().size());
	for (int slot = 0; slot < teamSize(); slot++) {
		auto thing = fighter(slot);
		if (thing && ++fromPack[thing->pack] >= rules::TEAM_SIZE) return SAME_PACK;
	}
	return 1;
}

double battle::damage(int slot) {
	if (auto found = trained(slot)) return dojo::damage(*found) * teamBonus();
	auto thing = normalFighter(slot);
	return thing ? packs::damage(*thing) * teamBonus() : 0;
}

void battle::startTraining(Thing thing, int id) {
	if (spare(thing, -1) > 0) return; // you have another one that isn't on your team
	for (int slot = 0; slot < teamSize(); slot++) {
		if (normalFighter(slot) != thing) continue;
		saveCode(slot, -id);
		return;
	}
}

void battle::stopTraining(Thing thing, int id) {
	for (int slot = 0; slot < rules::MAX_TEAM; slot++) {
		if (savedCode(slot) == -id) saveCode(slot, packs::toCode(thing));
	}
}

bool battle::hasTeam() {
	return teamCount() > 0;
}

int battle::spare(Thing thing, int slot) {
	int amount = packs::owned(thing);
	for (int i = 0; i < teamSize(); i++) {
		if (i != slot && normalFighter(i) == thing) amount--;
	}
	return amount;
}

int battle::attacks(int slot) {
	return fighter(slot) ? current().attacks[slot] : 0;
}

int battle::allAttacks() {
	int total = 0;
	for (int slot = 0; slot < teamSize(); slot++) total += attacks(slot);
	return total;
}

rules::Turn battle::attack(int slot, int monster) {
	if (!fighter(slot)) return {};
	double times = bonus::battleTimes(); // from before you win, so it matches the number on the screen
	auto turn = rules::attack(current(), slot, monster, damage(slot), teamCount());
	if (!turn.happened()) return turn;
	for (auto hits : { &turn.overkill, &turn.hits, &turn.blast }) {
		for (auto& hit : *hits) {
			if (hit.score > 0) hit.score = bonus::earnFromBattle(hit.score, times);
			for (auto& other : hit.explosion) if (other.score > 0) other.score = bonus::earnFromBattle(other.score, times);
			if (hit.paid > 0) packs::addScore(hit.paid); // Priced Attacks don't get any bonuses
		}
	}
	if (turn.won) {
		turn.reward = bonus::earnFromBattle(turn.reward, times);
		turn.expPrize = bonus::payExp();
	}
	save();
	return turn;
}

void battle::addAttacks(int amount) {
	for (int slot = 0; slot < teamSize(); slot++) current().attacks[slot] += amount;
	save();
}

void battle::reset() {
	// The fighters are saved somewhere else, so they don't change.
	rules::reset(current());
	save();
}

const char* battle::gemName(rules::Gem gem) {
	switch (gem) {
		case rules::Gem::Red: return "Red Gem";
		case rules::Gem::Blue: return "Blue Gem";
		case rules::Gem::Green: return "Green Gem";
		default: return "Yellow Gem";
	}
}

std::string battle::gemAbout(rules::Gem gem) {
	auto percent = [](double part) { return packs::text(part * 100); };
	switch (gem) {
		case rules::Gem::Red: return fmt::format("Every other turn\ndoes x{} damage", packs::text(current().redTimes()));
		case rules::Gem::Blue: return fmt::format("{}% of each turn's\ndamage hits everyone", percent(current().bluePart()));
		case rules::Gem::Green: return fmt::format("{}% chance to\nattack again", percent(current().greenChance()));
		default: return "1 more fighter\non your team";
	}
}

std::string battle::bigText(double number) {
	const char* endings[] = { "", "K", "M", "B", "T", "Qa", "Qi" };
	if (number < 10000) return packs::text(number);
	int ending = 0;
	while (number >= 1000 && ending < 6) {
		number /= 1000;
		ending++;
	}
	return packs::text(number) + endings[ending];
}
