#pragma once
#include <Geode/ui/Popup.hpp>
#include <array>
#include <functional>

// Where the owner chooses a level's difficulty and how many Sparks it gives.
class RatePopup : public geode::Popup {
public:
	static RatePopup* create(GJGameLevel* level, std::function<void()> changed);

protected:
	geode::Ref<GJGameLevel> m_level;
	std::function<void()> m_changed;
	std::array<GJDifficultySprite*, 11> m_faces {};
	std::array<cocos2d::CCLabelBMFont*, 5> m_glows {};
	cocos2d::CCLabelBMFont* m_name = nullptr;
	cocos2d::CCNode* m_count = nullptr;
	CCMenuItemSpriteExtra* m_less = nullptr;
	CCMenuItemSpriteExtra* m_more = nullptr;
	int m_difficulty = -1;
	int m_sparks = 0;
	int m_glow = 0;

	bool init(GJGameLevel* level, std::function<void()> changed);
	void choose(int difficulty);
	void refresh();
	void finish(bool rate);
};
