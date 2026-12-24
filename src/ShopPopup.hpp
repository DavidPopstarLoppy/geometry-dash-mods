#pragma once
#include "Farm.hpp"
#include <Geode/ui/Popup.hpp>

// The farming shop, where you sell wheat.
class ShopPopup : public geode::Popup {
public:
	static ShopPopup* create(geode::Function<void()> onSell);

protected:
	geode::Function<void()> m_onSell;
	cocos2d::CCLabelBMFont* m_wheat = nullptr;
	cocos2d::CCLabelBMFont* m_money = nullptr;

	bool init(geode::Function<void()> onSell);
	void sell(int amount);
	void refresh();
};