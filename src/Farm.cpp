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

// Reads the saved plots, once, the first time they're needed.
static std::array<Plot, farm::PLOTS>& plots() {
	static auto loaded = [] {
		std::array<Plot, farm::PLOTS> found;
		for (int i = 0; i < farm::PLOTS; i++) {
			found[i].planted = Mod::get()->getSavedValue<bool>(fmt::format("plot-{}-planted", i));
			found[i].levels = Mod::get()->getSavedValue<std::vector<int>>(fmt::format("plot-{}-levels", i));
		}
		return found;
	}();
	return loaded;
}

static void savePlot(int index) {
	Mod::get()->setSavedValue(fmt::format("plot-{}-planted", index), plots()[index].planted);
	Mod::get()->setSavedValue(fmt::format("plot-{}-levels", index), plots()[index].levels);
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
	// The tiny extra stops a maths error from turning 10 into 9.9999.
	int earned = static_cast<int>((deservedStars() + 0.0001) / STARS_PER_POINT);
	return std::max(earned - saved("points-spent"), 0);
}

int farm::seeds() { return saved("seeds"); }
int farm::wheat() { return saved("wheat"); }
int farm::money() { return saved("money"); }

bool farm::buySeed() {
	if (points() < SEED_PRICE) return false;
	change("points-spent", SEED_PRICE);
	change("seeds", 1);
	return true;
}

bool farm::plant(int index) {
	if (seeds() < 1 || plots()[index].planted) return false;
	change("seeds", -1);
	plots()[index] = { true, {} };
	savePlot(index);
	return true;
}

bool farm::harvest(int index) {
	if (!plots()[index].isReady()) return false;
	plots()[index] = {};
	savePlot(index);
	change("wheat", 1);
	return true;
}

bool farm::sellWheat(int amount) {
	if (amount < 1 || wheat() < amount) return false;
	change("wheat", -amount);
	change("money", amount * WHEAT_PRICE);
	return true;
}

farm::Growth farm::levelBeaten(int levelID) {
	Growth growth;
	for (int i = 0; i < PLOTS; i++) {
		auto& plot = plots()[i];
		// Each level only helps a plant once, so you need different levels.
		if (!plot.planted || plot.isReady() || std::ranges::find(plot.levels, levelID) != plot.levels.end()) continue;
		plot.levels.push_back(levelID);
		savePlot(i);
		if (plot.isReady()) growth.ready++;
		else growth.growing++;
	}
	return growth;
}

CCSprite* farm::picture(const char* name, float width) {
	auto sprite = CCSprite::create(Mod::get()->expandSpriteName(fmt::format("{}.png", name)).data());
	sprite->setScale(width / sprite->getContentSize().width);
	return sprite;
}