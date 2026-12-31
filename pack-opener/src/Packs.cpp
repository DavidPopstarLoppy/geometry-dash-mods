#include "Packs.hpp"
#include <matjson/std.hpp>
#include <random>

using namespace geode::prelude;
using packs::Item;
using enum packs::Rarity;

static constexpr std::array DIFFICULTIES = {
	Item { "Easy", 2000, Common, "difficulty_01_btn_001.png" },
	Item { "Normal", 2000, Common, "difficulty_02_btn_001.png" },
	Item { "Hard", 1300, Rare, "difficulty_03_btn_001.png" },
	Item { "Harder", 1300, Rare, "difficulty_04_btn_001.png" },
	Item { "Insane", 1300, Rare, "difficulty_05_btn_001.png" },
	Item { "Easy Demon", 700, Epic, "difficulty_07_btn_001.png" },
	Item { "Medium Demon", 600, Epic, "difficulty_08_btn_001.png" },
	Item { "Hard Demon", 400, Legendary, "difficulty_06_btn_001.png" },
	Item { "Insane Demon", 200, Mythic, "difficulty_09_btn_001.png" },
	Item { "Extreme Demon", 100, Mythic, "difficulty_10_btn_001.png" },
	Item { "Auto", 65, Mythic, "difficulty_auto_btn_001.png" },
	Item { "N/A", 35, Secret, "difficulty_00_btn_001.png" }
};

static constexpr std::array ORBS = {
	Item { "Yellow Orb", 2300, Common, "ring_01_001.png" },
	Item { "Purple Orb", 2300, Common, "ring_03_001.png" },
	Item { "Red Orb", 1400, Rare, "ring_02_001.png" },
	Item { "Blue Orb", 1400, Rare, "gravring_01_001.png" },
	Item { "Green Orb", 700, Epic, "gravJumpRing_01_001.png" },
	Item { "Black Orb", 700, Epic, "dropRing_01_001.png" },
	Item { "Spider Orb", 400, Legendary, "spiderRing_001.png" },
	Item { "Dash Orb", 300, Legendary, "dashRing_01_001.png" },
	Item { "Pink Dash Orb", 300, Legendary, "dashRing_02_001.png" },
	Item { "Toggle Orb", 160, Mythic, "ring_custom_01_001.png", "ring_custom_01_color_001.png" },
	Item { "Teleport Orb", 40, Secret, "teleportRing_001.png", "teleportRing_color_001.png" }
};

static constexpr std::array GAMEMODES = {
	Item { "Cube", 2700, Common, nullptr, nullptr, IconType::Cube },
	Item { "Ship", 2700, Common, nullptr, nullptr, IconType::Ship },
	Item { "Ball", 1400, Rare, nullptr, nullptr, IconType::Ball },
	Item { "UFO", 1400, Rare, nullptr, nullptr, IconType::Ufo },
	Item { "Wave", 600, Epic, nullptr, nullptr, IconType::Wave },
	Item { "Robot", 600, Epic, nullptr, nullptr, IconType::Robot },
	Item { "Spider", 400, Legendary, nullptr, nullptr, IconType::Spider },
	Item { "Swing", 160, Mythic, nullptr, nullptr, IconType::Swing },
	Item { "Jetpack", 40, Secret, nullptr, nullptr, IconType::Jetpack }
};

// If the chances don't add up to exactly 100%, the mod won't build.
static constexpr int totalChance(std::span<const Item> items) {
	int total = 0;
	for (auto& item : items) total += item.chance;
	return total;
}
static_assert(totalChance(DIFFICULTIES) == 10000);
static_assert(totalChance(ORBS) == 10000);
static_assert(totalChance(GAMEMODES) == 10000);

const std::array<packs::Pack, 3>& packs::all() {
	static const std::array<Pack, 3> list = {{
		{ "Difficulty Pack", "difficulty-pack", DIFFICULTIES, 4 },
		{ "Orb Pack", "orb-pack", ORBS, 0 },
		{ "Gamemode Pack", "gamemode-pack", GAMEMODES, 0 }
	}};
	return list;
}

const char* packs::rarityName(Rarity rarity) {
	switch (rarity) {
		case Common: return "Common (C)";
		case Rare: return "Rare (R)";
		case Epic: return "Epic (E)";
		case Legendary: return "Legendary (L)";
		case Mythic: return "Mythic (M)";
		default: return "Secret (S)";
	}
}

ccColor3B packs::rarityColor(Rarity rarity) {
	switch (rarity) {
		case Common: return { 170, 180, 190 };
		case Rare: return { 70, 150, 255 };
		case Epic: return { 185, 80, 255 };
		case Legendary: return { 255, 175, 40 };
		case Mythic: return { 255, 60, 90 };
		default: return { 60, 255, 190 };
	}
}

double packs::score() {
	return Mod::get()->getSavedValue<double>("score");
}

void packs::addScore(double amount) {
	// Tidy to 3 decimals, so tiny maths errors can't build up.
	Mod::get()->setSavedValue("score", std::round((score() + amount) * 1000) / 1000);
}

bool packs::newsOn() {
	return Mod::get()->getSavedValue<bool>("notifications", true);
}

void packs::setNews(bool on) {
	Mod::get()->setSavedValue("notifications", on);
}

bool packs::canOpen(int count) {
	return score() >= PACK_PRICE * count;
}

int packs::toCode(Thing thing) {
	return thing.kind * 1000 + thing.pack * 100 + thing.item + 1;
}

std::optional<packs::Thing> packs::fromCode(int code) {
	code--;
	if (code < 0) return std::nullopt;
	Thing thing { code % 1000 / 100, code % 100, code / 1000 };
	if (thing.kind >= KIND_COUNT) return std::nullopt;
	if (thing.pack >= static_cast<int>(all().size())) return std::nullopt;
	if (thing.item >= static_cast<int>(all()[thing.pack].items.size())) return std::nullopt;
	return thing;
}

const Item& packs::get(Thing thing) {
	return all()[thing.pack].items[thing.item];
}

const char* packs::kindName(int kind) {
	switch (kind) {
		case Shiny: return "Shiny";
		case Diamond: return "Diamond";
		case Master: return "Master";
		case Overlord: return "Overlord";
		case Celestial: return "Celestial";
		case Vanguard: return "Vanguard";
		default: return "Normal";
	}
}

std::string packs::kindPrefix(int kind) {
	return kind == Normal ? "" : fmt::format("{} ", kindName(kind));
}

std::string packs::name(Thing thing) {
	return fmt::format("{}{}", kindPrefix(thing.kind), get(thing).name);
}

// Shiny used to be called Compressed, and Diamond was Ultra Compressed.
// Saves still use the old names, so don't change these or everyone loses their things!
static const char* savedPrefix(int kind) {
	switch (kind) {
		case packs::Shiny: return "Compressed ";
		case packs::Diamond: return "Ultra Compressed ";
		case packs::Master: return "Master ";
		case packs::Overlord: return "Overlord ";
		case packs::Celestial: return "Celestial ";
		case packs::Vanguard: return "Vanguard ";
		default: return "";
	}
}

static std::string ownedKey(packs::Thing thing) {
	return fmt::format("{}{}: {}", savedPrefix(thing.kind), packs::all()[thing.pack].name, packs::get(thing).name);
}

int packs::owned(Thing thing) {
	return Mod::get()->getSavedValue<int>(ownedKey(thing));
}

bool packs::found(Thing thing) {
	return owned(thing) > 0 || Mod::get()->getSavedValue<bool>("found " + ownedKey(thing));
}

void packs::give(Thing thing, int amount) {
	Mod::get()->setSavedValue("found " + ownedKey(thing), true);
	Mod::get()->setSavedValue(ownedKey(thing), packs::owned(thing) + amount);
}

double packs::sellPrice(Thing thing) {
	// TRY THIS: change how much things sell for!
	double price = 0;
	switch (get(thing).rarity) {
		case Common: price = 10; break;
		case Rare: price = 25; break;
		case Epic: price = 50; break;
		case Legendary: price = 100; break;
		case Mythic: price = 175; break;
		case Secret: price = 300; break;
	}
	return price * std::pow(FUSE_TIMES, thing.kind) * (thing.kind >= Master ? MASTER_PRICE : 1);
}

double packs::damage(Thing thing) {
	// TRY THIS: change how strong things are in battle!
	double damage = 0;
	switch (get(thing).rarity) {
		case Common: damage = 1; break;
		case Rare: damage = 3; break;
		case Epic: damage = 5; break;
		case Legendary: damage = 8; break;
		case Mythic: damage = 15; break;
		case Secret: damage = 25; break;
	}
	return damage * std::pow(FUSE_TIMES, thing.kind);
}

bool packs::sell(Thing thing, int amount) {
	if (amount < 1 || owned(thing) < amount) return false;
	give(thing, -amount);
	addScore(sellPrice(thing) * amount);
	return true;
}

int packs::mostFuses(Thing thing) {
	return thing.kind < BEST_KIND ? owned(thing) / FUSE_COUNT : 0;
}

std::optional<packs::Thing> packs::fuse(Thing thing, int times) {
	if (times < 1 || times > mostFuses(thing)) return std::nullopt;
	Thing result { thing.pack, thing.item, thing.kind + 1 };
	give(thing, -FUSE_COUNT * times);
	give(result, times);
	return result;
}

std::optional<packs::Opened> packs::open(int pack) {
	if (!canOpen()) return std::nullopt;
	static std::mt19937 random(std::random_device {}());
	int roll = std::uniform_int_distribution(0, 9999)(random);

	// Walk along the items until the roll runs out.
	auto items = all()[pack].items;
	int chosen = 0;
	while (roll >= items[chosen].chance) roll -= items[chosen++].chance;

	addScore(-PACK_PRICE);
	Thing thing { pack, chosen };
	bool isNew = !found(thing);
	give(thing, 1);
	return Opened { chosen, isNew };
}

double packs::worth(int levelID) {
	auto mod = Loader::get()->getLoadedMod("davidpopstarloppy.deserved-stars");
	if (!mod) return 0;
	auto key = fmt::to_string(levelID);

	auto earned = mod->getSavedValue<std::map<std::string, double>>("earned");
	auto found = earned.find(key);
	if (found == earned.end()) return 0; // autos and unrated levels aren't in the list

	// If the list only has part of the level's stars, work out the full amount.
	auto progress = mod->getSavedValue<std::map<std::string, int>>("progress");
	auto percent = progress.find(key);
	if (percent != progress.end() && percent->second > 0 && percent->second < 100) {
		return found->second * 100 / percent->second;
	}
	return found->second;
}

std::string packs::text(double amount) {
	auto result = fmt::format("{:.2f}", amount);
	while (result.back() == '0') result.pop_back();
	if (result.back() == '.') result.pop_back();
	return result;
}

// Your own icon for a gamemode, in your own colours.
static SimplePlayer* gamemodeIcon(IconType type) {
	auto manager = GameManager::get();
	auto icon = SimplePlayer::create(0);
	icon->updatePlayerFrame(manager->activeIconForType(type), type);
	icon->setColor(manager->colorForIdx(manager->getPlayerColor()));
	icon->setSecondColor(manager->colorForIdx(manager->getPlayerColor2()));
	if (manager->getPlayerGlow()) icon->setGlowOutline(manager->colorForIdx(manager->getPlayerGlowColor()));
	else icon->disableGlowOutline();
	return icon;
}

// These shapes are drawn 100 big and then shrunk, so the edges stay smooth.
static void drawShape(CCDrawNode* node, std::vector<CCPoint> points, ccColor3B color) {
	auto fill = ccc4FFromccc3B(color);
	node->drawPolygon(points.data(), points.size(), fill, 0, fill);
}

// A little white star with 4 points that twinkles.
static CCNode* sparkle(float size, float wait) {
	auto star = CCDrawNode::create();
	drawShape(star, { { 50, 0 }, { 0, 11 }, { -50, 0 }, { 0, -11 } }, { 255, 255, 255 });
	drawShape(star, { { 11, 0 }, { 0, 50 }, { -11, 0 }, { 0, -50 } }, { 255, 255, 255 });
	float scale = size / 100;
	star->setScale(scale);
	star->runAction(CCRepeatForever::create(CCSequence::create(
		CCDelayTime::create(wait),
		CCEaseSineInOut::create(CCScaleTo::create(.35f, scale * .15f)),
		CCEaseSineInOut::create(CCScaleTo::create(.35f, scale)),
		CCDelayTime::create(1.2f - wait),
		nullptr
	)));
	return star;
}

// A cut diamond, with a different blue on each side.
static CCNode* diamondShape(float size) {
	auto gem = CCDrawNode::create();
	drawShape(gem, { { 50, -5 }, { 105, 66 }, { 80, 101 }, { 20, 101 }, { -5, 66 } }, { 225, 250, 255 }); // edge
	drawShape(gem, { { 50, 1 }, { 32, 65 }, { 1, 65 } }, { 70, 175, 235 });
	drawShape(gem, { { 50, 1 }, { 68, 65 }, { 32, 65 } }, { 40, 130, 205 });
	drawShape(gem, { { 50, 1 }, { 99, 65 }, { 68, 65 } }, { 25, 95, 170 });
	drawShape(gem, { { 1, 67 }, { 32, 67 }, { 22, 97 } }, { 150, 225, 255 });
	drawShape(gem, { { 32, 67 }, { 50, 97 }, { 22, 97 } }, { 100, 200, 250 });
	drawShape(gem, { { 32, 67 }, { 68, 67 }, { 50, 97 } }, { 60, 160, 225 });
	drawShape(gem, { { 68, 67 }, { 78, 97 }, { 50, 97 } }, { 100, 200, 250 });
	drawShape(gem, { { 68, 67 }, { 99, 67 }, { 78, 97 } }, { 45, 135, 205 });
	gem->setScale(size / 100);
	return gem;
}

// A gold crown for the top of Overlord.
static CCNode* crownShape(float size) {
	auto crown = CCDrawNode::create();
	for (bool edge : { true, false }) {
		float more = edge ? 4 : 0; // the dark edge is a bit bigger
		ccColor3B color = edge ? ccColor3B { 70, 30, 0 } : ccColor3B { 255, 205, 50 };
		drawShape(crown, { { 20 - more, 82 - more }, { 80 + more, 82 - more }, { 80 + more, 92 + more }, { 20 - more, 92 + more } }, color);
		drawShape(crown, { { 20 - more, 90 }, { 42 + more, 90 }, { 18 - more, 109 + more } }, color);
		drawShape(crown, { { 34 - more, 90 }, { 66 + more, 90 }, { 50, 113 + more } }, color);
		drawShape(crown, { { 58 - more, 90 }, { 80 + more, 90 }, { 82 + more, 109 + more } }, color);
	}
	crown->setScale(size / 100);
	return crown;
}

// Rays of light that slowly spin behind Celestial.
static CCNode* raysShape(float size) {
	auto rays = CCDrawNode::create();
	for (int i = 0; i < 12; i++) {
		float angle = i * M_PI / 6;
		float length = i % 2 ? 62 : 74;
		drawShape(rays, {
			ccp(std::cos(angle - .2f), std::sin(angle - .2f)) * 40,
			ccp(std::cos(angle), std::sin(angle)) * length,
			ccp(std::cos(angle + .2f), std::sin(angle + .2f)) * 40
		}, i % 2 ? ccColor3B { 150, 215, 255 } : ccColor3B { 255, 240, 170 });
	}
	rays->setScale(size / 100);
	rays->setPosition({ size / 2, size / 2 });
	rays->runAction(CCRepeatForever::create(CCRotateBy::create(12, 360)));
	return rays;
}

// Gold wings that stick out behind Vanguard.
static CCNode* wingsShape(float size) {
	auto wings = CCDrawNode::create();
	for (bool right : { false, true }) {
		for (int i = 0; i < 3; i++) {
			float y = 24.f + i * 18;
			auto x = [&](float from) { return right ? 100 - from : from; };
			drawShape(wings, { { x(8), y }, { x(8), y + 20 }, { x(-10.f - i * 4), y + 32 } },
				i % 2 ? ccColor3B { 255, 235, 150 } : ccColor3B { 255, 200, 60 });
		}
	}
	wings->setScale(size / 100);
	return wings;
}

// Slowly goes through every colour of the rainbow.
static CCAction* rainbow() {
	auto colors = CCArray::create();
	for (auto color : { ccColor3B { 255, 70, 70 }, { 255, 170, 40 }, { 255, 240, 70 }, { 80, 240, 110 }, { 70, 190, 255 }, { 200, 100, 255 } }) {
		colors->addObject(CCTintTo::create(.6f, color.r, color.g, color.b));
	}
	return CCRepeatForever::create(CCSequence::create(colors));
}

struct TileColors {
	ccColor3B edge;
	ccColor3B middle;
};

static TileColors tileColors(int kind) {
	switch (kind) {
		case packs::Master: return { { 135, 60, 215 }, { 45, 12, 80 } };
		case packs::Overlord: return { { 230, 35, 45 }, { 60, 5, 12 } };
		case packs::Celestial: return { { 170, 225, 255 }, { 16, 24, 85 } };
		case packs::Vanguard: return { { 255, 70, 70 }, { 25, 25, 35 } };
		default: return { { 255, 200, 40 }, { 60, 45, 20 } };
	}
}

CCNode* packs::itemIcon(Thing thing, float size) {
	auto& chosen = get(thing);
	if (thing.kind != Normal) {
		// Shiny is on a gold tile with sparkles, Diamond is on a diamond,
		// and Master is on a dark purple tile. Overlord is dark red with a crown, Celestial is dark blue
		// with spinning rays and sparkles, and Vanguard has a rainbow edge, wings and sparkles.
		auto box = CCNode::create();
		box->setContentSize({ size, size });
		box->setAnchorPoint({ .5f, .5f });
		bool isDiamond = thing.kind == Diamond;
		if (thing.kind == Celestial) box->addChild(raysShape(size));
		if (thing.kind == Vanguard) box->addChild(wingsShape(size));
		auto colors = tileColors(thing.kind);
		if (isDiamond) box->addChild(diamondShape(size));
		else for (bool edge : { true, false }) {
			auto tile = CCScale9Sprite::create("square02b_001.png");
			float width = edge ? size * 1.04f : size * .92f;
			tile->setContentSize({ width / .4f, width / .4f });
			tile->setScale(.4f);
			tile->setPosition({ size / 2, size / 2 });
			tile->setColor(edge ? colors.edge : colors.middle);
			if (edge && thing.kind == Vanguard) tile->runAction(rainbow());
			box->addChild(tile);
		}
		auto icon = itemIcon({ thing.pack, thing.item }, size * (isDiamond ? .56f : .74f));
		icon->setPosition({ size / 2, size * (isDiamond ? .6f : .5f) });
		box->addChild(icon);
		if (thing.kind == Overlord) box->addChild(crownShape(size));
		if (thing.kind == Shiny || thing.kind == Celestial || thing.kind == Vanguard) {
			struct Spot { float x, y, size, wait; };
			for (auto spot : { Spot { .86f, .84f, .42f, 0 }, Spot { .13f, .7f, .26f, .4f }, Spot { .78f, .14f, .3f, .8f } }) {
				auto star = sparkle(size * spot.size, spot.wait);
				star->setPosition({ size * spot.x, size * spot.y });
				box->addChild(star);
			}
		}
		return box;
	}

	auto box = CCNode::create();
	box->setContentSize({ size, size });
	box->setAnchorPoint({ .5f, .5f });

	if (!chosen.picture) {
		auto icon = gamemodeIcon(chosen.gamemode);
		icon->setScale(size / 34);
		icon->setPosition({ size / 2, size / 2 });
		box->addChild(icon);
		return box;
	}

	auto picture = CCSprite::createWithSpriteFrameName(chosen.picture);
	auto pictureSize = picture->getContentSize();
	float scale = size / std::max(pictureSize.width, pictureSize.height);
	picture->setScale(scale);
	picture->setPosition({ size / 2, size / 2 });
	box->addChild(picture);

	if (chosen.middle) {
		auto middle = CCSprite::createWithSpriteFrameName(chosen.middle);
		middle->setScale(scale);
		middle->setPosition({ size / 2, size / 2 });
		middle->setColor(chosen.rarity == Secret ? ccColor3B { 255, 80, 220 } : ccColor3B { 255, 220, 80 });
		box->addChild(middle, -1);
	}
	return box;
}

CCNode* packs::packPicture(int pack, float height) {
	auto& chosen = all()[pack];
	auto picture = CCSprite::create(Mod::get()->expandSpriteName(fmt::format("{}.png", chosen.picture)).data());
	auto size = picture->getContentSize();
	auto icon = itemIcon({ pack, chosen.cover }, size.width * .4f);
	icon->setPosition(size / 2);
	picture->addChild(icon);
	picture->setScale(height / size.height);
	return picture;
}