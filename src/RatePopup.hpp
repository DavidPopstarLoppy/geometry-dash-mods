#pragma once
#include "Faces.hpp"
#include <Geode/ui/Popup.hpp>
#include <array>
#include <functional>

// Where the owner chooses a level's difficulty and how many Sparks it gives.
class RatePopup : public geode::Popup {
public:
	static RatePopup* create(GJGameLevel* level, std::function<void()> changed);

protected:
	struct Face {
		ratings::Look look;
		cocos2d::CCNode* box;
		GJDifficultySprite* sprite;
	};

	geode::Ref<GJGameLevel> m_level;
	std::function<void()> m_changed;
	std::vector<Face> m_faces;
	std::vector<std::pair<faces::Set, ButtonSprite*>> m_tabs;
	std::array<cocos2d::CCLabelBMFont*, 5> m_glows {};
	ButtonSprite* m_layout = nullptr;
	cocos2d::CCMenu* m_page = nullptr;
	cocos2d::CCLabelBMFont* m_name = nullptr;
	cocos2d::CCNode* m_count = nullptr;
	CCMenuItemSpriteExtra* m_less = nullptr;
	CCMenuItemSpriteExtra* m_more = nullptr;
	ratings::Look m_look; // what's chosen so far
	int m_sparks = 0;

	bool init(GJGameLevel* level, std::function<void()> changed);
	void showSet(faces::Set set);
	void choose(const ratings::Look& look);
	void refresh();
	void finish(bool rate);
};
