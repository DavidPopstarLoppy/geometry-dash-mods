#pragma once
#include "Plan.hpp"
#include <unordered_map>

// The Level Plan screen: a star map of levels that you can drag around.
class PlanLayer : public cocos2d::CCLayer {
public:
	static PlanLayer* create();
	~PlanLayer() override;

	// The map that's waiting for you to choose a level in the search, or nullptr.
	static PlanLayer* getPicking();
	void pick(GJGameLevel* level);
	void returnFromSearch();

protected:
	cocos2d::CCNode* m_map = nullptr;
	cocos2d::CCDrawNode* m_lines = nullptr;
	cocos2d::CCDrawNode* m_connectLine = nullptr; // from the level you're connecting to the mouse
	cocos2d::CCDrawNode* m_ring = nullptr;       // the white ring around the level under the mouse
	cocos2d::CCNode* m_nameTag = nullptr;
	cocos2d::CCLabelBMFont* m_exp = nullptr;

	// There are two maps, and one shows at a time.
	bool m_general = true; // it opens on the General map
	cocos2d::CCNode* m_generalButton = nullptr;
	cocos2d::CCNode* m_specificButton = nullptr;
	cocos2d::CCPoint m_otherPosition; // where you were looking on the other map
	float m_otherZoom = 1;
	std::unordered_map<int, cocos2d::CCNode*> m_faces;

	// These are level IDs, or 0.
	int m_hovered = 0;
	int m_pressed = 0;
	int m_connecting = 0;

	bool m_moving = false;      // the pressed level is being moved
	bool m_ignoreDrag = false;  // this click was for connecting
	cocos2d::CCPoint m_pressedAt;
	cocos2d::CCPoint m_grabbed; // how far the mouse is from the middle of the level

	// Choosing a level in the search.
	places::Spot m_newSpot;
	int m_sceneLevel = 0;

	bool init() override;
	void onEnter() override;
	void update(float dt) override;
	void keyBackClicked() override;

	void registerWithTouchDispatcher() override;
	bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchCancelled(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	bool scrollWheel(float y, float x) override;
	bool rightClick(float x, float y) override;

	void moveMap(cocos2d::CCPoint amount);
	void switchMap();
	bool isShowing(int path);
	void drawMap();
	void drawLines();
	void drawFace(const plan::PlanLevel& level);
	void showNameTag(const plan::PlanLevel& level);
	void letGo();
	void connectLevel(int levelID);
	void askToAdd();
	void openSearch();
	void clickLevel(int levelID);
	void askSkipOrDelete(int levelID);

	// The closest level under the mouse, or 0.
	int levelUnderMouse();
};