#pragma once
#include "Packs.hpp"
#include <Geode/ui/Popup.hpp>
#include <functional>

// The pack shakes, then shows what you got and asks if you want to open more.
class OpenPopup : public geode::Popup {
public:
	static OpenPopup* create(
		packs::Thing thing, bool isNew, std::function<void()> again, std::function<void()> max
	);

protected:
	packs::Thing m_thing;
	bool m_isNew = false;
	std::function<void()> m_again;
	std::function<void()> m_max;
	cocos2d::CCNode* m_picture = nullptr;

	bool init(packs::Thing thing, bool isNew);
	void reveal();
	void addButtons();
};

// Shows everything you got from opening lots of packs at once.
class MaxPopup : public geode::Popup {
public:
	struct Got {
		int amount = 0;
		bool isNew = false;
	};
	static MaxPopup* create(int pack, const std::vector<Got>& got, int count);

protected:
	bool init(int pack, const std::vector<Got>& got, int count);
};

// All the ways to get Pack Score.
class InfoPopup : public geode::Popup {
public:
	static InfoPopup* create();

protected:
	bool init();
};

// Opens from the gear, and turns the notifications on or off.
class SettingsPopup : public geode::Popup {
public:
	static SettingsPopup* create();

protected:
	bool init();
};

// Pages full of things you've collected. The popups below decide what clicking one does.
class ItemsPopup : public geode::Popup {
protected:
	int m_number = 0; // which page you're on
	bool m_hasTrained = false; // true if there's a Trained button
	bool m_trained = false; // true while you're looking at things trained in the dojo
	int m_kinds = 0; // how many kinds you can switch between: normal, shiny, diamond and so on
	cocos2d::CCNode* m_page = nullptr;
	cocos2d::CCMenu* m_items = nullptr;
	std::function<void()> m_closed;

	bool init(const char* title, const char* help, int kinds);
	int bestPage();
	void clicked(packs::Thing thing);
	void trainedClicked(packs::Thing thing);
	void showPage();
	void showPageSoon();
	void onClose(cocos2d::CCObject* sender) override;

	virtual bool canUse(packs::Thing thing) = 0;       // things you can't use are dark
	virtual std::string corner(packs::Thing thing) = 0; // the small text in the corner
	virtual void picked(packs::Thing thing) = 0;
	virtual void trainedPicked(int id) {}
};

// Everything you've got so far. Click something to sell it.
class CollectionPopup : public ItemsPopup {
public:
	static CollectionPopup* create(std::function<void()> closed);

protected:
	bool canUse(packs::Thing thing) override;
	std::string corner(packs::Thing thing) override;
	void picked(packs::Thing thing) override;
	void trainedPicked(int id) override;
};

// Turns 3 of the same thing into a Shiny one, 3 Shiny ones into a Diamond one, and so on.
class FusePopup : public ItemsPopup {
public:
	static FusePopup* create(std::function<void()> closed);

protected:
	void addAutoButton();
	bool canUse(packs::Thing thing) override;
	std::string corner(packs::Thing thing) override;
	void picked(packs::Thing thing) override;
};

// Asks if you want to fuse once, 5 times, 10 times, or as many times as you can.
class FuseAskPopup : public geode::Popup {
public:
	static FuseAskPopup* create(packs::Thing thing, std::function<void()> fused);

protected:
	std::function<void()> m_fused;

	bool init(packs::Thing thing, std::function<void()> fused);
	void fuse(packs::Thing thing, int times);
};

// Picks who fights in one of the 3 spots on your team.
class ChoosePopup : public ItemsPopup {
public:
	static ChoosePopup* create(int slot, std::function<void()> closed);

protected:
	int m_slot = 0;

	void trainedPicked(int id) override;
	bool canUse(packs::Thing thing) override;
	std::string corner(packs::Thing thing) override;
	void picked(packs::Thing thing) override;
};

// Asks how many you want to sell.
class SellPopup : public geode::Popup {
public:
	static SellPopup* create(packs::Thing thing, std::function<void()> sold);

protected:
	std::function<void()> m_sold;

	bool init(packs::Thing thing, std::function<void()> sold);
};
