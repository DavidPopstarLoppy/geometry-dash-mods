#include "DeservedStars.hpp"
#include <hiimjustin000.demons_in_between/DemonsInBetweenAPI.hpp>
#include <matjson/std.hpp>
#include <array>
#include <map>

using namespace geode::prelude;

// ---------------------------------------------------------------
// TRY THIS: change these numbers to change what each demon gives!
// The order matches the Demons In Between difficulties.
// ---------------------------------------------------------------
constexpr std::array<double, 31> DEMON_STARS = {
	0,      //  0 (not used)
	9,      //  1 Free
	9.5,    //  2 Peaceful
	10,     //  3 Simple
	10.5,   //  4 Easy
	11,     //  5 Casual
	11.5,   //  6 Mild
	12,     //  7 Medium
	12.75,  //  8 Normal
	13.5,   //  9 Moderate
	14.25,  // 10 Tricky
	15,     // 11 Hard
	16,     // 12 Harder
	17,     // 13 Tough
	18,     // 14 Wild
	19,     // 15 Insane
	20,     // 16 Cruel
	21,     // 17 Crazy
	22,     // 18 Bizarre
	23,     // 19 Brutal
	24,     // 20 Extreme
	// After Extreme it goes up by 2.
	26,     // 21 Radical
	28,     // 22 Supreme
	30,     // 23 Ultimate
	32,     // 24 Horrendous
	// The hardest demons get special amounts.
	37,     // 25 Inhumane
	40,     // 26 Slaughter
	50,     // 27 Apocalyptic
	65,     // 28 Divine
	75,     // 29 Silent
	100     // 30 Infinite
};

// Level ID -> difficulty number, filled in by Demons In Between.
static std::map<int, int> s_demons;

// Listen for Demons In Between finishing its download of the demon list.
$execute {
	DemonsInBetweenLoadedEvent().listen([](const std::map<int, LadderDemon>& demons) {
		for (auto& [id, demon] : demons) s_demons[id] = demon.difficulty;
		log::info("Got {} demons from Demons In Between", s_demons.size());
		ds::countBeatenLevels();
		return false; // let other mods hear about it too
	}).leak();
}

// The normal game only has 5 demon types, so use those when
// Demons In Between is missing or doesn't know the level.
static int normalDemon(GJGameLevel* level) {
	switch (level->m_demonDifficulty) {
		case 3: return 4;   // Easy
		case 4: return 7;   // Medium
		case 5: return 15;  // Insane
		case 6: return 20;  // Extreme
		default: return 11; // Hard
	}
}

static bool isDemon(GJGameLevel* level) {
	return level->m_stars.value() >= 10;
}

// Every beaten level and what it gave: level ID -> DS. Saved with the mod.
static std::map<std::string, double>& earned() {
	static auto levels = Mod::get()->getSavedValue<std::map<std::string, double>>("earned");
	return levels;
}

static void save() {
	Mod::get()->setSavedValue("earned", earned());
}

// Autos are the 1-star levels. Main levels don't count as autos,
// because Stereo Madness gives 1 star but you really have to play it!
static bool isAuto(GJGameLevel* level) {
	if (level->m_levelType == GJLevelType::Main) return false;
	return level->m_autoLevel || level->m_stars.value() == 1;
}

static bool isBeaten(GJGameLevel* level) {
	auto stats = GameStatsManager::get();
	if (level->m_levelType == GJLevelType::Main) return stats->hasCompletedMainLevel(level->m_levelID.value());
	return stats->hasCompletedLevel(level);
}

// Writes a level into the list. Returns true if the list changed.
static bool record(GJGameLevel* level) {
	// Autos give nothing, so take them off the list if they're on it.
	if (isAuto(level)) return earned().erase(fmt::to_string(level->m_levelID.value())) > 0;

	auto amount = ds::worth(level);
	if (amount <= 0) return false;

	int id = level->m_levelID.value();
	auto key = fmt::to_string(id);
	auto found = earned().find(key);
	if (found != earned().end()) {
		if (found->second == amount) return false;
		// Don't swap a real Demons In Between value for a guess.
		if (isDemon(level) && !s_demons.contains(id)) return false;
	}
	earned()[key] = amount;
	return true;
}

double ds::worth(GJGameLevel* level) {
	if (!level || isAuto(level)) return 0;
	if (!isDemon(level)) return std::max(level->m_stars.value(), 0);

	auto found = s_demons.find(level->m_levelID.value());
	int difficulty = found != s_demons.end() ? found->second : normalDemon(level);
	return DEMON_STARS[std::clamp(difficulty, 1, 30)];
}

double ds::award(GJGameLevel* level) {
	if (!level || !isBeaten(level)) return 0;
	bool isNew = !earned().contains(fmt::to_string(level->m_levelID.value()));
	if (!record(level)) return 0;
	save();
	return isNew ? worth(level) : 0;
}

void ds::countBeatenLevels() {
	// Older versions gave autos 1 DS. Main levels have IDs up to 22, so leave those alone.
	bool changed = std::erase_if(earned(), [](auto& entry) {
		return entry.second == 1 && numFromString<int>(entry.first).unwrapOr(0) > 22;
	}) > 0;
	auto manager = GameLevelManager::get();

	// The main levels, then the four platformer towers.
	auto countMain = [&](int id) {
		if (GameStatsManager::get()->hasCompletedMainLevel(id)) {
			if (auto level = manager->getMainLevel(id, true)) changed |= record(level);
		}
	};
	for (int id = 1; id <= 22; id++) countMain(id);
	for (int id = 5001; id <= 5004; id++) countMain(id);

	for (auto levels : { manager->m_onlineLevels, manager->m_dailyLevels, manager->m_gauntletLevels }) {
		auto keys = levels ? levels->allKeys() : nullptr;
		if (!keys) continue;
		for (auto key : CCArrayExt<CCObject*>(keys)) {
			// Some of the game's lists are labelled with numbers and some with text.
			CCObject* item = nullptr;
			if (auto number = typeinfo_cast<CCInteger*>(key)) item = levels->objectForKey(number->getValue());
			else if (auto word = typeinfo_cast<CCString*>(key)) item = levels->objectForKey(word->getCString());

			auto level = typeinfo_cast<GJGameLevel*>(item);
			if (level && level->m_normalPercent.value() >= 100 && isBeaten(level)) changed |= record(level);
		}
	}

	if (changed) save();
	log::info("{} DS from {} levels", text(total()), levelCount());
}

double ds::total() {
	double sum = 0;
	for (auto& [id, amount] : earned()) sum += amount;
	return sum;
}

int ds::levelCount() {
	return earned().size();
}

std::string ds::text(double amount) {
	auto result = fmt::format("{:.2f}", amount);
	while (result.back() == '0') result.pop_back();
	if (result.back() == '.') result.pop_back();
	return result;
}

CCSprite* ds::star(float size) {
	auto sprite = CCSprite::create("deserved-star.png"_spr);
	sprite->setScale(size / sprite->getContentSize().width);
	return sprite;
}