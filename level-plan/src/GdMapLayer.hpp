#pragma once
#include "GdMap.hpp"
#include <Geode/Geode.hpp>

// The GDmap screen: every rated level in one giant map that you can drag around.
class GdMapLayer : public cocos2d::CCLayer {
public:
	static GdMapLayer* create();

protected:
	cocos2d::CCNode* m_map = nullptr;
	cocos2d::CCDrawNode* m_lines = nullptr;
	cocos2d::CCNode* m_faces = nullptr;
	cocos2d::CCDrawNode* m_ring = nullptr;
	cocos2d::CCNode* m_nameTag = nullptr;
	cocos2d::CCLabelBMFont* m_exp = nullptr;
	cocos2d::CCLabelBMFont* m_count = nullptr;
	cocos2d::CCLabelBMFont* m_message = nullptr;
	cocos2d::CCMenu* m_buttons = nullptr;

	std::vector<gdmap::State> m_states;
	bool m_ready = false;

	// Only the part around the screen is drawn, because there are more than 50,000 levels.
	gdmap::Box m_drawn { 0, 0, 0, 0 };
	float m_drawnZoom = 0; // 0 means it needs to be drawn again

	int m_hovered = -1;
	int m_pressed = -1;
	cocos2d::CCPoint m_pressedAt;
	bool m_dragging = false;

	bool init() override;
	void onEnter() override;
	void update(float dt) override;
	void keyBackClicked() override;

	void registerWithTouchDispatcher() override;
	bool ccTouchBegan(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchMoved(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	void ccTouchEnded(cocos2d::CCTouch* touch, cocos2d::CCEvent* event) override;
	bool scrollWheel(float y, float x) override;
	bool rightClick(float x, float y) override;

	void countBeaten();
	void lookAt(int level);
	void lookAtRandom();
	gdmap::Box screenBox(float extra); // the part of the map on the screen
	void drawIfNeeded();
	void drawMap();
	int levelUnderMouse();
	void showNameTag(int level);
	void clickLevel(int level);
};
