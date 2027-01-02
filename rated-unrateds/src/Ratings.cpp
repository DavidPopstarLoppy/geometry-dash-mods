#include "Ratings.hpp"
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>
#include <matjson/std.hpp>
#define USER_DATA_API_EVENTS
#include <hiimjasmine00.user_data_api/UserDataAPI.hpp>
#include <ctime>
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
		rating.layout = item["layout"].asBool().unwrapOr(false); // since v1.5.0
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
			{ "more", rating.more }, { "between", rating.between },
			{ "layout", rating.layout }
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

// ---------- Levels that the game rated ----------

bool ratings::takeOff(const std::vector<int>& levelIDs) {
	std::vector<std::string> names;
	std::erase_if(list().levels, [&](auto& rating) {
		if (std::ranges::find(levelIDs, rating.id) == levelIDs.end()) return false;
		names.push_back(rating.name);
		return true;
	});
	if (names.empty()) return false;
	log::info("The game rated these, so they're off the list: {}", fmt::join(names, ", "));
	if (!canRate()) {
		tellOthers(); // everyone else gets the new list from GitHub soon
		return true;
	}
	save();
	auto words = names.size() == 1 ? fmt::format("{} got rated, so it's off your list!", names[0])
		: fmt::format("{} levels got rated, so they're off your list!", names.size());
	Notification::create(words, NotificationIcon::Success, 3.f)->show();
	return true;
}

// The levels in the server's answer that have stars (or moons). They look like
// "1:level ID:2:name:18:stars|1:level ID:..." and then a # with other things after it.
static std::vector<int> ratedIn(const std::string& answer) {
	std::vector<int> ids;
	for (auto& level : utils::string::split(answer.substr(0, answer.find('#')), "|")) {
		auto parts = utils::string::split(level, ":");
		int id = 0, stars = 0;
		for (size_t i = 0; i + 1 < parts.size(); i += 2) {
			if (parts[i] == "1") id = numFromString<int>(parts[i + 1]).unwrapOr(0);
			if (parts[i] == "18") stars = numFromString<int>(parts[i + 1]).unwrapOr(0);
		}
		if (id > 0 && stars > 0) ids.push_back(id);
	}
	return ids;
}

// Asks about 50 levels, and then the next 50.
static void askAbout(std::vector<int> ids) {
	if (ids.empty()) return;
	size_t amount = std::min<size_t>(ids.size(), 50);
	std::vector<int> some(ids.begin(), ids.begin() + amount);
	ids.erase(ids.begin(), ids.begin() + amount);
	// This is how the game gets the levels in a level list.
	auto request = web::WebRequest().timeout(asp::Duration::fromSecs(20)).userAgent("")
		.bodyString(fmt::format("secret=Wmfd2893gb7&type=26&str={}", fmt::join(some, ",")))
		.header("Content-Type", "application/x-www-form-urlencoded");
	async::spawn(request.post("https://www.boomlings.com/database/getGJLevels21.php"), [ids = std::move(ids)](web::WebResponse response) {
		if (!response.ok()) {
			log::warn("Couldn't check if any levels got rated ({})", response.code());
			return;
		}
		if (ratings::takeOff(ratedIn(response.string().unwrapOr(""))) && s_updated) s_updated();
		askAbout(ids);
	});
}

void ratings::checkForRated() {
	static std::time_t last = 0;
	auto now = std::time(nullptr);
	if (!canRate() || now - last < CHECK_SECONDS) return;
	last = now;
	std::vector<int> ids;
	for (auto& rating : all()) ids.push_back(rating.id);
	askAbout(std::move(ids));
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

// ---------- Gold ----------

// The same amounts as the game's mana orbs, from 0 stars to 10 stars.
// TRY THIS: change how much Gold the levels give!
static constexpr std::array<int, 11> GOLD = { 0, 0, 50, 75, 125, 175, 225, 275, 350, 425, 500 };

// How much gold you get for reaching a percent.
static int goldAt(const Rating& rating, int percent) {
	int all = ratings::goldWorth(rating);
	if (percent >= 100) return all;
	// Platformers don't have a percent, so it's only for beating them.
	if (rating.platformer) return 0;
	// 80% of the gold comes on the way, and the last 20% is for beating it.
	return all * std::max(percent, 0) * 4 / 500;
}

// Your best percent, the last time we looked. This remembers it even if you delete the level.
static int rememberedPercent(int levelID) {
	auto saved = Mod::get()->getSavedValue<matjson::Value>("gold-percent");
	if (!saved.isObject()) return 0;
	return std::as_const(saved)[fmt::to_string(levelID)].asInt().unwrapOr(0);
}

static int bestPercent(int levelID) {
	int best = rememberedPercent(levelID);
	if (ratings::isBeaten(levelID)) return 100;
	auto level = GameLevelManager::get()->getSavedLevel(levelID);
	return level ? std::max(best, level->m_normalPercent.value()) : best;
}

int ratings::goldWorth(const Rating& rating) {
	if (rating.difficulty <= 0) return 0; // autos
	// Demons count as 10 stars. Other levels have as many stars as they have Sparks.
	int stars = rating.difficulty >= FIRST_DEMON ? 10 : std::clamp(rating.sparks, 0, 10);
	return GOLD[stars];
}

int ratings::goldFrom(const Rating& rating) {
	return goldAt(rating, bestPercent(rating.id));
}

// Saves your best percent for a level, and says how much gold that's worth more than before.
static int remember(const Rating& rating) {
	int before = rememberedPercent(rating.id);
	int now = bestPercent(rating.id);
	if (now <= before) return 0;
	auto saved = Mod::get()->getSavedValue<matjson::Value>("gold-percent");
	if (!saved.isObject()) saved = matjson::Value::object();
	saved.set(fmt::to_string(rating.id), now);
	Mod::get()->setSavedValue("gold-percent", saved);
	return goldAt(rating, now) - goldAt(rating, before);
}

int ratings::totalGold() {
	int sum = 0;
	for (auto& rating : all()) sum += goldFrom(rating);
	return sum;
}

int ratings::collectGold(const Rating& rating) {
	auto mod = Mod::get();
	// "gold-ever" is all the Gold you ever got. Pack Opener reads it, and it never goes down.
	if (!mod->hasSavedValue("gold-ever")) {
		for (auto& other : all()) remember(other);
		mod->setSavedValue("gold-ever", totalGold());
	}
	int gold = remember(rating);
	if (gold > 0) mod->setSavedValue("gold-ever", mod->getSavedValue<int>("gold-ever") + gold);
	return gold;
}

CCSprite* ratings::goldIcon(float size) {
	auto sprite = CCSprite::create("gold.png"_spr);
	sprite->setScale(size / sprite->getContentSize().height);
	return sprite;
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
	for (auto& rating : all()) collectGold(rating);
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
