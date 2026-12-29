#pragma once
#include "Rules.hpp"
#include <Geode/Geode.hpp>
#include <vector>

// The Skill Tree screen. It works like the Level Plan: drag to look around and scroll to zoom.
class SkillLayer : public cocos2d::CCLayer {
public:
	static SkillLayer* create();

protected:
	cocos2d::CCNode* m_map = nullptr;
	cocos2d::CCDrawNode* m_ring = nullptr; // the white ring around the skill under the mouse
	cocos2d::CCLabelBMFont* m_points = nullptr;
	std::vector<cocos2d::CCNode*> m_pictures;

	// These are places in the list of skills, or -1.
	int m_hovered = -1;
	int m_pressed = -1;
	cocos2d::CCPoint m_pressedAt;

	bool init() override;
	void update(float dt) override;
	void keyBackClicked() override;

	void registerWithTouchDispatcher() override;
	bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	bool scrollWheel(float y, float x) override;

	void moveMap(cocos2d::CCPoint amount);
	void drawMap();
	void letGo();
	void clickSkill(int index);
	void askRespec();
	int skillUnderMouse();
};
