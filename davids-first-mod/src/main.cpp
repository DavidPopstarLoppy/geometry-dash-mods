#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

// MenuLayer is Geometry Dash's main menu. $modify lets us add to it.
class $modify(DavidMenuLayer, MenuLayer) {
	// The game runs init() each time it builds the main menu.
	bool init() {
		// Let the game make its normal menu first.
		if (!MenuLayer::init()) {
			return false;
		}

		// Make a button. When it's clicked, it runs onDavidButton below.
		auto button = CCMenuItemSpriteExtra::create(
			CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png"),
			this,
			menu_selector(DavidMenuLayer::onDavidButton)
		);
		button->setID("david-button"_spr);

		// Put it in the row of buttons at the bottom of the menu.
		if (auto menu = this->getChildByID("bottom-menu")) {
			menu->addChild(button);
			menu->updateLayout();
		}

		return true;
	}

	// TRY THIS: change the words in quotes, then build the mod again!
	void onDavidButton(CCObject*) {
		FLAlertLayer::create("David's First Mod", "Hello from David!", "OK")->show();
	}
};