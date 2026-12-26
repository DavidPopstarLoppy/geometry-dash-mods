#include "Packs.hpp"
#include <matjson/std.hpp>
#include <numeric>

using namespace geode::prelude;
using packs::Pack;
using packs::PackLevel;

int packs::score(GJGameLevel* level) {
	int stars = level->m_stars.value();
	if (level->m_autoLevel || stars == 1) return 0;

	// Easy is 2 stars, normal 3, hard 4 or 5, harder 6 or 7, insane 8 or 9.
	if (stars < 10) return stars;

	// TRY THIS: change how much each demon counts for!
	switch (level->m_demonDifficulty) {
		case 3: return 10;  // easy demon
		case 4: return 12;  // medium demon
		case 5: return 20;  // insane demon
		case 6: return 25;  // extreme demon
		default: return 15; // hard demon
	}
}

double packs::average(const std::vector<PackLevel>& levels) {
	if (levels.empty()) return 0;
	int sum = std::accumulate(levels.begin(), levels.end(), 0, [](int total, auto& level) { return total + level.score; });
	return static_cast<double>(sum) / levels.size();
}

int packs::coinsFor(const std::vector<PackLevel>& levels) {
	// Autos score 0, and one auto means no coins.
	if (std::ranges::any_of(levels, [](auto& level) { return level.score == 0; })) return 0;
	// Round first, so averages like 9.3 or 15.5 always land in a group.
	auto rounded = std::lround(average(levels));
	if (rounded <= 9) return 1;
	if (rounded <= 15) return 2;
	return 3;
}

// Reads the saved packs, once, the first time they're needed.
static std::vector<Pack>& list() {
	static std::vector<Pack> loaded = [] {
		std::vector<Pack> found;
		auto saved = Mod::get()->getSavedValue<matjson::Value>("packs");
		if (!saved.isArray()) return found;
		for (auto& item : saved) {
			Pack pack;
			pack.id = item["id"].asInt().unwrapOr(0);
			pack.name = item["name"].asString().unwrapOr("My Pack");
			pack.face = item["face"].asInt().unwrapOr(0);
			if (item["levels"].isArray()) {
				for (auto& level : item["levels"]) {
					pack.levels.push_back({
						static_cast<int>(level["id"].asInt().unwrapOr(0)),
						level["name"].asString().unwrapOr("Unknown"),
						static_cast<int>(level["score"].asInt().unwrapOr(0)),
						level["beaten"].asBool().unwrapOr(false)
					});
				}
			}
			if (pack.id > 0 && pack.levels.size() == packs::LEVELS_PER_PACK) found.push_back(pack);
		}
		return found;
	}();
	return loaded;
}

static void save() {
	auto saved = matjson::Value::array();
	for (auto& pack : list()) {
		auto levels = matjson::Value::array();
		for (auto& level : pack.levels) {
			levels.push(matjson::makeObject({ { "id", level.id }, { "name", level.name }, { "score", level.score }, { "beaten", level.beaten } }));
		}
		saved.push(matjson::makeObject({
			{ "id", pack.id }, { "name", pack.name }, { "face", pack.face }, { "levels", levels }
		}));
	}
	Mod::get()->setSavedValue("packs", saved);
}

const std::vector<Pack>& packs::all() {
	return list();
}

const Pack* packs::find(int id) {
	for (auto& pack : list()) {
		if (pack.id == id) return &pack;
	}
	return nullptr;
}

void packs::add(std::string name, int face, std::vector<PackLevel> levels) {
	int id = Mod::get()->getSavedValue<int>("last-pack-id") + 1;
	Mod::get()->setSavedValue("last-pack-id", id);
	list().push_back({ id, std::move(name), face, std::move(levels) });
	save();
}

void packs::remove(int id) {
	std::erase_if(list(), [id](auto& pack) { return pack.id == id; });
	save();
}

int packs::beaten(const Pack& pack) {
	return std::ranges::count_if(pack.levels, [](auto& level) { return level.beaten; });
}

std::vector<Pack> packs::levelBeaten(int levelID) {
	std::vector<Pack> counted;
	for (auto& pack : list()) {
		for (auto& level : pack.levels) {
			if (level.id != levelID || level.beaten) continue;
			level.beaten = true;
			counted.push_back(pack);
		}
	}
	if (!counted.empty()) save();
	return counted;
}

// The 3 level IDs in number order, like "128-4284013-10565740".
static std::string claimKey(const Pack& pack) {
	std::vector<int> ids;
	for (auto& level : pack.levels) ids.push_back(level.id);
	std::ranges::sort(ids);
	return fmt::format("{}", fmt::join(ids, "-"));
}

bool packs::isClaimed(const Pack& pack) {
	auto claimed = Mod::get()->getSavedValue<std::vector<std::string>>("claimed");
	return std::ranges::find(claimed, claimKey(pack)) != claimed.end();
}

int packs::claim(const Pack& pack) {
	int coins = coinsFor(pack.levels);
	if (coins == 0 || beaten(pack) < LEVELS_PER_PACK || isClaimed(pack)) return 0;

	auto claimed = Mod::get()->getSavedValue<std::vector<std::string>>("claimed");
	claimed.push_back(claimKey(pack));
	Mod::get()->setSavedValue("claimed", claimed);

	Mod::get()->setSavedValue("map-coins", totalCoins() + coins);
	return coins;
}

int packs::totalCoins() {
	return Mod::get()->getSavedValue<int>("map-coins");
}

CCSprite* packs::coin(float size) {
	auto sprite = CCSprite::create("map-coin.png"_spr);
	sprite->setScale(size / sprite->getContentSize().width);
	return sprite;
}