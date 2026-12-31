#include "Bonus.hpp"
#include "Battle.hpp"
#include "Dojo.hpp"
#include "Packs.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;

// A level's difficulty in the Rated Unrateds mod: 0 is Auto and 6 to 10 are the demons.
// It's -1 if it isn't in there, or if the game really rated it.
static int ratedUnrated(GJGameLevel* level) {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.rated-unrateds");
	if (!mod || level->m_stars.value() > 0) return -1;
	const auto levels = mod->getSavedValue<matjson::Value>("rated-levels");
	return levels[fmt::to_string(level->m_levelID.value())][0].asInt().unwrapOr(-1);
}

// Some main levels give 10 or more stars without being demons, so check those by ID:
// Clubstep, Theory of Everything 2 and Deadlocked.
static bool isDemon(GJGameLevel* level) {
	if (level->m_levelType == GJLevelType::Main) {
		int id = level->m_levelID.value();
		return id == 14 || id == 18 || id == 20;
	}
	return level->m_stars.value() >= 10 || ratedUnrated(level) >= 6;
}

// Looks through the three paths in the Level Plan mod.
static bool isInLevelPlan(int levelID) {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.level-plan");
	if (!mod) return false;
	if (mod->hasSavedValue("level-ids")) {
		auto ids = mod->getSavedValue<std::vector<int>>("level-ids");
		return std::ranges::find(ids, levelID) != ids.end();
	}
	// Level Plan versions before v2.5.0 don't have that list.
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

bool bonus::beatenBefore(GJGameLevel* level) {
	if (level->m_normalPercent.value() >= 100) return true;
	auto stats = GameStatsManager::get();
	// The game remembers this even if you delete the level and download it again.
	if (level->m_levelType == GJLevelType::Main) return stats->hasCompletedMainLevel(level->m_levelID.value());
	return stats->hasCompletedLevel(level);
}

double bonus::collection() {
	int total = 0;
	for (int pack = 0; pack < static_cast<int>(packs::all().size()); pack++) {
		for (int item = 0; item < static_cast<int>(packs::all()[pack].items.size()); item++) {
			for (int kind = 0; kind < packs::KIND_COUNT; kind++) {
				packs::Thing thing { pack, item, kind };
				if (packs::owned(thing) > 0 || dojo::has(thing)) total++;
			}
		}
	}
	return 1 + total * PER_COLLECTABLE;
}

double bonus::times() {
	return collection() * battle::current().scoreTimes();
}

double bonus::battleTimes() {
	return collection() * battle::current().expScore();
}

std::vector<std::string> bonus::timesReasons() {
	std::vector<std::string> reasons;
	if (double times = collection(); times > 1) reasons.push_back(fmt::format("Collection x{}", packs::text(times)));
	if (double times = battle::current().levelTimes(); times > 1) reasons.push_back(fmt::format("Battle x{}", packs::text(times)));
	if (double times = battle::current().otherTimes(); times > 1) reasons.push_back(fmt::format("Skill x{}", packs::text(times)));
	if (double times = battle::current().expScore(); times > 1) reasons.push_back(fmt::format("EXP x{}", packs::text(times)));
	return reasons;
}

static double add(double amount) {
	double before = packs::score();
	packs::addScore(amount);
	return packs::score() - before;
}

double bonus::earn(double amount) { return add(amount * times()); }
double bonus::earnFromBattle(double amount, double times) { return add(amount * times); }

// How many new things there are since last time. Remembers them, so they only count once.
static int countNew(const char* key, int total) {
	int fresh = total - Mod::get()->getSavedValue<int>(key);
	if (fresh <= 0) return 0;
	Mod::get()->setSavedValue(key, total);
	return fresh;
}

double bonus::payExp() {
	int prizes = countNew("exp-prizes", battle::current().exp / rules::EXP_PER_PRIZE);
	return prizes > 0 ? add(prizes * rules::EXP_PRIZE) : 0;
}

// Reads a number that one of the other mods saved.
static int savedIn(const char* modID, const char* key) {
	auto mod = Loader::get()->getLoadedMod(modID);
	return mod ? mod->getSavedValue<int>(key) : 0;
}

static bool beatenOnline(int id) {
	if (GameStatsManager::get()->hasCompletedOnlineLevel(id)) return true;
	auto saved = GameLevelManager::get()->getSavedLevel(id);
	return saved && saved->m_normalPercent.value() >= 100;
}

// Which Rated Unrateds already gave attacks, or trained the dojo.
static matjson::Value paidLevels(const char* key) {
	auto paid = Mod::get()->getSavedValue<matjson::Value>(key);
	return paid.isObject() ? paid : matjson::Value::object();
}

void bonus::remember(GJGameLevel* level, bool trained) {
	if (ratedUnrated(level) <= 0) return;
	for (auto key : { "attacks-paid", "dojo-paid" }) {
		if (!trained && std::string_view(key) == "dojo-paid") continue;
		auto paid = paidLevels(key);
		paid.set(fmt::to_string(level->m_levelID.value()), true);
		Mod::get()->setSavedValue(key, paid);
	}
}

// If you beat a level before it was rated, it gives its attacks and dojo training here instead.
// The training waits until someone is in the dojo.
static void payRatedUnrateds() {
	auto rated = Loader::get()->getLoadedMod("davidpopstarloppy.rated-unrateds");
	if (!rated) return;
	const auto levels = rated->getSavedValue<matjson::Value>("rated-levels");
	if (!levels.isObject()) return;

	// Counts the levels that didn't pay yet, and remembers them.
	auto countUnpaid = [&](const char* key) {
		std::pair<int, int> found; // normal levels and demons
		auto paid = paidLevels(key);
		for (auto& info : levels) {
			auto text = info.getKey().value_or("");
			int id = numFromString<int>(text).unwrapOr(0);
			int difficulty = info[0].asInt().unwrapOr(-1);
			if (id <= 0 || difficulty <= 0 || paid.contains(text) || !beatenOnline(id)) continue;
			(difficulty >= 6 ? found.second : found.first)++;
			paid.set(text, true);
		}
		if (found.first + found.second > 0) Mod::get()->setSavedValue(key, paid);
		return found;
	};

	if (battle::hasTeam()) {
		auto [normal, demons] = countUnpaid("attacks-paid");
		if (int attacks = normal + demons * 2; attacks > 0) {
			battle::addAttacks(attacks);
			log::info("Rated Unrateds gave {} attacks", attacks);
			Notification::create(
				fmt::format("Rated Unrateds: your team can attack {} more time{}!", attacks, attacks == 1 ? "" : "s"),
				NotificationIcon::Info, 2.5f
			)->show();
		}
	}
	if (dojo::isTraining()) {
		auto [normal, demons] = countUnpaid("dojo-paid");
		if (normal + demons > 0) dojo::train(normal, demons);
	}
}

// Pack Score for new Sparks and Bolts from the Rated Unrateds mod. It remembers how many each
// level paid, so changing the list of ratings never gets in the way of new ones.
static int scoreFromSparks() {
	constexpr auto RATED = "davidpopstarloppy.rated-unrateds";
	auto rated = Loader::get()->getLoadedMod(RATED);
	if (!rated) return 0;
	const auto levels = rated->getSavedValue<matjson::Value>("rated-levels");
	if (!levels.isObject()) return 0;

	// The first time, this pays the old way (by your totals) and writes down what's paid.
	bool first = !Mod::get()->hasSavedValue("sparks-paid");
	auto paid = first ? matjson::Value::object() : Mod::get()->getSavedValue<matjson::Value>("sparks-paid");
	int fresh = 0;
	if (first) fresh = countNew("sparks-counted", savedIn(RATED, "sparks-total"))
		+ countNew("bolts-counted", savedIn(RATED, "bolts-total"));

	for (auto& info : levels) {
		auto key = info.getKey().value_or("");
		int id = numFromString<int>(key).unwrapOr(0);
		if (id <= 0) continue;
		if (!beatenOnline(id)) continue;
		int sparks = info[1].asInt().unwrapOr(0);
		int before = std::as_const(paid)[key].asInt().unwrapOr(0);
		if (sparks <= before) continue;
		if (!first) fresh += sparks - before;
		paid.set(key, sparks);
	}
	Mod::get()->setSavedValue("sparks-paid", paid);
	return fresh * bonus::PER_SPARK;
}

// Pack Score for Gold from Rated Unrateds. Leftover Gold waits until there's enough.
static int scoreFromGold() {
	int total = savedIn("davidpopstarloppy.rated-unrateds", "gold-ever");
	int counted = Mod::get()->getSavedValue<int>("gold-counted");
	int score = std::max(total - counted, 0) / bonus::GOLD_PER_SCORE;
	if (score > 0) Mod::get()->setSavedValue("gold-counted", counted + score * bonus::GOLD_PER_SCORE);
	return score;
}

bonus::Reward bonus::forLevel(GJGameLevel* level, GJMapPack* gauntlet) {
	Reward reward;
	int id = level->m_levelID.value();

	// Main levels pay by their stars. Everything else pays by its Deserved Stars.
	if (level->m_levelType == GJLevelType::Main) reward.score = level->m_stars.value() * MAIN_LEVEL_PER_STAR;
	else reward.score = packs::worth(id) * PER_DESERVED_STAR;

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
	if (int sparks = scoreFromSparks(); sparks > 0) extra("Sparks/Bolts", sparks);
	if (int gold = scoreFromGold(); gold > 0) extra("Gold", gold);
	if (isDemon(level)) extra("Demon", DEMON_EXTRA);
	if (level->m_levelType != GJLevelType::Main && isInLevelPlan(id)) extra("Level Plan", LEVEL_PLAN_EXTRA);
	if (gauntlet && isFinished(gauntlet)) extra("Gauntlet", GAUNTLET_EXTRA);
	return reward;
}

int bonus::attacks(GJGameLevel* level) {
	if (level->m_levelType != GJLevelType::Main) {
		// Rated levels give stars or moons, and autos are the ones that give 1.
		int stars = level->m_stars.value();
		// Rated Unrateds count too, if they aren't autos.
		bool isRated = stars > 1 && !level->m_autoLevel;
		if (!isRated && ratedUnrated(level) <= 0) return 0;
	}
	return isDemon(level) ? 2 : 1;
}

// Pack Score for Mana Orbs. Leftover orbs wait until there's 100.
static int scoreFromOrbs() {
	// Stat 22 is every orb you've ever collected, so buying things doesn't matter.
	int total = GameStatsManager::get()->getStat("22");
	// The first time, start from the orbs you already have.
	if (!Mod::get()->hasSavedValue("orbs-counted")) Mod::get()->setSavedValue("orbs-counted", total);
	int counted = Mod::get()->getSavedValue<int>("orbs-counted");
	int score = std::max(total - counted, 0) / bonus::ORBS_PER_SCORE;
	if (score > 0) Mod::get()->setSavedValue("orbs-counted", counted + score * bonus::ORBS_PER_SCORE);
	return score;
}

// Pack Score for user coins, starting from the ones you already have.
static int scoreFromUserCoins() {
	int total = GameStatsManager::get()->getStat("12");
	if (!Mod::get()->hasSavedValue("user-coins-counted")) Mod::get()->setSavedValue("user-coins-counted", total);
	return countNew("user-coins-counted", total) * bonus::PER_USER_COIN;
}

// Pack Score for the money you got from selling plants. Leftover dollars wait until there's enough.
static int scoreFromSales() {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.level-farming");
	if (!mod) return 0;
	double total = mod->getSavedValue<double>("money-from-selling");
	double counted = Mod::get()->getSavedValue<double>("farm-money-counted");
	// The tiny extra stops a maths error from turning 5 into 4.9999.
	int score = static_cast<int>(std::max(total - counted + .0001, 0.) / bonus::DOLLARS_PER_SCORE);
	if (score > 0) Mod::get()->setSavedValue("farm-money-counted", counted + score * bonus::DOLLARS_PER_SCORE);
	return score;
}

void bonus::countExtras() {
	payRatedUnrateds();
	// This is for the EXP from levels you beat before EXP was added.
	if (double prize = payExp(); prize > 0) {
		log::info("Battle EXP gave {} Pack Score", prize);
		Notification::create(fmt::format("Battle EXP: +{} Pack Score!", packs::text(prize)), NotificationIcon::Success, 3.f)->show();
	}
	int total = 0;
	std::vector<std::string> reasons;
	auto add = [&](const char* name, int score) {
		if (score <= 0) return;
		total += score;
		reasons.push_back(fmt::format("{} +{}", name, score));
	};
	add("Mana Orbs", scoreFromOrbs());
	add("Map Coins", countNew("map-coins-counted", savedIn("davidpopstarloppy.my-map-packs", "map-coins")) * PER_MAP_COIN);
	add("User Coins", scoreFromUserCoins());
	add("Sparks/Bolts", scoreFromSparks());
	add("Gold", scoreFromGold());
	add("Farm sales", scoreFromSales());
	add("Plants", countNew("crops-counted", savedIn("davidpopstarloppy.level-farming", "crops-grown")) * PER_CROP);
	if (total <= 0) return;

	for (auto& reason : timesReasons()) reasons.push_back(reason);
	double got = earn(total);
	Notification::create(
		fmt::format("+{} Pack Score ({})", packs::text(got), fmt::join(reasons, ", ")), NotificationIcon::Success, 2.5f
	)->show();
}
