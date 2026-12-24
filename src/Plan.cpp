#include "Plan.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;
using plan::PlanLevel;

using Paths = std::array<std::vector<PlanLevel>, plan::PATHS.size()>;

// Reads the saved paths, once, the first time they're needed.
static Paths& paths() {
	static Paths all = [] {
		Paths loaded;
		for (size_t path = 0; path < loaded.size(); path++) {
			auto saved = Mod::get()->getSavedValue<matjson::Value>(fmt::format("path-{}", path));
			if (!saved.isArray()) continue;
			for (auto& item : saved) {
				int id = item["id"].asInt().unwrapOr(0);
				if (id > 0) loaded[path].push_back({ id, item["name"].asString().unwrapOr("Unknown"), item["skipped"].asBool().unwrapOr(false) });
			}
		}
		return loaded;
	}();
	return all;
}

static void save(int path) {
	auto list = matjson::Value::array();
	for (auto& level : paths()[path]) {
		list.push(matjson::makeObject({ { "id", level.id }, { "name", level.name }, { "skipped", level.skipped } }));
	}
	Mod::get()->setSavedValue(fmt::format("path-{}", path), list);
}

const std::vector<PlanLevel>& plan::levels(int path) {
	return paths()[path];
}

int plan::pathOf(int levelID) {
	for (size_t path = 0; path < PATHS.size(); path++) {
		for (auto& level : paths()[path]) {
			if (level.id == levelID) return path;
		}
	}
	return -1;
}

void plan::add(int path, int spot, int levelID, const std::string& name) {
	if (pathOf(levelID) != -1) return;
	auto& list = paths()[path];
	spot = std::clamp(spot, 0, static_cast<int>(list.size()));
	list.insert(list.begin() + spot, PlanLevel { levelID, name, false });
	save(path);
}

void plan::remove(int levelID) {
	int path = pathOf(levelID);
	if (path == -1) return;
	std::erase_if(paths()[path], [levelID](auto& level) { return level.id == levelID; });
	save(path);
}

void plan::setSkipped(int levelID, bool skipped) {
	int path = pathOf(levelID);
	if (path == -1) return;
	for (auto& level : paths()[path]) {
		if (level.id == levelID) level.skipped = skipped;
	}
	save(path);
}

bool plan::isBeaten(int levelID) {
	return GameStatsManager::get()->hasCompletedOnlineLevel(levelID);
}

bool plan::isUnlocked(int path, int spot) {
	for (int before = 0; before < spot; before++) {
		auto& level = paths()[path][before];
		if (!level.skipped && !isBeaten(level.id)) return false;
	}
	return true;
}