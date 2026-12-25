#pragma once
#include "Plan.hpp"

// The Level Plan screen: a star map of levels that you can drag around.
class PlanLayer : public cocos2d::CCLayer {
public:
	static PlanLayer* create();

protected:
	cocos2d::CCNode* m_map = nullptr;
	cocos2d::CCDrawNode* m_ring = nullptr;       // the white ring around the level under the mouse
	cocos2d::CCNode* m_nameTag = nullptr;
	cocos2d::CCLabelBMFont* m_exp = nullptr;
	int m_hovered = 0;                           // its level ID, or 0

	bool init() override;
	void onEnter() override;
	void update(float dt) override;
	void keyBackClicked() override;

	void registerWithTouchDispatcher() override;
	bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	bool scrollWheel(float y, float x) override;
	bool rightClick(float x, float y) override;

	void moveMap(cocos2d::CCPoint amount);
	void drawMap();
	void drawPath(int path, cocos2d::CCDrawNode* lines, cocos2d::CCMenu* menu);
	void showNameTag(int path, const plan::PlanLevel& level);
	void clickLevel(int levelID);
	void askToSkip(int levelID);

	// The level under the mouse, or 0.
	int levelUnderMouse();
};