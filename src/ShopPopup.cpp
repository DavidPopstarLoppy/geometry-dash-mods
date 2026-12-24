#include "ShopPopup.hpp"

using namespace geode::prelude;

ShopPopup* ShopPopup::create(Function<void()> onSell) {
	auto popup = new ShopPopup();
	if (popup->init(std::move(onSell))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool ShopPopup::init(Function<void()> onSell) {
	if (!Popup::init(300, 200)) return false;
	m_onSell = std::move(onSell);
	this->setTitle("Farming Shop");

	m_money = CCLabelBMFont::create("", "goldFont.fnt");
	m_money->setPosition({ 150, 150 });
	m_money->setScale(.7f);
	m_mainLayer->addChild(m_money);

	auto wheat = farm::picture("wheat", 50);
	wheat->setPosition({ 80, 98 });
	m_mainLayer->addChild(wheat);

	m_wheat = CCLabelBMFont::create("", "bigFont.fnt");
	m_wheat->setAnchorPoint({ 0, .5f });
	m_wheat->setPosition({ 118, 108 });
	m_mainLayer->addChild(m_wheat);

	auto price = CCLabelBMFont::create(fmt::format("${} each", farm::WHEAT_PRICE).c_str(), "bigFont.fnt");
	price->setAnchorPoint({ 0, .5f });
	price->setScale(.4f);
	price->setColor({ 120, 255, 120 });
	price->setPosition({ 118, 86 });
	m_mainLayer->addChild(price);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);

	auto one = ButtonSprite::create("Sell 1");
	one->setScale(.8f);
	auto oneButton = CCMenuItemExt::createSpriteExtra(one, [this](auto) { this->sell(1); });
	oneButton->setPosition({ 90, 36 });
	menu->addChild(oneButton);

	auto all = ButtonSprite::create("Sell all", "goldFont.fnt", "GJ_button_02.png");
	all->setScale(.8f);
	auto allButton = CCMenuItemExt::createSpriteExtra(all, [this](auto) { this->sell(std::max(farm::wheat(), 1)); });
	allButton->setPosition({ 205, 36 });
	menu->addChild(allButton);

	this->refresh();
	return true;
}

void ShopPopup::sell(int amount) {
	if (!farm::sellWheat(amount)) {
		Notification::create("You don't have any wheat to sell!", NotificationIcon::Error)->show();
		return;
	}
	FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
	Notification::create(fmt::format("+${}!", amount * farm::WHEAT_PRICE), NotificationIcon::Success)->show();
	this->refresh();
	m_onSell();
}

void ShopPopup::refresh() {
	m_money->setString(fmt::format("You have ${}", farm::money()).c_str());
	m_wheat->setString(fmt::format("{} wheat", farm::wheat()).c_str());
	m_wheat->limitLabelWidth(150, .6f, .1f);
}