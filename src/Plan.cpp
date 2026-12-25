#include "Plan.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;
using plan::PlanLevel;

using Paths = std::array<std::vector<PlanLevel>, plan::PATHS.size()>;
static constexpr int PATH_COUNT = plan::PATHS.size();

static Paths load() {
	Paths loaded;
	for (int path = 0; path < PATH_COUNT; path++) {
		auto saved = Mod::get()->getSavedValue<matjson::Value>(fmt::format("path-{}", path));
		if (!saved.isArray()) continue;
		int previous = 0;
		for (auto& item : saved) {
			PlanLevel level;
			level.id = item["id"].asInt().unwrapOr(0);
			if (level.id <= 0) continue;
			level.name = item["name"].asString().unwrapOr("Unknown");
			level.skipped = item["skipped"].asBool().unwrapOr(false);
			// Plans from before v2 were just a line, so each level was after the one before it.
			level.after = item["after"].asInt().unwrapOr(previous);
			level.side = item["side"].asInt().unwrapOr(0);
			level.placed = item.contains("x") && item.contains("y");
			level.spot.x = item["x"].asDouble().unwrapOr(0);
			level.spot.y = item["y"].asDouble().unwrapOr(0);
			level.face = item["face"].asInt().unwrapOr(0);
			level.glow = item["glow"].asInt().unwrapOr(0);
			level.stars = item["stars"].asInt().unwrapOr(0);
			loaded[path].push_back(level);
			previous = level.id;
		}
	}
	return loaded;
}

static void save(int path, const std::vector<PlanLevel>& levels) {
	auto list = matjson::Value::array();
	for (auto& level : levels) {
		auto item = matjson::makeObject({
			{ "id", level.id }, { "name", level.name }, { "skipped", level.skipped },
			{ "after", level.after }, { "side", level.side },
			{ "face", level.face }, { "glow", level.glow }, { "stars", level.stars }
		});
		if (level.placed) {
			item["x"] = level.spot.x;
			item["y"] = level.spot.y;
		}
		list.push(item);
	}
	Mod::get()->setSavedValue(fmt::format("path-{}", path), list);
}

static PlanLevel* findIn(std::vector<PlanLevel>& levels, int id) {
	auto found = std::ranges::find(levels, id, &PlanLevel::id);
	return found == levels.end() ? nullptr : &*found;
}

// Finds a spot for one level, away from everything else on the map.
static void place(Paths& all, int path, PlanLevel& level) {
	auto& start = places::start(path);
	auto parent = findIn(all[path], level.after);

	std::vector<places::Spot> taken;
	std::vector<places::Line> lines;
	bool startTaken = false;
	for (int other = 0; other < PATH_COUNT; other++) {
		// Keep the names and the first spots clear.
		auto& reserved = places::start(other);
		for (int x : { -30, 0, 30 }) taken.push_back({ reserved.title.x + x, reserved.title.y });
		taken.push_back(reserved.first);

		for (auto& placed : all[other]) {
			if (!placed.placed) continue;
			taken.push_back(placed.spot);
			if (other == path && std::hypot(placed.spot.x - start.first.x, placed.spot.y - start.first.y) < 30) startTaken = true;
			auto before = findIn(all[other], placed.after);
			if (before && before->placed) lines.push_back({ before->spot, placed.spot });
		}
	}

	level.placed = true;
	if (!parent && !startTaken) {
		level.spot = start.first;
		return;
	}

	auto from = parent ? parent->spot : start.first;
	auto direction = start.direction;
	if (parent) {
		if (auto before = findIn(all[path], parent->after)) direction = places::directionTo(before->spot, parent->spot);
	}
	level.spot = places::find(from, direction, level.side, level.id, taken, lines);
}

static void placeNewLevels(Paths& all) {
	size_t longest = 0;
	for (auto& levels : all) longest = std::max(longest, levels.size());

	std::array<bool, PATH_COUNT> changed {};
	// Take turns, so all the paths get room near the middle.
	for (size_t i = 0; i < longest; i++) {
		for (int path = 0; path < PATH_COUNT; path++) {
			if (i >= all[path].size() || all[path][i].placed) continue;
			place(all, path, all[path][i]);
			changed[path] = true;
		}
	}
	for (int path = 0; path < PATH_COUNT; path++) {
		if (changed[path]) save(path, all[path]);
	}
}

// Reads the saved paths, once, the first time they're needed.
static Paths& paths() {
	static Paths all = [] {
		auto loaded = load();
		placeNewLevels(loaded);
		return loaded;
	}();
	return all;
}

// Remembers a level's difficulty face. Gives back true if it changed.
static bool learnFace(PlanLevel& planned, GJGameLevel* level) {
	int stars = level->m_stars.value();
	int face = level->getAverageDifficulty();
	if (level->m_autoLevel) face = -1;
	else if (level->m_demon.value() > 0 || stars == 10) {
		switch (level->m_demonDifficulty) {
			case 3: face = 7; break;  // easy demon
			case 4: face = 8; break;  // medium demon
			case 5: face = 9; break;  // insane demon
			case 6: face = 10; break; // extreme demon
			default: face = 6; break; // hard demon
		}
	}
	// 1 is featured, 2 is epic, 3 is legendary and 4 is mythic.
	int glow = level->m_isEpic > 0 ? std::min(level->m_isEpic + 1, 4) : level->m_featured > 0 ? 1 : 0;

	if (planned.face == face && planned.glow == glow && planned.stars == stars) return false;
	planned.face = face;
	planned.glow = glow;
	planned.stars = stars;
	return true;
}

const std::vector<PlanLevel>& plan::levels(int path) {
	return paths()[path];
}

int plan::pathOf(int levelID) {
	for (int path = 0; path < PATH_COUNT; path++) {
		if (find(path, levelID)) return path;
	}
	return -1;
}

const PlanLevel* plan::find(int path, int levelID) {
	return findIn(paths()[path], levelID);
}

void plan::add(int path, int after, Where where, GJGameLevel* level) {
	int id = level->m_levelID.value();
	if (pathOf(id) != -1) return;
	auto& list = paths()[path];

	PlanLevel fresh;
	fresh.id = id;
	fresh.name = level->m_levelName;
	fresh.after = after;
	learnFace(fresh, level);

	if (after != 0 && where != Where::Between) {
		fresh.side = where == Where::Left ? -1 : 1;
		list.push_back(fresh);
	}
	else {
		// Everything that was after that level now goes after the new one, and needs to move along.
		std::vector<int> moving = { id };
		for (auto& other : list) {
			if (other.after == after) other.after = id;
			if (std::ranges::find(moving, other.after) != moving.end()) {
				other.placed = false;
				moving.push_back(other.id);
			}
		}
		auto before = std::ranges::find(list, after, &PlanLevel::id);
		list.insert(before == list.end() ? list.begin() : before + 1, fresh);
	}
	placeNewLevels(paths());
	save(path, list);
}

void plan::remove(int levelID) {
	int path = pathOf(levelID);
	if (path == -1) return;
	auto& list = paths()[path];

	// Join the levels after it to the one before it.
	int before = find(path, levelID)->after;
	for (auto& level : list) {
		if (level.after == levelID) level.after = before;
	}
	std::erase_if(list, [levelID](auto& level) { return level.id == levelID; });
	save(path, list);
}

bool plan::hasLevelsAfter(int path, int levelID) {
	return std::ranges::any_of(levels(path), [levelID](auto& level) { return level.after == levelID; });
}

void plan::setSkipped(int levelID, bool skipped) {
	int path = pathOf(levelID);
	if (path == -1) return;
	findIn(paths()[path], levelID)->skipped = skipped;
	save(path, paths()[path]);
}

bool plan::isBeaten(int levelID) {
	return GameStatsManager::get()->hasCompletedOnlineLevel(levelID);
}

bool plan::isUnlocked(int path, const PlanLevel& level) {
	for (auto before = find(path, level.after); before; before = find(path, before->after)) {
		if (!before->skipped && !isBeaten(before->id)) return false;
	}
	return true;
}

void plan::updateFaces() {
	for (int path = 0; path < PATH_COUNT; path++) {
		bool changed = false;
		for (auto& planned : paths()[path]) {
			auto level = GameLevelManager::get()->getSavedLevel(planned.id);
			if (level && learnFace(planned, level)) changed = true;
		}
		if (changed) save(path, paths()[path]);
	}
}

int plan::exp() {
	return Mod::get()->getSavedValue<int>("exp");
}

int plan::earnExp(GJGameLevel* level) {
	int id = level->m_levelID.value();
	int stars = level->m_stars.value();
	if (stars <= 0 || pathOf(id) == -1) return 0;

	auto paid = Mod::get()->getSavedValue<std::vector<int>>("exp-levels");
	if (std::ranges::find(paid, id) != paid.end()) return 0;
	paid.push_back(id);
	Mod::get()->setSavedValue("exp-levels", paid);
	Mod::get()->setSavedValue("exp", exp() + stars);
	return stars;
}