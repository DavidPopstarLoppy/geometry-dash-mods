#include "GdMap.hpp"
#include "Plan.hpp"
#include <matjson/std.hpp>
#include <Geode/Geode.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <ctime>
#include <thread>

using namespace geode::prelude;
using gdmap::Map;
using gdmap::Status;

static constexpr auto MAP_LINK = "https://gdmap.xyz/graph_data.json?v=2";
static constexpr int64_t WEEK = 7 * 24 * 60 * 60; // look for a newer map once a week

// Their map is really spread out, so this shrinks it to fit our faces.
static constexpr double SHRINK = 6;

static Status s_status = Status::Nothing;
static Map s_map;

static asp::fs::Path savedFile() {
	return Mod::get()->getSaveDir() / "gdmap.txt";
}

static int faceOf(const std::string& difficulty) {
	static const std::unordered_map<std::string, int> faces = {
		{ "Auto", -1 }, { "Easy", 1 }, { "Normal", 2 }, { "Hard", 3 }, { "Harder", 4 }, { "Insane", 5 },
		{ "Hard Demon", 6 }, { "Easy Demon", 7 }, { "Medium Demon", 8 }, { "Insane Demon", 9 }, { "Extreme Demon", 10 }
	};
	auto found = faces.find(difficulty);
	return found == faces.end() ? 0 : found->second;
}

static int glowOf(const std::string& icon) {
	if (icon.find("Mythic") != icon.npos) return 4;
	if (icon.find("Legendary") != icon.npos) return 3;
	if (icon.find("Epic") != icon.npos) return 2;
	return icon.find("Feature") != icon.npos ? 1 : 0;
}

// Reads the website's map.
static std::optional<Map> readWebsite(const std::string& text) {
	auto parsed = matjson::parse(text);
	if (parsed.isErr()) return std::nullopt;
	auto json = std::move(parsed).unwrap();
	if (!json.isObject() || !json["nodes"].isArray() || !json["edges"].isArray()) return std::nullopt;

	Map map;
	std::unordered_map<std::string, int> places;
	for (auto& node : json["nodes"]) {
		if (!node.isObject()) continue;
		auto word = [&](const char* name) {
			auto result = node[name].asString().unwrapOr("");
			std::ranges::replace_if(result, [](char c) { return c == '\t' || c == '\n' || c == '\r'; }, ' ');
			return result;
		};
		gdmap::Level level;
		auto id = word("id");
		level.id = numFromString<int>(id).unwrapOr(0);
		level.x = node["x"].asDouble().unwrapOr(0) / SHRINK;
		level.y = node["y"].asDouble().unwrapOr(0) / SHRINK;
		if (level.id <= 0 || !(std::abs(level.x) < 1e6f) || !(std::abs(level.y) < 1e6f)) continue;
		level.name = word("label");
		level.creator = word("creator");
		level.face = faceOf(word("difficulty"));
		level.glow = glowOf(word("icon"));
		auto stars = word("stars"); // like "10" and then a star or a moon
		level.stars = std::clamp(std::atoi(stars.c_str()), 0, 10);
		level.moons = stars.find("\xF0\x9F\x8C\x99") != stars.npos;
		if (node["isStart"].asBool().unwrapOr(false)) map.start = map.levels.size();
		places[id] = map.levels.size();
		map.levels.push_back(std::move(level));
	}
	for (auto& edge : json["edges"]) {
		if (!edge.isObject()) continue;
		auto from = places.find(edge["source"].asString().unwrapOr(""));
		auto to = places.find(edge["target"].asString().unwrapOr(""));
		if (from != places.end() && to != places.end() && from != to) map.lines.push_back({ from->second, to->second });
	}
	if (map.levels.empty()) return std::nullopt;
	map.prepare();
	return map;
}

static void finish(std::optional<Map> map) {
	if (!map) {
		Mod::get()->setSavedValue<int64_t>("gdmap-time", 0); // so it downloads a new one next time
		s_status = Status::Failed;
		return;
	}
	s_map = std::move(*map);
	s_status = Status::Ready;
	log::info("The GD Map has {} levels and {} lines", s_map.levels.size(), s_map.lines.size());
}

// Reads the map on this computer. This is slow, so it doesn't run on the game's own thread.
static void readSaved() {
	std::thread([path = savedFile()] {
		auto text = file::readString(path);
		auto map = text.isOk() ? gdmap::unpack(text.unwrap()) : std::nullopt;
		Loader::get()->queueInMainThread([map = std::move(map)]() mutable { finish(std::move(map)); });
	}).detach();
}

static void download() {
	log::info("Downloading the GD Map");
	async::spawn(web::WebRequest().timeout(asp::Duration::fromSecs(90)).get(MAP_LINK), [](web::WebResponse response) {
		if (!response.ok()) {
			log::warn("Couldn't download the GD Map ({})", response.code());
			readSaved(); // an old one is better than nothing
			return;
		}
		std::thread([text = response.string().unwrapOr(""), path = savedFile()] {
			auto map = readWebsite(text);
			bool saved = map && file::writeStringSafe(path, gdmap::pack(*map)).isOk();
			Loader::get()->queueInMainThread([map = std::move(map), saved]() mutable {
				if (saved) Mod::get()->setSavedValue<int64_t>("gdmap-time", std::time(nullptr));
				if (map) finish(std::move(map));
				else readSaved();
			});
		}).detach();
	});
}

void gdmap::load() {
	if (s_status == Status::Working || s_status == Status::Ready) return;
	s_status = Status::Working;
	auto age = std::time(nullptr) - Mod::get()->getSavedValue<int64_t>("gdmap-time");
	bool isNew = age >= 0 && age < WEEK;
	if (isNew && file::readString(savedFile()).isOk()) readSaved();
	else download();
}

Status gdmap::status() {
	return s_status;
}

const Map& gdmap::map() {
	return s_map;
}

std::vector<int> gdmap::skips() {
	return Mod::get()->getSavedValue<std::vector<int>>("gdmap-skips");
}

void gdmap::setSkipped(int levelID, bool skipped) {
	auto all = skips();
	std::erase(all, levelID);
	if (skipped) all.push_back(levelID);
	Mod::get()->setSavedValue("gdmap-skips", all);
}

int gdmap::expFor(const Level& level) {
	return plan::expFor(level.face, level.stars);
}

int gdmap::expFor(int levelID) {
	if (s_status != Status::Ready) return 0;
	auto level = std::ranges::find(s_map.levels, levelID, &Level::id);
	return level == s_map.levels.end() ? 0 : expFor(*level);
}

// If you've opened the GD Map before, get it ready when the game starts.
// Then beating a level can say how much Map Exp you got.
$on_mod(Loaded) {
	if (file::readString(savedFile()).isOk()) gdmap::load();
}
