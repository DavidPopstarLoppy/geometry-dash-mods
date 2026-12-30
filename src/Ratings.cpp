#include "Ratings.hpp"
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <matjson/std.hpp>
#define USER_DATA_API_EVENTS
#include <hiimjasmine00.user_data_api/UserDataAPI.hpp>
#include <optional>
#include <string_view>

using namespace geode::prelude;
using ratings::Rating;

static constexpr auto LIST_LINK =
	"https://raw.githubusercontent.com/DavidPopstarLoppy/geometry-dash-mods/main/rated-unrateds/resources/ratings.json";

static std::function<void()> s_updated;

// ---------- Who can rate ----------

// The owner has a key in a file on their computer, the same one that Level Plan uses.
// This is just its fingerprint. Someone who changes this code could rate levels on their own
// computer, but it wouldn't change the list on GitHub that everyone gets.
static constexpr uint64_t KEY_FINGERPRINT = 0xd38d7783a428efc5;

static uint64_t fingerprint(std::string_view key) {
	uint64_t hash = 0xcbf29ce484222325;
	for (char letter : key) {
		hash ^= static_cast<unsigned char>(letter);
		hash *= 0x100000001b3;
	}
	return hash;
}

bool ratings::canRate() {
	static bool isOwner = [] {
		auto key = file::readString(dirs::getModConfigDir() / "davidpopstarloppy.level-plan" / "owner-key.txt");
		return key.isOk() && fingerprint(utils::string::trim(key.unwrap())) == KEY_FINGERPRINT;
	}();
	return isOwner;
}

// ---------- The list ----------

struct SharedList {
	int64_t number = 0; // the highest number is the newest list
	std::vector<Rating> levels;
};

static std::optional<std::vector<Rating>> readLevels(const matjson::Value& levels) {
	if (!levels.isArray()) return std::nullopt;
	std::vector<Rating> list;
	for (auto& item : levels) {
		Rating rating;
		rating.id = item["id"].asInt().unwrapOr(0);
		rating.name = item["name"].asString().unwrapOr("Unknown");
		rating.creator = item["creator"].asString().unwrapOr("");
		rating.difficulty = item["difficulty"].asInt().unwrapOr(-1);
		rating.sparks = item["sparks"].asInt().unwrapOr(0);
		rating.platformer = item["platformer"].asBool().unwrapOr(false);
		rating.glow = item["glow"].asInt().unwrapOr(0); // lists from before v1.1.0 don't have this
		if (rating.glow < 0 || rating.glow >= static_cast<int>(ratings::GLOWS.size())) rating.glow = 0;
		// These are for faces from other mods (v1.2.0).
		rating.more = item["more"].asInt().unwrapOr(0);
		rating.between = item["between"].asInt().unwrapOr(0);
		bool good = rating.id > 0 && rating.sparks > 0 && rating.sparks <= 100 && rating.difficulty >= 0
			&& rating.difficulty < static_cast<int>(ratings::DIFFICULTIES.size());
		if (!good) return std::nullopt;
		list.push_back(rating);
	}
	return list;
}

static std::optional<SharedList> readShared(const std::string& text) {
	auto parsed = matjson::parse(text);
	if (parsed.isErr()) return std::nullopt;
	auto json = std::move(parsed).unwrap();
	if (!json.isObject()) return std::nullopt;
	auto levels = readLevels(json["levels"]);
	auto number = json["list"].asInt().unwrapOr(0);
	if (!levels || number <= 0) return std::nullopt;
	return SharedList { number, std::move(*levels) };
}

static auto downloadedFile() {
	return Mod::get()->getSaveDir() / "newest-ratings.json";
}

// One copy comes with the mod, and one might have been downloaded.
static SharedList newestShared() {
	SharedList best;
	for (auto& path : { Mod::get()->getResourcesDir() / "ratings.json", downloadedFile() }) {
		auto text = file::readString(path);
		auto list = text.isOk() ? readShared(text.unwrap()) : std::nullopt;
		if (list && list->number > best.number) best = std::move(*list);
	}
	return best;
}

static SharedList& list() {
	static SharedList current = [] {
		if (ratings::canRate() && Mod::get()->hasSavedValue("ratings")) {
			auto mine = readLevels(Mod::get()->getSavedValue<matjson::Value>("ratings"));
			if (mine) return SharedList { 0, std::move(*mine) };
			log::warn("Your saved ratings have something wrong with them, so this uses the shared ones");
		}
		return newestShared();
	}();
	return current;
}

static void save() {
	auto levels = matjson::Value::array();
	for (auto& rating : list().levels) {
		levels.push(matjson::makeObject({
			{ "id", rating.id }, { "name", rating.name }, { "creator", rating.creator },
			{ "difficulty", rating.difficulty }, { "sparks", rating.sparks }, { "platformer", rating.platformer },
			{ "glow", rating.glow },
			{ "more", rating.more }, { "between", rating.between }
		}));
	}
	Mod::get()->setSavedValue("ratings", levels);
	// Write it down now, so it can be shared while the game is still open.
	if (Mod::get()->saveData().isErr()) log::warn("Couldn't save your ratings");
	ratings::tellOthers();
}

const std::vector<Rating>& ratings::all() {
	return list().levels;
}

const Rating* ratings::find(int levelID) {
	for (auto& rating : all()) if (rating.id == levelID) return &rating;
	return nullptr;
}

void ratings::rate(GJGameLevel* level, const Look& look, int sparks) {
	if (!canRate() || !level) return;
	Rating rating { look };
	rating.id = level->m_levelID.value();
	rating.name = level->m_levelName;
	rating.creator = level->m_creatorName;
	rating.sparks = sparks;
	rating.platformer = level->isPlatformer();
	auto& levels = list().levels;
	auto old = std::ranges::find(levels, rating.id, &Rating::id);
	if (old != levels.end()) *old = rating;
	else levels.push_back(rating);
	save();
}

void ratings::unrate(int levelID) {
	if (!canRate()) return;
	std::erase_if(list().levels, [&](auto& rating) { return rating.id == levelID; });
	save();
}

// ---------- Sparks and Bolts ----------

bool ratings::isBeaten(int levelID) {
	if (GameStatsManager::get()->hasCompletedOnlineLevel(levelID)) return true;
	auto saved = GameLevelManager::get()->getSavedLevel(levelID);
	return saved && saved->m_normalPercent.value() >= 100;
}

int ratings::total(bool bolts) {
	int sum = 0;
	for (auto& rating : all()) {
		if (rating.platformer == bolts && isBeaten(rating.id)) sum += rating.sparks;
	}
	return sum;
}

void ratings::tellOthers() {
	// Level ID -> difficulty, Sparks, if it's a platformer, and the in between demon.
	auto levels = matjson::Value::object();
	for (auto& rating : all()) {
		auto info = matjson::Value::array();
		for (int number : { rating.difficulty, rating.sparks, rating.platformer ? 1 : 0, rating.between }) info.push(number);
		levels.set(fmt::to_string(rating.id), info);
	}
	auto mod = Mod::get();
	mod->setSavedValue("rated-levels", levels);
	// This goes up every time, so the other mods know when to read the list again.
	mod->setSavedValue("rated-number", mod->getSavedValue<int>("rated-number") + 1);
	int sparks = total(false);
	int bolts = total(true);
	mod->setSavedValue("sparks-total", sparks);
	mod->setSavedValue("bolts-total", bolts);

	// Only send them when they changed.
	static std::pair<int, int> sent { 0, 0 };
	if (sent == std::pair(sparks, bolts) || !mod->getSettingValue<bool>("share-totals")) return;
	if (!Loader::get()->isModLoaded("hiimjasmine00.user_data_api") || GJAccountManager::get()->m_accountID <= 0) return;
	sent = { sparks, bolts };
	user_data::upload(matjson::makeObject({ { "sparks", sparks }, { "bolts", bolts } }));
}

std::string ratings::text(int amount, bool bolts) {
	return fmt::format("{} {}{}", amount, bolts ? "Bolt" : "Spark", amount == 1 ? "" : "s");
}

CCSprite* ratings::icon(bool bolts, float size) {
	auto sprite = CCSprite::create(bolts ? "bolt.png"_spr : "spark.png"_spr);
	sprite->setScale(size / sprite->getContentSize().height);
	return sprite;
}

CCNode* ratings::count(int amount, bool bolts, float size) {
	auto box = CCNode::create();
	auto number = CCLabelBMFont::create(fmt::to_string(amount).c_str(), "bigFont.fnt");
	number->setScale(size / 30);
	auto picture = icon(bolts, size * 1.15f);
	float numberWidth = number->getScaledContentSize().width;
	float pictureWidth = picture->getScaledContentSize().width;
	float left = -(numberWidth + pictureWidth + 1) / 2;
	number->setPosition({ left + numberWidth / 2, 0 });
	picture->setPosition({ left + numberWidth + 1 + pictureWidth / 2, 0 });
	box->addChild(number);
	box->addChild(picture);
	return box;
}

// ---------- Getting new ratings ----------

void ratings::whenUpdated(std::function<void()> callback) {
	s_updated = std::move(callback);
}

void ratings::download() {
	if (canRate()) return; // the owner already has the newest ones
	async::spawn(web::WebRequest().timeout(asp::Duration::fromSecs(20)).get(LIST_LINK), [](web::WebResponse response) {
		if (!response.ok()) {
			log::warn("Couldn't download the newest ratings ({})", response.code());
			return;
		}
		auto text = response.string().unwrapOr("");
		auto newest = readShared(text);
		if (!newest) {
			log::warn("The downloaded ratings have something wrong with them");
			return;
		}
		if (newest->number <= list().number) return;
		log::info("Got ratings number {}, with {} levels", newest->number, newest->levels.size());
		if (file::writeStringSafe(downloadedFile(), text).isErr()) log::warn("Couldn't save the newest ratings");
		list() = std::move(*newest);
		tellOthers();
		if (s_updated) s_updated();
	});
}

$on_mod(Loaded) {
	ratings::download();
}
