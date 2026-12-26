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
	void trainedClicked() override;
};

// Everything you've trained that isn't in the dojo right now.
class TrainedPopup : public geode::Popup {
public:
	// Shows the list, or a message if it's empty. Clicking something closes the list first.
	static void open(const char* help, std::function<void(int id)> picked);

protected:
	std::function<void(int id)> m_picked;
	cocos2d::CCNode* m_page = nullptr;
	int m_number = 0;

	bool init(const char* help);
	void showPage();
	void turnPage(int direction);
};
