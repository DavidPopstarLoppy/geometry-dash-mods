#include "Plan.hpp"
#include "Owner.hpp"
#include "SharedMap.hpp"
#include <matjson/std.hpp>

using namespace geode::prelude;
using plan::PlanLevel;

using Paths = std::array<std::vector<PlanLevel>, plan::PATHS.size()>;
static constexpr int PATH_COUNT = plan::PATHS.size();

bool plan::canEdit() {
	static bool isOwner = [] {
		auto key = file::readString(Mod::get()->getConfigDir(false) / "owner-key.txt");
		return key.isOk() && owner::fingerprint(utils::string::trim(key.unwrap())) == owner::KEY_FINGERPRINT;
	}();
	return isOwner;
}

// The levels you skipped, when you're playing the owner's map.
static const char* skipsKey(bool general) {
	return general ? "my-skips-general" : "my-skips";
}

static std::vector<int> mySkips(bool general) {
	return Mod::get()->getSavedValue<std::vector<int>>(skipsKey(general));
}

static Paths load() {
	Paths loaded;
	// The owner's map is in their save. Everyone else gets the newest one the owner shared.
	matjson::Value shared;
	if (!plan::canEdit()) shared = sharedmap::newest();
	for (int path = 0; path < PATH_COUNT; path++) {
		auto key = fmt::format("path-{}", path);
		auto saved = plan::canEdit() ? Mod::get()->getSavedValue<matjson::Value>(key) : shared[key];
		if (!saved.isArray()) continue;
		int previous = 0;
		auto skips = mySkips(plan::isGeneral(path));
		for (auto& item : saved) {
			PlanLevel level;
			level.id = item["id"].asInt().unwrapOr(0);
			if (level.id <= 0) continue;
			level.general = plan::isGeneral(path);
			level.name = item["name"].asString().unwrapOr("Unknown");
			level.skipped = plan::canEdit()
				? item["skipped"].asBool().unwrapOr(false)
				: std::ranges::find(skips, level.id) != skips.end();
			// Old plans had one level before each one. Even older plans were just a line.
			if (item["after"].isArray()) {
				for (auto& id : item["after"]) level.after.push_back(id.asInt().unwrapOr(0));
			}
			else level.after.push_back(item["after"].asInt().unwrapOr(previous));
			std::erase(level.after, 0);
			level.side = item["side"].asInt().unwrapOr(0);
			level.placed = item.contains("x") && item.contains("y");
			level.spot.x = item["x"].asDouble().unwrapOr(0);
			level.spot.y = item["y"].asDouble().unwrapOr(0);
			level.face = item["face"].asInt().unwrapOr(0);
			level.glow = item["glow"].asInt().unwrapOr(0);
			level.stars = item["stars"].asInt().unwrapOr(0);
			level.requested = item["requested"].asInt().unwrapOr(0);
			level.moons = item["moons"].asBool().unwrapOr(false);
			loaded[path].push_back(level);
			previous = level.id;
		}
	}
	return loaded;
}

static void save(int path, const std::vector<PlanLevel>& levels) {
	if (!plan::canEdit()) return;
	auto list = matjson::Value::array();
	for (auto& level : levels) {
		auto item = matjson::makeObject({
			{ "id", level.id }, { "name", level.name }, { "skipped", level.skipped },
			{ "after", level.after }, { "side", level.side },
			{ "face", level.face }, { "glow", level.glow }, { "stars", level.stars }, { "moons", level.moons }, { "requested", level.requested }
		});
		if (level.placed) {
			item["x"] = level.spot.x;
			item["y"] = level.spot.y;
		}
		list.push(item);
	}
	Mod::get()->setSavedValue(fmt::format("path-{}", path), list);
}

static links::Levels everyLevel(Paths& all) {
	links::Levels levels;
	for (auto& path : all) {
		for (auto& level : path) levels.push_back(&level);
	}
	return levels;
}

// The levels that are on one of the maps.
static links::Levels sameMap(Paths& all, bool general) {
	links::Levels levels;
	for (int other = 0; other < PATH_COUNT; other++) {
		if (plan::isGeneral(other) != general) continue;
		for (auto& level : all[other]) levels.push_back(&level);
	}
	return levels;
}

// The Pack Opener mod reads this to know which levels are on the map.
static void shareLevelIDs(Paths& all) {
	std::vector<int> ids;
	for (auto level : everyLevel(all)) {
		if (std::ranges::find(ids, level->id) == ids.end()) ids.push_back(level->id);
	}
	Mod::get()->setSavedValue("level-ids", ids);
}

// Finds an empty spot near another one, away from everything else on the map.
static places::Spot findSpot(Paths& all, int onPath, const PlanLevel& level, places::Spot from, float direction) {
	std::vector<places::Spot> taken;
	std::vector<places::Line> lines;
	for (int path = 0; path < plan::GENERAL && !plan::isGeneral(onPath); path++) {
		// Keep the names and the first spots clear.
		auto& start = places::start(path);
		for (int x : { -30, 0, 30 }) taken.push_back({ start.title.x + x, start.title.y });
		taken.push_back(start.first);
	}
	auto levels = sameMap(all, plan::isGeneral(onPath));
	for (auto other : levels) {
		if (!other->placed || other->id == level.id) continue;
		taken.push_back(other->spot);
		for (int id : other->after) {
			auto before = links::find(levels, id);
			if (before && before->placed) lines.push_back({ before->spot, other->spot });
		}
	}
	return places::find(from, direction, level.side, level.id, taken, lines);
}

// Places a level next to the one before it.
static void place(Paths& all, int path, PlanLevel& level) {
	auto& start = places::start(path);
	auto levels = sameMap(all, plan::isGeneral(path));
	auto before = level.after.empty() ? nullptr : links::find(levels, level.after[0]);

	if (before && before->placed) {
		auto direction = start.direction;
		auto previous = before->after.empty() ? nullptr : links::find(levels, before->after[0]);
		if (previous && previous->placed) direction = places::directionTo(previous->spot, before->spot);
		level.spot = findSpot(all, path, level, before->spot, direction);
	}
	else {
		bool startTaken = std::ranges::any_of(levels, [&](auto other) {
			return other->placed && std::hypot(other->spot.x - start.first.x, other->spot.y - start.first.y) < 30;
		});
		level.spot = startTaken ? findSpot(all, path, level, start.first, start.direction) : start.first;
	}
	level.placed = true;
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

static Paths readPaths() {
	auto loaded = load();
	placeNewLevels(loaded);
	shareLevelIDs(loaded);
	log::info("Loaded {} levels, editing is {}", everyLevel(loaded).size(), plan::canEdit() ? "on" : "off");
	return loaded;
}

// Reads the saved paths the first time they're needed.
static Paths& paths() {
	static Paths all = readPaths();
	return all;
}

void plan::useNewestMap() {
	if (!canEdit() && sharedmap::takeUpdate()) paths() = readPaths();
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

	bool moons = level->isPlatformer();
	int requested = level->m_starsRequested;
	if (planned.face == face && planned.glow == glow && planned.stars == stars
		&& planned.moons == moons && planned.requested == requested) return false;
	planned.face = face;
	planned.glow = glow;
	planned.stars = stars;
	planned.moons = moons;
	planned.requested = requested;
	return true;
}

const std::vector<PlanLevel>& plan::levels(int path) {
	return paths()[path];
}

int plan::pathOf(int levelID, bool general) {
	for (int path = 0; path < PATH_COUNT; path++) {
		if (isGeneral(path) != general) continue;
		for (auto& level : paths()[path]) {
			if (level.id == levelID) return path;
		}
	}
	return -1;
}

const PlanLevel* plan::find(int levelID, bool general) {
	return links::find(sameMap(paths(), general), levelID);
}

void plan::saveAll() {
	if (!canEdit()) return;
	for (int path = 0; path < PATH_COUNT; path++) save(path, paths()[path]);
	shareLevelIDs(paths());
	// Geode normally waits until the game closes. Saving now lets the map upload while you play.
	if (auto saved = Mod::get()->saveData(); saved.isErr()) log::warn("Couldn't save the map: {}", saved.unwrapErr());
}

static PlanLevel newLevel(GJGameLevel* level, bool general) {
	PlanLevel fresh;
	fresh.general = general;
	fresh.id = level->m_levelID.value();
	fresh.name = level->m_levelName;
	learnFace(fresh, level);
	return fresh;
}

void plan::add(int path, int after, Where where, GJGameLevel* level) {
	if (!canEdit()) return;
	auto fresh = newLevel(level, isGeneral(path));
	if (find(fresh.id, fresh.general)) return;
	auto& all = paths();
	auto& list = all[path];
	auto levels = sameMap(all, fresh.general);
	auto before = links::find(levels, after);

	if (before && where != Where::Between) {
		// A new branch.
		fresh.after = { after };
		fresh.side = where == Where::Left ? -1 : 1;
		place(all, path, fresh);
		list.push_back(fresh);
	}
	else if (before) {
		// Everything that was after that level now goes after the new one.
		fresh.after = { after };
		float direction = places::start(path).direction;
		for (auto other : levels) {
			if (!links::isAfter(*other, after)) continue;
			direction = places::directionTo(before->spot, other->spot);
			std::ranges::replace(other->after, after, fresh.id);
		}
		fresh.spot = findSpot(all, path, fresh, before->spot, direction);
		fresh.placed = true;
		list.push_back(fresh);
	}
	else {
		// It goes before the level that used to be first.
		auto first = std::ranges::find_if(list, [](auto& other) { return other.after.empty(); });
		if (first == list.end()) place(all, path, fresh);
		else {
			fresh.spot = findSpot(all, path, fresh, first->spot, places::start(path).direction + 180);
			fresh.placed = true;
			first->after = { fresh.id };
		}
		list.insert(list.begin(), fresh);
	}
	saveAll();
}

void plan::addAt(places::Spot spot, GJGameLevel* level, bool general) {
	if (!canEdit()) return;
	auto fresh = newLevel(level, general);
	if (find(fresh.id, general)) return;
	fresh.spot = spot;
	fresh.placed = true;

	int closest = general ? GENERAL : 0;
	float best = 1e9f;
	auto check = [&](int path, places::Spot other) {
		float distance = std::hypot(other.x - spot.x, other.y - spot.y);
		if (distance >= best) return;
		best = distance;
		closest = path;
	};
	for (int path = 0; path < GENERAL && !general; path++) {
		check(path, places::start(path).first);
		for (auto& other : paths()[path]) check(path, other.spot);
	}
	paths()[closest].push_back(fresh);
	saveAll();
}

void plan::remove(int levelID, bool general) {
	if (!canEdit()) return;
	int path = pathOf(levelID, general);
	auto level = find(levelID, general);
	if (!level) return;
	links::skipOver(sameMap(paths(), general), *level);
	std::erase_if(paths()[path], [levelID](auto& other) { return other.id == levelID; });
	saveAll();
}

bool plan::hasLevelsAfter(int levelID, bool general) {
	return std::ranges::any_of(sameMap(paths(), general), [levelID](auto level) { return links::isAfter(*level, levelID); });
}

void plan::move(int levelID, bool general, places::Spot spot) {
	if (!canEdit()) return;
	if (auto level = links::find(sameMap(paths(), general), levelID)) level->spot = spot;
}

const PlanLevel* plan::connect(int first, int second, bool general) {
	if (!canEdit()) return nullptr;
	auto levels = sameMap(paths(), general);
	auto one = links::find(levels, first);
	auto two = links::find(levels, second);
	if (!one || !two || one == two) return nullptr;
	auto late = links::connect(levels, *one, *two);
	saveAll();
	return late;
}

void plan::setSkipped(int levelID, bool general, bool skipped) {
	auto level = links::find(sameMap(paths(), general), levelID);
	if (!level) return;
	level->skipped = skipped;
	if (canEdit()) {
		saveAll();
		return;
	}
	auto skips = mySkips(general);
	std::erase(skips, levelID);
	if (skipped) skips.push_back(levelID);
	Mod::get()->setSavedValue(skipsKey(general), skips);
}
bool plan::isBeaten(int levelID) {
	return GameStatsManager::get()->hasCompletedOnlineLevel(levelID);
}

bool plan::isUnlocked(const PlanLevel& level) {
	return links::isOpen(sameMap(paths(), level.general), level, [](auto& other) { return other.skipped || isBeaten(other.id); });
}

std::vector<std::pair<int, bool>> plan::lockedLevels() {
	std::vector<std::pair<int, bool>> locked;
	for (auto level : everyLevel(paths())) {
		if (!isUnlocked(*level)) locked.push_back({ level->id, level->general });
	}
	return locked;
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

// How much exp a level gives. The numbers are the difficulty faces from learnFace.
static int expFor(const PlanLevel& level) {
	if (level.stars <= 0) return 0;
	switch (level.face) {
		case 7: return plan::EASY_DEMON_EXP;
		case 8: return plan::MEDIUM_DEMON_EXP;
		case 6: return plan::HARD_DEMON_EXP;
		case 9: return plan::INSANE_DEMON_EXP;
		case 10: return plan::EXTREME_DEMON_EXP;
		default: return level.stars; // 1 for each star or moon
	}
}

// Before v2.12.0 every demon gave 10, so this gives the rest for ones that were already paid. It only happens once.
static int fixOldDemons() {
	if (Mod::get()->getSavedValue<bool>("demon-exp-fixed")) return 0;
	Mod::get()->setSavedValue("demon-exp-fixed", true);
	int extra = 0;
	std::vector<int> done;
	auto paid = Mod::get()->getSavedValue<std::vector<int>>("exp-levels");
	for (auto level : everyLevel(paths())) {
		if (std::ranges::find(paid, level->id) == paid.end()) continue;
		if (std::ranges::find(done, level->id) != done.end()) continue; // it's on both maps
		done.push_back(level->id);
		extra += expFor(*level) - level->stars;
	}
	Mod::get()->setSavedValue("exp", plan::exp() + extra);
	return extra;
}

// Pays for a level, if it hasn't been paid for yet. Gives back how much.
static int payExp(const PlanLevel& level) {
	int id = level.id;
	int amount = expFor(level);
	if (amount <= 0) return 0;
	auto paid = Mod::get()->getSavedValue<std::vector<int>>("exp-levels");
	if (std::ranges::find(paid, id) != paid.end()) return 0;
	paid.push_back(id);
	Mod::get()->setSavedValue("exp-levels", paid);
	Mod::get()->setSavedValue("exp", plan::exp() + amount);
	return amount;
}

int plan::earnExp(GJGameLevel* level) {
	int id = level->m_levelID.value();
	if (!find(id, false) && !find(id, true)) return 0;
	fixOldDemons();
	return payExp(newLevel(level, false));
}

void plan::claimExp() {
	int amount = fixOldDemons();
	for (auto level : everyLevel(paths())) {
		if (isBeaten(level->id)) amount += payExp(*level);
	}
	if (amount == 0) return;
	Notification::create(
		fmt::format("+{} Level Plan Exp for levels you already beat!", amount), NotificationIcon::Success, 2.5f
	)->show();
}