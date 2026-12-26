#pragma once
#include "Dojo.hpp"
#include "Popups.hpp"

// The dojo, with 2 spots for things to train in.
class DojoPopup : public geode::Popup {
public:
	static DojoPopup* create(std::function<void()> closed);

protected:
	std::function<void()> m_closed;
	cocos2d::CCNode* m_page = nullptr;

	bool init();
	void refresh();
	void refreshSoon();
	void addSpot(int spot, cocos2d::CCMenu* menu);
	void onClose(cocos2d::CCObject* sender) override;
};

// Picks what goes in a dojo spot.
class DojoPickPopup : public ItemsPopup {
public:
	static DojoPickPopup* create(int spot, std::function<void()> closed);

protected:
	int m_spot = 0;

	bool canUse(packs::Thing thing) override;
	std::string corner(packs::Thing thing) override;
	void picked(packs::Thing thing) override;
	void trainedPicked(int id) override;
};

// Asks which one you want, if you trained the same thing more than once.
class TrainedPopup : public geode::Popup {
public:
	// Clicking one closes this first.
	static TrainedPopup* create(int pack, int item, std::function<void(int id)> picked);

protected:
	std::function<void(int id)> m_picked;
	cocos2d::CCNode* m_page = nullptr;
	int m_pack = 0;
	int m_item = 0;
	int m_number = 0;

	bool init(int pack, int item);
	void showPage();
	void turnPage(int direction);
};
