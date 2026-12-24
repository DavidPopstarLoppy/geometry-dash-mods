#include "DeservedStars.hpp"
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

// Beating a level: give out the Deserved Stars.
class $modify(DSStats, GameStatsManager) {
	void completedLevel(GJGameLevel* level) {
		GameStatsManager::completedLevel(level);

		auto amount = ds::award(level);
		if (amount > 0) {
			Notification::create(fmt::format("+{} Deserved Stars!", ds::text(amount)), ds::star(24.f), 3.f)->show();
		}
	}
};

// Main menu: a button that shows your total.
class $modify(DSMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;

		ds::countBeatenLevels();

		if (auto menu = this->getChildByID("bottom-menu")) {
			auto button = CCMenuItemSpriteExtra::create(ds::star(44.f), this, menu_selector(DSMenuLayer::onDeservedStars));
			button->setID("deserved-stars-button"_spr);
			menu->addChild(button);
			menu->updateLayout();
		}
		return true;
	}

	void onDeservedStars(CCObject*) {
		FLAlertLayer::create("Deserved Stars", fmt::format(
			"You have <cy>{} Deserved Stars</c>\nfrom <cg>{}</c> beaten levels!",
			ds::text(ds::total()), ds::levelCount()
		), "OK")->show();
	}
};

// Level page: shows how many DS the level gives.
class $modify(DSLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;

		auto amount = ds::worth(level);
		auto menu = this->getChildByID("left-side-menu");
		if (amount <= 0 || !menu) return true;

		auto picture = CCNode::create();
		picture->setContentSize({ 40.f, 46.f });
		picture->setAnchorPoint({ .5f, .5f });

		auto star = ds::star(36.f);
		star->setPosition({ 20.f, 28.f });
		picture->addChild(star);

		auto label = CCLabelBMFont::create(ds::text(amount).c_str(), "bigFont.fnt");
		label->limitLabelWidth(38.f, .5f, .1f);
		label->setPosition({ 20.f, 7.f });
		picture->addChild(label);

		auto button = CCMenuItemSpriteExtra::create(picture, this, menu_selector(DSLevelInfoLayer::onLevelStars));
		button->setID("deserved-stars-button"_spr);
		menu->addChild(button);
		menu->updateLayout();
		return true;
	}

	void onLevelStars(CCObject*) {
		FLAlertLayer::create("Deserved Stars", fmt::format(
			"This level gives <cy>{} Deserved Stars</c>.", ds::text(ds::worth(m_level))
		), "OK")->show();
	}
};

// Your own profile: adds your total next to your stars.
class $modify(DSProfilePage, ProfilePage) {
	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("ProfilePage::loadPageFromUserInfo", "geode.node-ids");
	}

	void loadPageFromUserInfo(GJUserScore* score) {
		ProfilePage::loadPageFromUserInfo(score);
		if (!m_ownProfile) return;

		auto menu = m_mainLayer->getChildByID("stats-menu");
		if (!menu) return;

		// The page can load twice, so clear out the old ones first.
		menu->removeChildByID("deserved-stars-label"_spr);
		menu->removeChildByID("deserved-stars-icon"_spr);

		auto label = CCLabelBMFont::create(ds::text(ds::total()).c_str(), "bigFont.fnt");
		label->setScale(.6f);
		label->setID("deserved-stars-label"_spr);
		menu->addChild(label);

		auto star = ds::star(20.f);
		star->setID("deserved-stars-icon"_spr);
		menu->addChild(star);
		menu->updateLayout();
	}
};