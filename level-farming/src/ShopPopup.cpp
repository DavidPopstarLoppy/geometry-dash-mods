#include "ShopPopup.hpp"

using namespace geode::prelude;

static constexpr auto GREEN_BUTTON = "GJ_button_01.png";
static constexpr auto BLUE_BUTTON = "GJ_button_02.png";
static constexpr auto GREY_BUTTON = "GJ_button_04.png";

ShopPopup* ShopPopup::create(Function<void()> onChange) {
	auto popup = new ShopPopup();
	if (popup->init(std::move(onChange))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool ShopPopup::init(Function<void()> onChange) {
	if (!Popup::init(340, 240)) return false;
	m_onChange = std::move(onChange);
	this->setTitle("Farming Shop");

	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	m_menu = CCMenu::create();
	m_menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(m_menu);

	this->draw(Page::Choose);
	return true;
}

// Changes page next frame, because this removes the button that was just clicked.
void ShopPopup::goTo(Page page) {
	Loader::get()->queueInMainThread([self = Ref(this), page] { self->draw(page); });
}

void ShopPopup::draw(Page page) {
	m_page->removeAllChildren();
	m_menu->removeAllChildren();
	switch (page) {
		case Page::Choose: this->drawChoose(); break;
		case Page::Buy: this->drawBuy(); break;
		case Page::Sell: this->drawSell(); break;
		case Page::Upgrades: this->drawUpgrades(); break;
	}
}

void ShopPopup::drawChoose() {
	this->addText("Do you want to buy or sell?", "bigFont.fnt", .45f, { 170, 174 });

	auto seeds = farm::picture("wheat-seeds", 42);
	seeds->setPosition({ 100, 122 });
	m_page->addChild(seeds);
	auto wheat = farm::picture("wheat", 44);
	wheat->setPosition({ 240, 122 });
	m_page->addChild(wheat);

	this->addButton("Buy", GREEN_BUTTON, 1, { 100, 60 }, [this] { this->goTo(Page::Buy); });
	this->addButton("Sell", BLUE_BUTTON, 1, { 240, 60 }, [this] { this->goTo(Page::Sell); });
}

void ShopPopup::drawBuy() {
	auto& crop = farm::CROPS[m_crop];
	this->addBack(Page::Choose);
	this->addArrows(Page::Buy);

	this->addButton("Upgrades", BLUE_BUTTON, .65f, { 170, 190 }, [this] { this->goTo(Page::Upgrades); });
	this->addText(fmt::format("You have {} Farm Points", farm::points()), "goldFont.fnt", .5f, { 170, 163 });

	auto seeds = farm::picture(crop.seeds, 50);
	seeds->setPosition({ 105, 112 });
	m_page->addChild(seeds);
	this->addText(fmt::format("You have {}", farm::seeds(m_crop)), "bigFont.fnt", .3f, { 105, 74 }, 90);

	this->addText(fmt::format("{} seeds", crop.name), "bigFont.fnt", .45f, { 218, 138 }, 130);
	this->addText(fmt::format("Takes {} levels", crop.levels), "bigFont.fnt", .33f, { 218, 118 }, 130);
	this->addText(fmt::format("Sells for {}", farm::dollars(farm::sellPrice(m_crop))), "bigFont.fnt", .33f, { 218, 102 }, 130);
	this->addText(fmt::to_string(crop.seedPrice), "bigFont.fnt", .5f, { 202, 80 }, 40);
	auto points = farm::picture("farm-point", 26);
	points->setPosition({ 238, 80 });
	m_page->addChild(points);

	this->addButton("Buy 1", GREEN_BUTTON, .8f, { 170, 34 }, [this] { this->buy(); });
}

void ShopPopup::drawSell() {
	auto& crop = farm::CROPS[m_crop];
	this->addBack(Page::Choose);
	this->addArrows(Page::Sell);

	this->addText(fmt::format("You have {}", farm::dollars(farm::money())), "goldFont.fnt", .6f, { 170, 182 });

	auto item = farm::picture(crop.item, 56);
	item->setPosition({ 105, 112 });
	m_page->addChild(item);
	this->addText(fmt::format("{}: {}", crop.name, farm::amount(m_crop)), "bigFont.fnt", .5f, { 218, 124 }, 130);
	this->addText(fmt::format("{} each", farm::dollars(farm::sellPrice(m_crop))), "bigFont.fnt", .4f, { 218, 100 }, 130);

	this->addButton("Sell 1", GREEN_BUTTON, .75f, { 140, 34 }, [this] { this->sell(1); });
	this->addButton("Sell all", BLUE_BUTTON, .75f, { 240, 34 }, [this] { this->sell(std::max(farm::amount(m_crop), 1)); });
}

void ShopPopup::drawUpgrades() {
	this->addBack(Page::Buy);
	this->addText("Upgrades", "goldFont.fnt", .7f, { 170, 190 });
	this->addText(fmt::format("You have {}", farm::dollars(farm::money())), "goldFont.fnt", .5f, { 170, 166 });
	this->drawUpgrade(farm::Upgrade::Land, "2 more farmlands", 126);
	this->drawUpgrade(farm::Upgrade::Money, "1.25x more dollars", 80);
}

void ShopPopup::drawUpgrade(farm::Upgrade upgrade, const char* name, float y) {
	this->addText(name, "bigFont.fnt", .45f, { 122, y }, 180);

	if (farm::hasUpgrade(upgrade)) {
		auto tick = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
		tick->setPosition({ 268, y });
		m_page->addChild(tick);
		return;
	}
	int price = farm::upgradePrice(upgrade);
	this->addButton(
		farm::dollars(price).c_str(), farm::money() >= price ? GREEN_BUTTON : GREY_BUTTON, .8f, { 268, y },
		[this, upgrade] { this->buyUpgrade(upgrade); }
	);
}

void ShopPopup::addText(const std::string& text, const char* font, float scale, CCPoint position, float width) {
	auto label = CCLabelBMFont::create(text.c_str(), font);
	label->limitLabelWidth(width, scale, .1f);
	label->setPosition(position);
	m_page->addChild(label);
}

void ShopPopup::addButton(const char* text, const char* color, float scale, CCPoint position, Function<void()> onClick) {
	auto picture = ButtonSprite::create(text, "goldFont.fnt", color);
	picture->setScale(scale);
	auto button = CCMenuItemExt::createSpriteExtra(picture, [onClick = std::move(onClick)](auto) mutable { onClick(); });
	button->setPosition(position);
	m_menu->addChild(button);
}

void ShopPopup::addBack(Page page) {
	this->addButton("Back", GREY_BUTTON, .55f, { 42, 28 }, [this, page] { this->goTo(page); });
}

void ShopPopup::addArrows(Page page) {
	for (int direction : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.8f);
		arrow->setFlipX(direction == 1);
		auto button = CCMenuItemExt::createSpriteExtra(arrow, [this, page, direction](auto) {
			// Going past the last plant wraps around to the first.
			m_crop = (m_crop + direction + farm::CROP_COUNT) % farm::CROP_COUNT;
			this->goTo(page);
		});
		button->setPosition({ direction == 1 ? 314.f : 26.f, 112 });
		m_menu->addChild(button);
	}
	this->addText(fmt::format("{}/{}", m_crop + 1, farm::CROP_COUNT), "bigFont.fnt", .35f, { 312, 28 }, 40);
}

void ShopPopup::buy() {
	int price = farm::CROPS[m_crop].seedPrice;
	if (!farm::buySeed(m_crop)) {
		Notification::create(
			fmt::format("You need {} Farm Points! Get more Deserved Stars.", price), NotificationIcon::Error
		)->show();
		return;
	}
	FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
	m_onChange();
	this->goTo(Page::Buy);
}

void ShopPopup::buyUpgrade(farm::Upgrade upgrade) {
	if (!farm::buyUpgrade(upgrade)) {
		Notification::create(
			fmt::format("You need {}! Sell more plants.", farm::dollars(farm::upgradePrice(upgrade))), NotificationIcon::Error
		)->show();
		return;
	}
	FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
	Notification::create("Upgrade bought!", NotificationIcon::Success)->show();
	m_onChange();
	this->goTo(Page::Upgrades);
}

void ShopPopup::sell(int amount) {
	auto earned = farm::sellPrice(m_crop) * amount;
	if (!farm::sell(m_crop, amount)) {
		Notification::create("You don't have any of those to sell!", NotificationIcon::Error)->show();
		return;
	}
	FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
	Notification::create(fmt::format("+{}!", farm::dollars(earned)), NotificationIcon::Success)->show();
	m_onChange();
	this->goTo(Page::Sell);
}