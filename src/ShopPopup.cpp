#include "ShopPopup.hpp"

using namespace geode::prelude;

static constexpr auto GREEN_BUTTON = "GJ_button_01.png";
static constexpr auto BLUE_BUTTON = "GJ_button_02.png";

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
	if (!Popup::init(300, 200)) return false;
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

	if (page == Page::Choose) {
		this->drawChoose();
		return;
	}
	auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
	arrow->setScale(.6f);
	auto back = CCMenuItemExt::createSpriteExtra(arrow, [this](auto) { this->goTo(Page::Choose); });
	back->setPosition({ 24, 100 });
	m_menu->addChild(back);

	if (page == Page::Buy) this->drawBuy();
	else this->drawSell();
}

void ShopPopup::drawChoose() {
	this->addText("Do you want to buy or sell?", "bigFont.fnt", .4f, { 150, 142 });

	auto seeds = farm::picture("wheat-seeds", 36);
	seeds->setPosition({ 90, 100 });
	m_page->addChild(seeds);
	auto wheat = farm::picture("wheat", 38);
	wheat->setPosition({ 210, 100 });
	m_page->addChild(wheat);

	this->addButton("Buy", GREEN_BUTTON, 1, { 90, 48 }, [this] { this->goTo(Page::Buy); });
	this->addButton("Sell", BLUE_BUTTON, 1, { 210, 48 }, [this] { this->goTo(Page::Sell); });
}

void ShopPopup::drawBuy() {
	this->addText(fmt::format("You have {} Farm Points", farm::points()), "goldFont.fnt", .6f, { 150, 150 });

	auto seeds = farm::picture("wheat-seeds", 46);
	seeds->setPosition({ 95, 95 });
	m_page->addChild(seeds);
	this->addText("Wheat seeds", "bigFont.fnt", .4f, { 188, 118 });
	this->addText(fmt::format("You have {}", farm::seeds()), "bigFont.fnt", .3f, { 188, 100 });

	this->addText(fmt::to_string(farm::SEED_PRICE), "bigFont.fnt", .5f, { 176, 80 });
	auto points = farm::picture("farm-point", 24);
	points->setPosition({ 198, 80 });
	m_page->addChild(points);

	this->addButton("Buy 1", GREEN_BUTTON, .8f, { 150, 36 }, [this] { this->buy(); });
}

void ShopPopup::drawSell() {
	this->addText(fmt::format("You have ${}", farm::money()), "goldFont.fnt", .6f, { 150, 150 });

	auto wheat = farm::picture("wheat", 48);
	wheat->setPosition({ 95, 95 });
	m_page->addChild(wheat);
	this->addText(fmt::format("{} wheat", farm::wheat()), "bigFont.fnt", .5f, { 188, 106 });
	this->addText(fmt::format("${} each", farm::WHEAT_PRICE), "bigFont.fnt", .4f, { 188, 84 });

	this->addButton("Sell 1", GREEN_BUTTON, .8f, { 95, 36 }, [this] { this->sell(1); });
	this->addButton("Sell all", BLUE_BUTTON, .8f, { 205, 36 }, [this] { this->sell(std::max(farm::wheat(), 1)); });
}

void ShopPopup::addText(const std::string& text, const char* font, float scale, CCPoint position) {
	auto label = CCLabelBMFont::create(text.c_str(), font);
	label->limitLabelWidth(230, scale, .1f);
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

void ShopPopup::buy() {
	if (!farm::buySeed()) {
		Notification::create(
			fmt::format("You need {} Farm Points! Get more Deserved Stars.", farm::SEED_PRICE), NotificationIcon::Error
		)->show();
		return;
	}
	FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
	m_onChange();
	this->goTo(Page::Buy);
}

void ShopPopup::sell(int amount) {
	if (!farm::sellWheat(amount)) {
		Notification::create("You don't have any wheat to sell!", NotificationIcon::Error)->show();
		return;
	}
	FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
	Notification::create(fmt::format("+${}!", amount * farm::WHEAT_PRICE), NotificationIcon::Success)->show();
	m_onChange();
	this->goTo(Page::Sell);
}