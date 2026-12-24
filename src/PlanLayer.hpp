#pragma once
#include "Plan.hpp"

// The Level Plan screen: three paths of circles that you can drag around.
class PlanLayer : public cocos2d::CCLayer {
public:
	static PlanLayer* create();

protected:
	cocos2d::CCNode* m_map = nullptr;

	bool init() override;
	void onEnter() override;
	void keyBackClicked() override;

	void registerWithTouchDispatcher() override;
	bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	bool scrollWheel(float y, float x) override;
	bool rightClick(float x, float y) override;

	void moveMap(cocos2d::CCPoint amount);
	void drawMap();
	void drawPath(int path, cocos2d::CCDrawNode* lines, cocos2d::CCMenu* menu);
	void clickLevel(int path, int spot);
	void askToSkip(int path, int spot);
};