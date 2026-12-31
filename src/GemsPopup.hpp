#pragma once
#include "Battle.hpp"
#include <Geode/ui/Popup.hpp>
#include <functional>

// Pictures drawn with shapes, so they don't need image files.
cocos2d::CCNode* gemPicture(rules::Gem gem, float size);
cocos2d::CCNode* shieldPicture(float size);
// A purple arrow that points down, for weak monsters.
cocos2d::CCNode* weakPicture(float size);
cocos2d::ccColor3B gemColor(rules::Gem gem);

// Where you choose which 2 gems you're using.
class GemsPopup : public geode::Popup {
public:
	static GemsPopup* create(std::function<void()> closed);

protected:
	std::function<void()> m_closed;
	cocos2d::CCNode* m_page = nullptr;

	bool init();
	void showPage();
	void clicked(rules::Gem gem);
	void onClose(cocos2d::CCObject* sender) override;
};
