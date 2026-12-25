#pragma once
#include "Packs.hpp"

// The screen where you choose a pack to open.
class PacksLayer : public cocos2d::CCLayer {
public:
	static PacksLayer* create();

protected:
	cocos2d::CCNode* m_content = nullptr;

	bool init() override;
	void keyBackClicked() override;

	void refresh();
	void choose(int pack);
};