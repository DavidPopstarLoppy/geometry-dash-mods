#include "Battle.hpp"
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
		for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
			found.attacks[slot] = mod->getSavedValue<int>(fmt::format("battle-attacks-{}", slot), shared);
		}
		found.attackBuffs = mod->getSavedValue<int>("battle-attack-buffs");
		found.scoreBuffs = mod->getSavedValue<int>("battle-score-buffs");
		found.healthBuffs = mod->getSavedValue<int>("battle-health-buffs");
		found.choosing = mod->getSavedValue<bool>("battle-choosing");
		found.health = mod->getSavedValue<std::vector<double>>("battle-health");
		if (!found.choosing && found.health.size() != found.fullHealth().size()) rules::start(found);
		return found;
	}();
	return loaded;
}

void battle::save() {
	auto mod = Mod::get();
	auto& now = current();
	mod->setSavedValue("battle-level", now.level);
	for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
		mod->setSavedValue(fmt::format("battle-attacks-{}", slot), now.attacks[slot]);
	}
	mod->setSavedValue("battle-attack-buffs", now.attackBuffs);
	mod->setSavedValue("battle-score-buffs", now.scoreBuffs);
	mod->setSavedValue("battle-health-buffs", now.healthBuffs);
	mod->setSavedValue("battle-choosing", now.choosing);
	mod->setSavedValue("battle-health", now.health);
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
	auto found = dojo::find(-code);
	// It can't fight while it's in the dojo.
	if (!found || found->spot != -1) return std::nullopt;
	return found;
}

std::optional<Thing> battle::fighter(int slot) {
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
	auto first = fighter(0);
	if (!first) return 1;
	for (int slot = 1; slot < rules::TEAM_SIZE; slot++) {
		auto other = fighter(slot);
		if (!other || other->pack != first->pack) return 1;
	}
	return SAME_PACK;
}

double battle::damage(int slot) {
	if (auto found = trained(slot)) return dojo::damage(*found) * teamBonus();
	auto thing = normalFighter(slot);
	return thing ? packs::damage(*thing) * teamBonus() : 0;
}

void battle::startTraining(Thing thing, int id) {
	if (spare(thing, -1) > 0) return; // you have another one that isn't on your team
	for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
		if (normalFighter(slot) != thing) continue;
		saveCode(slot, -id);
		return;
	}
}

void battle::stopTraining(Thing thing, int id) {
	for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
		if (savedCode(slot) == -id) saveCode(slot, packs::toCode(thing));
	}
}

bool battle::hasTeam() {
	for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
		if (fighter(slot)) return true;
	}
	return false;
}

int battle::spare(Thing thing, int slot) {
	int amount = packs::owned(thing);
	for (int i = 0; i < rules::TEAM_SIZE; i++) {
		if (i != slot && normalFighter(i) == thing) amount--;
	}
	return amount;
}

int battle::attacks(int slot) {
	return fighter(slot) ? current().attacks[slot] : 0;
}

int battle::allAttacks() {
	int total = 0;
	for (int slot = 0; slot < rules::TEAM_SIZE; slot++) total += attacks(slot);
	return total;
}

rules::Turn battle::attack(int slot, int monster) {
	if (!fighter(slot)) return {};
	auto turn = rules::attack(current(), slot, monster, damage(slot));
	if (!turn.hit) return turn;
	if (turn.won) packs::addScore(turn.reward);
	save();
	return turn;
}

void battle::addAttacks(int amount) {
	for (int& attacks : current().attacks) attacks += amount;
	save();
}

void battle::reset() {
	// The fighters are saved somewhere else, so they don't change.
	current() = {};
	rules::start(current());
	save();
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
