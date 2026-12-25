#include "Bonus.hpp"
#include "Packs.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;

// Some main levels give 10 or more stars without being demons, so check those by ID:
// Clubstep, Theory of Everything 2 and Deadlocked.
static bool isDemon(GJGameLevel* level) {
	if (level->m_levelType == GJLevelType::Main) {
		int id = level->m_levelID.value();
		return id == 14 || id == 18 || id == 20;
	}
	return level->m_stars.value() >= 10;
}

// Looks through the three paths in the Level Plan mod.
static bool isInLevelPlan(int levelID) {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.level-plan");
	if (!mod) return false;
	for (int path = 0; path < 3; path++) {
		auto levels = mod->getSavedValue<matjson::Value>(fmt::format("path-{}", path));
		if (!levels.isArray()) continue;
		for (auto& level : levels) {
			if (level["id"].asInt().unwrapOr(0) == levelID) return true;
		}
	}
	return false;
}

static std::vector<int> gauntletLevels(GJMapPack* gauntlet) {
	std::vector<int> ids;
	if (!gauntlet->m_levels) return ids;
	for (auto text : CCArrayExt<CCObject*>(gauntlet->m_levels)) {
		if (auto id = typeinfo_cast<CCString*>(text)) ids.push_back(id->intValue());
	}
	return ids;
}

static bool isFinished(GJMapPack* gauntlet) {
	auto ids = gauntletLevels(gauntlet);
	return !ids.empty() && std::ranges::all_of(ids, [](int id) {
		return GameStatsManager::get()->hasCompletedGauntletLevel(id);
	});
}

GJMapPack* bonus::unfinishedGauntlet(GJGameLevel* level) {
	auto gauntlets = GameLevelManager::get()->m_savedGauntlets;
	if (!level->m_gauntletLevel || !gauntlets) return nullptr;
	int id = level->m_levelID.value();

	for (auto [key, gauntlet] : CCDictionaryExt<std::string, GJMapPack*>(gauntlets)) {
		if (!gauntlet) continue;
		auto ids = gauntletLevels(gauntlet);
		if (std::ranges::find(ids, id) != ids.end()) return isFinished(gauntlet) ? nullptr : gauntlet;
	}
	return nullptr;
}

bonus::Reward bonus::forLevel(GJGameLevel* level, GJMapPack* gauntlet) {
	Reward reward;
	int id = level->m_levelID.value();

	// Main levels pay by their stars. Everything else pays its Deserved Stars.
	if (level->m_levelType == GJLevelType::Main) reward.score = level->m_stars.value() * MAIN_LEVEL_PER_STAR;
	else reward.score = packs::worth(id);

	// The game numbers events from 200000, weeklies from 100000, and dailies below that.
	int timed = level->m_dailyID.value();
	auto times = [&](const char* name, int amount) {
		reward.score *= amount;
		reward.reasons.push_back(fmt::format("{} x{}", name, amount));
	};
	if (reward.score > 0 && timed > 0) {
		if (timed > 200000) times("Event", EVENT_TIMES);
		else if (timed > 100000) times("Weekly", WEEKLY_TIMES);
		else times("Daily", DAILY_TIMES);
	}

	auto extra = [&](const char* name, int amount) {
		reward.score += amount;
		reward.reasons.push_back(fmt::format("{} +{}", name, amount));
	};
	if (isDemon(level)) extra("Demon", DEMON_EXTRA);
	if (level->m_levelType != GJLevelType::Main && isInLevelPlan(id)) extra("Level Plan", LEVEL_PLAN_EXTRA);
	if (gauntlet && isFinished(gauntlet)) extra("Gauntlet", GAUNTLET_EXTRA);
	return reward;
}

void bonus::countMapCoins() {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.my-map-packs");
	if (!mod) return;
	int coins = mod->getSavedValue<int>("map-coins");
	int fresh = coins - Mod::get()->getSavedValue<int>("map-coins-counted");
	if (fresh <= 0) return;

	Mod::get()->setSavedValue("map-coins-counted", coins);
	packs::addScore(fresh * PER_MAP_COIN);
	Notification::create(
		fmt::format("+{} Pack Score from Map Coins!", fresh * PER_MAP_COIN), NotificationIcon::Success, 2.5f
	)->show();
}