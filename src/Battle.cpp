#include "Battle.hpp"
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

// Each fighter is saved as one number, and 0 means nobody.
static int toCode(Thing thing) {
	return thing.kind * 1000 + thing.pack * 100 + thing.item + 1;
}

static std::optional<Thing> savedFighter(int slot) {
	int code = Mod::get()->getSavedValue<int>(fmt::format("fighter-{}", slot)) - 1;
	if (code < 0) return std::nullopt;
	Thing thing { code % 1000 / 100, code % 100, code / 1000 };
	if (thing.kind >= packs::KIND_COUNT) return std::nullopt;
	if (thing.pack >= static_cast<int>(packs::all().size())) return std::nullopt;
	if (thing.item >= static_cast<int>(packs::all()[thing.pack].items.size())) return std::nullopt;
	return thing;
}

std::optional<Thing> battle::fighter(int slot) {
	auto thing = savedFighter(slot);
	if (!thing) return std::nullopt;
	// If you sold or fused it, it can't fight anymore.
	int before = 0;
	for (int i = 0; i < slot; i++) {
		if (savedFighter(i) == thing) before++;
	}
	if (packs::owned(*thing) <= before) return std::nullopt;
	return thing;
}

void battle::setFighter(int slot, Thing thing) {
	Mod::get()->setSavedValue(fmt::format("fighter-{}", slot), toCode(thing));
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
		if (i != slot && fighter(i) == thing) amount--;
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
	auto thing = fighter(slot);
	if (!thing) return {};
	auto turn = rules::attack(current(), slot, monster, packs::damage(*thing));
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
