#include "Popups.hpp"
#include "Battle.hpp"
#include "Bonus.hpp"

using namespace geode::prelude;

OpenPopup* OpenPopup::create(packs::Thing thing, bool isNew) {
	auto popup = new OpenPopup();
	if (popup->init(thing, isNew)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool OpenPopup::init(packs::Thing thing, bool isNew) {
	if (!Popup::init(260, 260)) return false;
	m_thing = thing;
	m_isNew = isNew;
	this->setTitle(packs::all()[thing.pack].name);

	m_picture = packs::packPicture(thing.pack, 165);
	m_picture->setPosition({ 130, 115 });
	m_mainLayer->addChild(m_picture);

	// Shake faster and faster, then open.
	auto shakes = CCArray::create();
	for (float time : { .12f, .12f, .09f, .09f, .06f, .06f, .04f, .04f }) {
		shakes->addObject(CCRotateTo::create(time, 7));
		shakes->addObject(CCRotateTo::create(time, -7));
	}
	shakes->addObject(CallFuncExt::create([this] { this->reveal(); }));
	m_picture->runAction(CCSequence::create(shakes));
	return true;
}

void OpenPopup::reveal() {
	auto& item = packs::get(m_thing);
	auto color = packs::rarityColor(item.rarity);
	m_picture->setVisible(false);

	auto card = CCNode::create();
	card->setContentSize({ 140, 175 });
	card->setAnchorPoint({ .5f, .5f });
	card->setPosition({ 130, 115 });
	m_mainLayer->addChild(card, 2);

	// A coloured edge with a dark middle.
	for (bool edge : { true, false }) {
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize(edge ? CCSize { 140, 175 } : CCSize { 128, 163 });
		back->setPosition({ 70, 87.5f });
		back->setColor(edge ? color : ccColor3B { 30, 30, 45 });
		card->addChild(back);
	}

	auto icon = packs::itemIcon(m_thing, 68);
	icon->setPosition({ 70, 108 });
	card->addChild(icon);

	auto name = CCLabelBMFont::create(item.name, "bigFont.fnt");
	name->limitLabelWidth(118, .6f, .1f);
	name->setPosition({ 70, 50 });
	card->addChild(name);

	auto rarity = CCLabelBMFont::create(packs::rarityName(item.rarity), "bigFont.fnt");
	rarity->limitLabelWidth(118, .4f, .1f);
	rarity->setPosition({ 70, 28 });
	rarity->setColor(color);
	card->addChild(rarity);

	if (m_isNew) {
		auto fresh = CCLabelBMFont::create("NEW!", "goldFont.fnt");
		fresh->setScale(.7f);
		fresh->setRotation(-14);
		fresh->setPosition({ 18, 162 });
		card->addChild(fresh, 1);
	}

	card->setScale(.1f);
	card->runAction(CCEaseBackOut::create(CCScaleTo::create(.4f, 1)));

	auto wave = CCCircleWave::create(10, 170, .5f, false, true);
	wave->m_color = color;
	wave->setPosition({ 130, 115 });
	m_mainLayer->addChild(wave, 1);

	bool special = item.rarity >= packs::Rarity::Legendary;
	FMODAudioEngine::sharedEngine()->playEffect(special ? "achievement_01.ogg" : "gold02.ogg");
}

InfoPopup* InfoPopup::create() {
	auto popup = new InfoPopup();
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool InfoPopup::init() {
	if (!Popup::init(400, 280)) return false;
	this->setTitle("How to get Pack Score");

	// These use the real numbers, so this list is always right.
	const std::pair<std::string, std::string> ways[] = {
		{ "Beat a rated level", fmt::format("+{} per Deserved Star", bonus::PER_DESERVED_STAR) },
		{ "Beat the daily level", fmt::format("{} times more", bonus::DAILY_TIMES) },
		{ "Beat the weekly demon", fmt::format("{} times more", bonus::WEEKLY_TIMES) },
		{ "Beat the event level", fmt::format("{} times more", bonus::EVENT_TIMES) },
		{ "Beat any demon", fmt::format("+{} extra", bonus::DEMON_EXTRA) },
		{ "Beat a main level", fmt::format("+{} per star", bonus::MAIN_LEVEL_PER_STAR) },
		{ "Beat a level in your Level Plan", fmt::format("+{} extra", bonus::LEVEL_PLAN_EXTRA) },
		{ "Finish a gauntlet", fmt::format("+{} extra", bonus::GAUNTLET_EXTRA) },
		{ "Get a Map Coin", fmt::format("+{}", bonus::PER_MAP_COIN) },
		{ "Get a user coin", fmt::format("+{}", bonus::PER_USER_COIN) },
		{ "Claim a 10, 15 or 20 diamond quest", fmt::format("+{}, {} or {}", bonus::forQuest(10), bonus::forQuest(15), bonus::forQuest(20)) },
		{ "Harvest a plant in Level FARMing", fmt::format("+{}", bonus::PER_CROP) },
		{ fmt::format("Sell plants for ${}", bonus::DOLLARS_PER_SCORE), "+1" },
		{ fmt::format("Get {} Mana Orbs", bonus::ORBS_PER_SCORE), "+1" },
		{ "Win a Battle level", fmt::format("+{} x its level", rules::SCORE_PER_LEVEL) },
		{ "Sell things in your Collection", "+10 to +750" }
	};

	float y = 238;
	for (auto& [way, amount] : ways) {
		auto left = CCLabelBMFont::create(way.c_str(), "bigFont.fnt");
		left->setAnchorPoint({ 0, .5f });
		left->limitLabelWidth(215, .36f, .1f);
		left->setPosition({ 22, y });
		m_mainLayer->addChild(left);

		auto right = CCLabelBMFont::create(amount.c_str(), "bigFont.fnt");
		right->setAnchorPoint({ 1, .5f });
		right->limitLabelWidth(135, .36f, .1f);
		right->setPosition({ 378, y });
		right->setColor({ 120, 255, 120 });
		m_mainLayer->addChild(right);
		y -= 13.6f;
	}

	auto note = CCLabelBMFont::create("Beating a level again counts too!", "goldFont.fnt");
	note->setScale(.45f);
	note->setPosition({ 200, 17 });
	m_mainLayer->addChild(note);
	return true;
}

bool ItemsPopup::init(const char* title, const char* help, int pages) {
	if (!Popup::init(420, 270)) return false;
	this->setTitle(title);
	m_pages = pages;

	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	m_items = CCMenu::create();
	m_items->setPosition({ 0, 0 });
	m_mainLayer->addChild(m_items);
	auto words = CCLabelBMFont::create(help, "bigFont.fnt");
	words->limitLabelWidth(380, .35f, .1f);
	// The switch button goes at the bottom, so the words move up.
	words->setPosition({ 210, m_hasSwitch ? 229.f : 16.f });
	m_mainLayer->addChild(words);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	for (int direction : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.8f);
		arrow->setFlipX(direction == 1);
		auto button = CCMenuItemExt::createSpriteExtra(arrow, [this, direction](auto) {
			// With a switch button, the arrows stay on normal or compressed things.
			int size = m_hasSwitch ? m_pages / 2 : m_pages;
			int start = m_number / size * size;
			m_number = start + (m_number - start + direction + size) % size;
			this->showPageSoon();
		});
		button->setPosition({ direction == 1 ? 396.f : 24.f, 122 });
		menu->addChild(button);
	}

	m_number = this->bestPage();
	this->showPage();
	return true;
}

// The first page with something you can use, or the first page with something you've found.
int ItemsPopup::bestPage() {
	int packCount = packs::all().size();
	int best = -1;
	for (int page = 0; page < m_pages; page++) {
		for (int i = 0; i < static_cast<int>(packs::all()[page % packCount].items.size()); i++) {
			packs::Thing thing { page % packCount, i, page >= packCount };
			if (!packs::found(thing)) continue;
			if (this->canUse(thing)) return page;
			if (best == -1) best = page;
		}
	}
	return std::max(best, 0);
}

// Every click does something, so you always know why you can't use a thing.
void ItemsPopup::clicked(packs::Thing thing) {
	log::info("Clicked {}, you have {}", packs::name(thing), packs::owned(thing));
	if (packs::found(thing)) this->picked(thing);
	else Notification::create("You haven't found this one yet!", NotificationIcon::Info)->show();
}

// Next frame, because this redraws the button that was just clicked.
void ItemsPopup::showPageSoon() {
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (self->getParent()) self->showPage();
	});
}

void ItemsPopup::onClose(CCObject* sender) {
	// Closing deletes this popup, so get everything ready first.
	if (m_closed) Loader::get()->queueInMainThread([closed = m_closed] { closed(); });
	Popup::onClose(sender);
}

// Don't call this "draw"! The game already has a draw() that runs every frame, so all the
// buttons would be replaced before you could finish clicking one.
void ItemsPopup::showPage() {
	m_page->removeAllChildren();
	m_items->removeAllChildren();

	// The first 3 pages are the packs, and the next 3 are their compressed versions.
	int packCount = packs::all().size();
	bool compressed = m_number >= packCount;
	auto& pack = packs::all()[m_number % packCount];
	int count = pack.items.size();
	int found = 0;

	for (int i = 0; i < count; i++) {
		packs::Thing thing { m_number % packCount, i, compressed };
		bool isFound = packs::found(thing);
		if (isFound) found++;
		bool bright = isFound && this->canUse(thing);
		auto color = packs::rarityColor(pack.items[i].rarity);
		CCPoint position(80.f + i % 6 * 52, i < 6 ? 157.f : 72.f);

		auto box = CCNode::create();
		box->setContentSize({ 46, 46 });
		box->setAnchorPoint({ .5f, .5f });
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 46, 46 });
		back->setPosition({ 23, 23 });
		back->setColor(bright ? color : ccColor3B { 40, 40, 40 });
		back->setOpacity(150);
		box->addChild(back);

		// Things you haven't found yet stay a mystery.
		if (isFound) {
			auto icon = packs::itemIcon(thing, 34);
			icon->setPosition({ 23, 23 });
			box->addChild(icon, 1);
			if (!bright) {
				auto shade = CCScale9Sprite::create("square02b_001.png");
				shade->setContentSize({ 46, 46 });
				shade->setPosition({ 23, 23 });
				shade->setColor({ 0, 0, 0 });
				shade->setOpacity(130);
				box->addChild(shade, 2);
			}
			auto amount = CCLabelBMFont::create(this->corner(thing).c_str(), "bigFont.fnt");
			amount->setAnchorPoint({ 1, .5f });
			amount->limitLabelWidth(42, .3f, .1f);
			amount->setPosition({ 47, 5 });
			box->addChild(amount, 3);
		}
		else {
			auto mystery = CCLabelBMFont::create("?", "bigFont.fnt");
			mystery->setScale(.7f);
			mystery->setOpacity(120);
			mystery->setPosition({ 23, 23 });
			box->addChild(mystery, 1);
		}

		auto button = CCMenuItemExt::createSpriteExtra(box, [this, thing](auto) { this->clicked(thing); });
		button->setPosition(position);
		m_items->addChild(button);

		auto name = CCLabelBMFont::create(isFound ? pack.items[i].name : "???", "bigFont.fnt");
		name->limitLabelWidth(48, .3f, .1f);
		name->setPosition(position - CCPoint { 0, 31 });
		if (isFound) name->setColor(color);
		m_page->addChild(name, 1);
	}

	if (m_hasSwitch) {
		auto picture = ButtonSprite::create(
			compressed ? "Normal" : "Compressed", "goldFont.fnt", compressed ? "GJ_button_01.png" : "GJ_button_02.png", .8f
		);
		picture->setScale(.65f);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) {
			// The same pack, but the other version.
			m_number = (m_number + m_pages / 2) % m_pages;
			this->showPageSoon();
		});
		button->setPosition({ 210, 19 });
		m_items->addChild(button);
	}

	auto title = CCLabelBMFont::create(
		fmt::format("{}{}: {}/{}", compressed ? "Compressed " : "", pack.name, found, count).c_str(), "goldFont.fnt"
	);
	title->setScale(.6f);
	title->setPosition({ 210, 211 });
	m_page->addChild(title);
}

CollectionPopup* CollectionPopup::create(std::function<void()> closed) {
	auto popup = new CollectionPopup();
	popup->m_closed = std::move(closed);
	popup->m_hasSwitch = true;
	if (popup->init("Collection", "Click something to sell it!", 6)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool CollectionPopup::canUse(packs::Thing thing) { return packs::owned(thing) > 0; }
std::string CollectionPopup::corner(packs::Thing thing) { return fmt::format("x{}", packs::owned(thing)); }

void CollectionPopup::picked(packs::Thing thing) {
	if (!this->canUse(thing)) {
		Notification::create("You don't have any of these left!", NotificationIcon::Info)->show();
		return;
	}
	SellPopup::create(thing, [self = Ref(this)] { self->showPageSoon(); })->show();
}

FusePopup* FusePopup::create(std::function<void()> closed) {
	auto popup = new FusePopup();
	popup->m_closed = std::move(closed);
	if (popup->init("Fuse", "Fuse 3 of the same into a compressed one!", 3)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool FusePopup::canUse(packs::Thing thing) { return packs::owned(thing) >= packs::FUSE_COUNT; }
std::string FusePopup::corner(packs::Thing thing) { return fmt::format("{}/{}", packs::owned(thing), packs::FUSE_COUNT); }

void FusePopup::picked(packs::Thing thing) {
	auto name = packs::name(thing);
	if (!this->canUse(thing)) {
		Notification::create(
			fmt::format("You need {} more {}!", packs::FUSE_COUNT - packs::owned(thing), name), NotificationIcon::Info
		)->show();
		return;
	}
	packs::Thing result { thing.pack, thing.item, true };
	createQuickPopup("Fuse?", fmt::format(
		"Turn {} <cy>{}</c> into 1 <cg>{}</c>?\nIt sells for <cy>{}</c> Pack Score and has <cr>{}</c> attack.",
		packs::FUSE_COUNT, name, packs::name(result), packs::text(packs::sellPrice(result)), packs::text(packs::damage(result))
	), "Cancel", "Fuse", [self = Ref(this), thing, result](auto, bool yes) {
		if (!yes || !packs::fuse(thing)) return;
		FMODAudioEngine::sharedEngine()->playEffect("achievement_01.ogg");
		Notification::create(fmt::format("You made a {}!", packs::name(result)), packs::itemIcon(result, 20), 2.5f)->show();
		self->showPageSoon();
	});
}

ChoosePopup* ChoosePopup::create(int slot, std::function<void()> closed) {
	auto popup = new ChoosePopup();
	popup->m_closed = std::move(closed);
	popup->m_slot = slot;
	if (popup->init("Who fights?", "The number is how much attack it has.", 6)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool ChoosePopup::canUse(packs::Thing thing) { return battle::spare(thing, m_slot) > 0; }
std::string ChoosePopup::corner(packs::Thing thing) { return packs::text(packs::damage(thing)); }

void ChoosePopup::picked(packs::Thing thing) {
	if (!this->canUse(thing)) {
		Notification::create(
			packs::owned(thing) > 0 ? "That one is already on your team!" : "You don't have any of these left!", NotificationIcon::Info
		)->show();
		return;
	}
	battle::setFighter(m_slot, thing);
	this->onClose(nullptr);
}

SellPopup* SellPopup::create(packs::Thing thing, std::function<void()> sold) {
	auto popup = new SellPopup();
	if (popup->init(thing, std::move(sold))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool SellPopup::init(packs::Thing thing, std::function<void()> sold) {
	if (!Popup::init(300, 200)) return false;
	this->setTitle(packs::name(thing));
	m_sold = std::move(sold);

	auto icon = packs::itemIcon(thing, 50);
	icon->setPosition({ 60, 125 });
	m_mainLayer->addChild(icon);

	auto addLine = [&](const std::string& words, float y, ccColor3B color) {
		auto label = CCLabelBMFont::create(words.c_str(), "bigFont.fnt");
		label->setAnchorPoint({ 0, .5f });
		label->limitLabelWidth(180, .4f, .1f);
		label->setPosition({ 105, y });
		label->setColor(color);
		m_mainLayer->addChild(label);
	};
	int owned = packs::owned(thing);
	auto rarity = packs::get(thing).rarity;
	addLine(packs::rarityName(rarity), 150, packs::rarityColor(rarity));
	addLine(fmt::format("You have {}", owned), 133, { 255, 255, 255 });
	addLine(fmt::format("Sells for {} Pack Score", packs::text(packs::sellPrice(thing))), 116, { 120, 255, 120 });
	addLine(fmt::format("{} attack in battle", packs::text(packs::damage(thing))), 99, { 255, 150, 130 });

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	std::vector<std::pair<std::string, int>> choices = { { "Sell 1", 1 } };
	if (owned > 2) choices.push_back({ "Keep 1", owned - 1 });
	if (owned > 1) choices.push_back({ "Sell all", owned });

	int count = choices.size();
	for (int i = 0; i < count; i++) {
		auto [name, amount] = choices[i];
		float x = 150 + (i - (count - 1) / 2.f) * 92;
		auto sprite = ButtonSprite::create(name.c_str(), "goldFont.fnt", "GJ_button_01.png", .8f);
		sprite->setScale(std::min(1.f, 84 / sprite->getContentSize().width));
		auto button = CCMenuItemExt::createSpriteExtra(sprite, [this, thing, amount](auto) {
			if (!packs::sell(thing, amount)) return;
			FMODAudioEngine::sharedEngine()->playEffect("gold02.ogg");
			Notification::create(
				fmt::format("+{} Pack Score!", packs::text(packs::sellPrice(thing) * amount)), NotificationIcon::Success
			)->show();
			m_sold();
			this->onClose(nullptr);
		});
		button->setPosition({ x, 52 });
		menu->addChild(button);

		auto price = CCLabelBMFont::create(
			fmt::format("+{}", packs::text(packs::sellPrice(thing) * amount)).c_str(), "bigFont.fnt"
		);
		price->limitLabelWidth(84, .4f, .1f);
		price->setPosition({ x, 25 });
		price->setColor({ 120, 255, 120 });
		m_mainLayer->addChild(price);
	}
	return true;
}
