#pragma once
#include "Battle.hpp"

// The screen where your team fights monsters.
class BattleLayer : public cocos2d::CCLayer {
public:
	static BattleLayer* create();

protected:
	struct Monster {
		cocos2d::CCNode* body = nullptr;
		cocos2d::CCLayerColor* bar = nullptr;
		cocos2d::CCLabelBMFont* text = nullptr;
		double full = 1;
	};

	cocos2d::CCNode* m_content = nullptr;
	cocos2d::CCMenu* m_menu = nullptr;
	std::vector<Monster> m_monsters;
	bool m_busy = false; // true while your team is attacking

	bool init() override;
	void keyBackClicked() override;

	void refresh();
	void refreshSoon();
	void drawMonsters();
	void drawBuffs();
	void drawTeam();
	void showHealth(int monster, double hp);

	void attack(int monster);
	void showHit(rules::Hit hit);
	void chooseFighter(int slot);
};
