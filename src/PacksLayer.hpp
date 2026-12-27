#pragma once
#include "Packs.hpp"

// The screen where you choose a pack to open.
class PacksLayer : public cocos2d::CCLayer {
public:
	static PacksLayer* create();

protected:
	cocos2d::CCNode* m_content = nullptr;
	std::array<int, 3> m_buy {}; // which choice each pack's buy button is on

	bool init() override;
	void onEnter() override;
	void keyBackClicked() override;

	void refresh();
	void clickPack(int pack);
	void choose(int pack);
	void openMany(int pack, int most); // stops early if you run out of Pack Score
};