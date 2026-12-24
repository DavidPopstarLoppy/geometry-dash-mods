#pragma once
#include "Farm.hpp"

// The Level FARMing screen.
class FarmLayer : public cocos2d::CCLayer {
public:
	static FarmLayer* create();

protected:
	cocos2d::CCNode* m_stats = nullptr;
	cocos2d::CCNode* m_plots = nullptr;
	cocos2d::CCSprite* m_packet = nullptr;
	cocos2d::CCLabelBMFont* m_seedCount = nullptr;
	cocos2d::CCSprite* m_dragging = nullptr; // the seeds you're holding

	bool init() override;
	void onEnter() override;
	void keyBackClicked() override;

	void registerWithTouchDispatcher() override;
	bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;

	void refresh();
	void drawPlot(int index);
	void buySeed();
	void letGo();
	int plotAt(cocos2d::CCPoint position);
};