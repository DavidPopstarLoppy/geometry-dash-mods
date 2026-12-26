#pragma once
#include "Farm.hpp"

// The Level FARMing screen.
class FarmLayer : public cocos2d::CCLayer {
public:
	static FarmLayer* create();

protected:
	cocos2d::CCNode* m_stats = nullptr;
	cocos2d::CCNode* m_infoButton = nullptr; // next to the Farm Points
	cocos2d::CCNode* m_plots = nullptr;
	cocos2d::CCNode* m_packets = nullptr;
	enum class Tool { Seeds, Shovel, Water };

	cocos2d::CCSprite* m_dragging = nullptr; // what you're holding
	Tool m_tool = Tool::Seeds;
	int m_dragCrop = 0;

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
	void hold(Tool tool, const char* picture, cocos2d::CCPoint position);
	void letGo();
	void dropSeeds(int index);
	void dropShovel(int index);
	void dropWater(int index);
	int plotAt(cocos2d::CCPoint position);
};