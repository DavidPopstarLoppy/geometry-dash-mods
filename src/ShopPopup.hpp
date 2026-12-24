#pragma once
#include "Farm.hpp"
#include <Geode/ui/Popup.hpp>

// The farming shop. It asks if you want to buy or sell, then shows that page.
class ShopPopup : public geode::Popup {
public:
	static ShopPopup* create(geode::Function<void()> onChange);

protected:
	enum class Page { Choose, Buy, Sell };

	geode::Function<void()> m_onChange; // tells the farm screen to update
	cocos2d::CCNode* m_page = nullptr;
	cocos2d::CCMenu* m_menu = nullptr;

	bool init(geode::Function<void()> onChange);
	void goTo(Page page);
	void draw(Page page);
	void drawChoose();
	void drawBuy();
	void drawSell();

	void addText(const std::string& text, const char* font, float scale, cocos2d::CCPoint position);
	void addButton(const char* text, const char* color, float scale, cocos2d::CCPoint position, geode::Function<void()> onClick);

	void buy();
	void sell(int amount);
};