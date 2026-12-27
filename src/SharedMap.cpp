#include "SharedMap.hpp"
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

static constexpr auto MAP_LINK =
	"https://raw.githubusercontent.com/DavidPopstarLoppy/geometry-dash-mods/main/level-plan/resources/plan.json";

static bool s_updated = false;

static int64_t numberOf(const matjson::Value& map) {
	return map["map"].asInt().unwrapOr(0);
}

static asp::fs::Path downloadedFile() {
	return Mod::get()->getSaveDir() / "newest-map.json";
}

std::optional<matjson::Value> sharedmap::check(const std::string& text) {
	auto parsed = matjson::parse(text);
	if (parsed.isErr()) return std::nullopt;
	auto map = std::move(parsed).unwrap();
	if (!map.isObject() || numberOf(map) <= 0) return std::nullopt;

	int levels = 0;
	for (auto path : { "path-0", "path-1", "path-2" }) {
		if (!map[path].isArray()) return std::nullopt;
		for (auto& level : map[path]) {
			if (!level.isObject() || level["id"].asInt().unwrapOr(0) <= 0) return std::nullopt;
			levels++;
		}
	}
	// The General map. This mod doesn't show it since v2.14.0, but older versions do.
	if (map.contains("path-3")) {
		if (!map["path-3"].isArray()) return std::nullopt;
		for (auto& level : map["path-3"]) {
			if (!level.isObject() || level["id"].asInt().unwrapOr(0) <= 0) return std::nullopt;
			levels++;
		}
	}
	if (levels == 0) return std::nullopt;
	return map;
}

matjson::Value sharedmap::newest() {
	matjson::Value best;
	int64_t bestNumber = 0;
	for (auto& path : { Mod::get()->getResourcesDir() / "plan.json", downloadedFile() }) {
		auto text = file::readString(path);
		auto map = text.isOk() ? check(text.unwrap()) : std::nullopt;
		if (!map || numberOf(*map) <= bestNumber) continue;
		bestNumber = numberOf(*map);
		best = std::move(*map);
	}
	return best;
}

bool sharedmap::takeUpdate() {
	return std::exchange(s_updated, false);
}

// Get the newest map when the game opens. Without internet, the last one still works.
$on_mod(Loaded) {
	async::spawn(web::WebRequest().timeout(asp::Duration::fromSecs(20)).get(MAP_LINK), [](web::WebResponse response) {
		if (!response.ok()) {
			log::warn("Couldn't download the newest map ({})", response.code());
			return;
		}
		auto text = response.string().unwrapOr("");
		auto map = sharedmap::check(text);
		if (!map) {
			log::warn("The downloaded map has something wrong with it");
			return;
		}
		auto had = numberOf(sharedmap::newest());
		log::info("The newest map is number {}, this computer had number {}", numberOf(*map), had);
		if (numberOf(*map) <= had) return;
		if (file::writeStringSafe(downloadedFile(), text).isErr()) {
			log::warn("Couldn't save the newest map");
			return;
		}
		s_updated = true;
	});
}
