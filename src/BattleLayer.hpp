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
	cocos2d::CCMenu* m_swapMenu = nullptr;
	int m_chosen = -1;   // the fighter you clicked, or -1
	bool m_busy = false; // true while a fighter is attacking

	bool init() override;
	void onEnter() override;
	void keyBackClicked() override;

	void refresh();
	void refreshSoon();
	void drawMonsters();
	void drawBuffs();
	void drawGemChoices();
	void drawGemSpots();
	void drawSkillButton();
	void drawExp();
	void drawTeam();
	void showHealth(int monster, double hp);

	void attack(int monster);
	void showHit(int slot, rules::Hit hit, bool again);
	void showDamage(rules::Hit hit, cocos2d::ccColor3B color);
	void clickFighter(int slot);
	void swapFighter(int slot);
	void askReset();
};
