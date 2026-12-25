#include "Popups.hpp"
#include "Bonus.hpp"

using namespace geode::prelude;

OpenPopup* OpenPopup::create(int pack, int item) {
	auto popup = new OpenPopup();
	if (popup->init(pack, item)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool OpenPopup::init(int pack, int item) {
	if (!Popup::init(260, 260)) return false;
	m_pack = pack;
	m_item = item;
	this->setTitle(packs::all()[pack].name);

	m_picture = packs::packPicture(pack, 165);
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
	auto& item = packs::all()[m_pack].items[m_item];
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

	auto icon = packs::itemIcon(m_pack, m_item, 68);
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

	if (packs::owned(m_pack, m_item) == 1) {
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
		{ "Harvest a plant in Level FARMing", fmt::format("+{}", bonus::PER_CROP) },
		{ fmt::format("Get {} Mana Orbs", bonus::ORBS_PER_SCORE), "+1" }
	};

	float y = 236;
	for (auto& [way, amount] : ways) {
		auto left = CCLabelBMFont::create(way.c_str(), "bigFont.fnt");
		left->setAnchorPoint({ 0, .5f });
		left->limitLabelWidth(215, .4f, .1f);
		left->setPosition({ 22, y });
		m_mainLayer->addChild(left);

		auto right = CCLabelBMFont::create(amount.c_str(), "bigFont.fnt");
		right->setAnchorPoint({ 1, .5f });
		right->limitLabelWidth(135, .4f, .1f);
		right->setPosition({ 378, y });
		right->setColor({ 120, 255, 120 });
		m_mainLayer->addChild(right);
		y -= 19;
	}

	auto note = CCLabelBMFont::create("Beating a level again counts too!", "goldFont.fnt");
	note->setScale(.45f);
	note->setPosition({ 200, 20 });
	m_mainLayer->addChild(note);
	return true;
}

CollectionPopup* CollectionPopup::create() {
	auto popup = new CollectionPopup();
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool CollectionPopup::init() {
	if (!Popup::init(420, 260)) return false;
	this->setTitle("Collection");

	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	for (int direction : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.8f);
		arrow->setFlipX(direction == 1);
		auto button = CCMenuItemExt::createSpriteExtra(arrow, [this, direction](auto) {
			int count = packs::all().size();
			m_pack = (m_pack + direction + count) % count;
			this->draw();
		});
		button->setPosition({ direction == 1 ? 396.f : 24.f, 115 });
		menu->addChild(button);
	}

	this->draw();
	return true;
}

void CollectionPopup::draw() {
	m_page->removeAllChildren();
	auto& pack = packs::all()[m_pack];
	int count = pack.items.size();
	int found = 0;

	for (int i = 0; i < count; i++) {
		int owned = packs::owned(m_pack, i);
		if (owned > 0) found++;
		auto color = packs::rarityColor(pack.items[i].rarity);
		CCPoint position(80.f + i % 6 * 52, i < 6 ? 150.f : 65.f);

		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 46, 46 });
		back->setPosition(position);
		back->setColor(owned > 0 ? color : ccColor3B { 40, 40, 40 });
		back->setOpacity(150);
		m_page->addChild(back);

		// Things you haven't found yet stay a mystery.
		if (owned > 0) {
			auto icon = packs::itemIcon(m_pack, i, 34);
			icon->setPosition(position);
			m_page->addChild(icon, 1);

			auto amount = CCLabelBMFont::create(fmt::format("x{}", owned).c_str(), "bigFont.fnt");
			amount->limitLabelWidth(24, .3f, .1f);
			amount->setPosition(position + CCPoint { 14, -18 });
			m_page->addChild(amount, 2);
		}
		else {
			auto mystery = CCLabelBMFont::create("?", "bigFont.fnt");
			mystery->setScale(.7f);
			mystery->setOpacity(120);
			mystery->setPosition(position);
			m_page->addChild(mystery, 1);
		}

		auto name = CCLabelBMFont::create(owned > 0 ? pack.items[i].name : "???", "bigFont.fnt");
		name->limitLabelWidth(48, .3f, .1f);
		name->setPosition(position - CCPoint { 0, 31 });
		if (owned > 0) name->setColor(color);
		m_page->addChild(name, 1);
	}

	auto title = CCLabelBMFont::create(fmt::format("{}: {}/{}", pack.name, found, count).c_str(), "goldFont.fnt");
	title->setScale(.6f);
	title->setPosition({ 210, 205 });
	m_page->addChild(title);
}