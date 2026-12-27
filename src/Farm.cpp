#include "Farm.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;
using farm::Plot;

static int saved(const char* key) {
	return Mod::get()->getSavedValue<int>(key);
}

static void change(const char* key, int amount) {
	Mod::get()->setSavedValue(key, saved(key) + amount);
}

static void changeMoney(double amount) {
	Mod::get()->setSavedValue("money", farm::money() + amount);
}

// Reads the saved plots, once, the first time they're needed.
static std::array<Plot, farm::MAX_PLOTS>& plots() {
	static auto loaded = [] {
		std::array<Plot, farm::MAX_PLOTS> found;
		for (int i = 0; i < farm::MAX_PLOTS; i++) {
			found[i].planted = Mod::get()->getSavedValue<bool>(fmt::format("plot-{}-planted", i));
			// Plants from older versions don't have this saved, and they're all wheat (0).
			found[i].crop = std::clamp(Mod::get()->getSavedValue<int>(fmt::format("plot-{}-crop", i)), 0, farm::CROP_COUNT - 1);
			found[i].levels = Mod::get()->getSavedValue<std::vector<int>>(fmt::format("plot-{}-levels", i));
		}
		return found;
	}();
	return loaded;
}

static void savePlot(int index) {
	auto& plot = plots()[index];
	Mod::get()->setSavedValue(fmt::format("plot-{}-planted", index), plot.planted);
	Mod::get()->setSavedValue(fmt::format("plot-{}-crop", index), plot.crop);
	Mod::get()->setSavedValue(fmt::format("plot-{}-levels", index), plot.levels);
}

int farm::plotCount() {
	return hasUpgrade(Upgrade::Land) ? MAX_PLOTS : START_PLOTS;
}

const Plot& farm::plot(int index) {
	return plots()[index];
}

// Asks the Deserved Stars mod how many stars you have.
static double deservedStars() {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.deserved-stars");
	if (!mod) return 0;
	double total = 0;
	for (auto& [id, amount] : mod->getSavedValue<std::map<std::string, double>>("earned")) total += amount;
	return total;
}

int farm::points() {
	// The tiny extra stops a maths error from turning 2 into 1.9999.
	int earned = static_cast<int>((deservedStars() + 0.0001) / STARS_PER_POINT);
	return std::max(earned - saved("points-spent"), 0);
}

double farm::starsToNextPoint() {
	return STARS_PER_POINT - std::fmod(deservedStars() + 0.0001, STARS_PER_POINT);
}

double farm::money() { return Mod::get()->getSavedValue<double>("money"); }
int farm::seeds(int crop) { return saved(CROPS[crop].seedKey); }
int farm::amount(int crop) { return saved(CROPS[crop].item); }

double farm::sellPrice(int crop) {
	return CROPS[crop].sellPrice * (hasUpgrade(Upgrade::Money) ? MONEY_BOOST : 1.0);
}

static const char* upgradeKey(farm::Upgrade upgrade) {
	return upgrade == farm::Upgrade::Land ? "upgrade-land" : "upgrade-money";
}

bool farm::hasUpgrade(Upgrade upgrade) {
	return Mod::get()->getSavedValue<bool>(upgradeKey(upgrade));
}

int farm::upgradePrice(Upgrade upgrade) {
	return upgrade == Upgrade::Land ? LAND_PRICE : MONEY_PRICE;
}

bool farm::buySeed(int crop) {
	if (points() < CROPS[crop].seedPrice) return false;
	change("points-spent", CROPS[crop].seedPrice);
	change(CROPS[crop].seedKey, 1);
	return true;
}

bool farm::buyUpgrade(Upgrade upgrade) {
	if (hasUpgrade(upgrade) || money() < upgradePrice(upgrade)) return false;
	changeMoney(-upgradePrice(upgrade));
	Mod::get()->setSavedValue(upgradeKey(upgrade), true);
	return true;
}

bool farm::plant(int index, int crop) {
	if (seeds(crop) < 1 || plots()[index].planted) return false;
	change(CROPS[crop].seedKey, -1);
	plots()[index] = { true, crop, {} };
	savePlot(index);
	return true;
}

bool farm::harvest(int index) {
	if (!plots()[index].isReady()) return false;
	change(CROPS[plots()[index].crop].item, 1);
	change("crops-grown", 1); // the Pack Opener mod gives Pack Score for these
	plots()[index] = {};
	savePlot(index);
	return true;
}

bool farm::dig(int index) {
	if (!plots()[index].planted) return false;
	plots()[index] = {};
	savePlot(index);
	return true;
}

int farm::waters() { return saved("waters"); }

// The different levels you've beaten towards the next water.
static std::vector<int> waterLevels() {
	return Mod::get()->getSavedValue<std::vector<int>>("water-levels");
}

int farm::waterProgress() { return waterLevels().size(); }

bool farm::water(int index) {
	auto& plot = plots()[index];
	if (waters() < 1 || !plot.planted || plot.isReady()) return false;
	change("waters", -1);
	plot.levels.push_back(0); // 0 isn't a real level, so it never gets in the way
	savePlot(index);
	return true;
}

// Counts a level for the watering can. Gives back true if it filled up.
static bool fillCan(int levelID) {
	auto levels = waterLevels();
	if (std::ranges::find(levels, levelID) != levels.end()) return false;
	levels.push_back(levelID);
	bool full = static_cast<int>(levels.size()) >= farm::LEVELS_PER_WATER;
	if (full) {
		levels.clear();
		change("waters", 1);
	}
	Mod::get()->setSavedValue("water-levels", levels);
	return full;
}

bool farm::sell(int crop, int count) {
	if (count < 1 || amount(crop) < count) return false;
	change(CROPS[crop].item, -count);
	double earned = count * sellPrice(crop);
	changeMoney(earned);
	// The Pack Opener mod gives Pack Score for this. It only goes up, even when you spend money.
	Mod::get()->setSavedValue("money-from-selling", Mod::get()->getSavedValue<double>("money-from-selling") + earned);
	return true;
}

farm::Growth farm::levelBeaten(int levelID, bool isDemon) {
	Growth growth;
	growth.gotWater = fillCan(levelID);
	for (int i = 0; i < plotCount(); i++) {
		auto& plot = plots()[i];
		// Each level only helps a plant once, so you need different levels.
		if (!plot.planted || plot.isReady() || std::ranges::find(plot.levels, levelID) != plot.levels.end()) continue;
		plot.levels.insert(plot.levels.end(), isDemon ? DEMON_GROWTH : 1, levelID);
		savePlot(i);
		if (plot.isReady()) {
			growth.ready++;
			growth.readyCrop = plot.crop;
		}
		else {
			growth.growing++;
			growth.growingCrop = plot.crop;
		}
	}
	return growth;
}

std::string farm::dollars(double amount) {
	if (amount == std::floor(amount)) return fmt::format("${:.0f}", amount);
	return fmt::format("${:.2f}", amount);
}

CCSprite* farm::picture(const char* name, float width) {
	auto sprite = CCSprite::create(Mod::get()->expandSpriteName(fmt::format("{}.png", name)).data());
	sprite->setScale(width / sprite->getContentSize().width);
	return sprite;
}