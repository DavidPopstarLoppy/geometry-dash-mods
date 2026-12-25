#pragma once
#include "Packs.hpp"
#include <Geode/ui/Popup.hpp>

// The pack shakes, then shows what you got.
class OpenPopup : public geode::Popup {
public:
	static OpenPopup* create(int pack, int item);

protected:
	int m_pack = 0;
	int m_item = 0;
	cocos2d::CCNode* m_picture = nullptr;

	bool init(int pack, int item);
	void reveal();
};

// All the ways to get Pack Score.
class InfoPopup : public geode::Popup {
public:
	static InfoPopup* create();

protected:
	bool init();
};

// Everything you've got so far.
class CollectionPopup : public geode::Popup {
public:
	static CollectionPopup* create();

protected:
	int m_pack = 0;
	cocos2d::CCNode* m_page = nullptr;

	bool init();
	void draw();
};