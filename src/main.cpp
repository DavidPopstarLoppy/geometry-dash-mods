#include "DeservedStars.hpp"
#include <arcticwoof.currency-reward-api/API.hpp>
#include <capeling.garage-stats-menu/stats_api.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

// The amount from the level that was just beaten.
static double s_lastReward = 0;

// Beating a level: give out the Deserved Stars.
class $modify(DSStats, GameStatsManager) {
	void completedLevel(GJGameLevel* level) {
		GameStatsManager::completedLevel(level);

		auto amount = ds::award(level);
		if (amount <= 0) return;

		// Line the stars up for the level complete screen. The animation
		// only counts in whole numbers, so round the totals down.
		int after = static_cast<int>(ds::total());
		int before = static_cast<int>(ds::total() - amount);
		if (auto reward = arcticwoof::CurrencyQueue::createWithSprite(ds::star(30.f), "deserved-stars"_spr, true)) {
			reward->setFlyingCurrencySprite(CCSprite::create("deserved-star-small.png"_spr));
			reward->setValue(before);
			reward->setCount(after - before);
			reward->setColor({ 255, 225, 80 });
			s_lastReward = amount;
		}
	}
};

// Level complete screen: Currency Reward API plays the star animation,
// then we fix the text so it shows the exact amount (like +13.5).
class $modify(DSEndLevelLayer, EndLevelLayer) {
	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("EndLevelLayer::playEndEffect", "arcticwoof.currency-reward-api");
	}

	void playEndEffect() {
		EndLevelLayer::playEndEffect();
		if (s_lastReward <= 0) return;

		auto column = m_mainLayer->getChildByID("currency-reward-column");
		if (!column) return;

		auto texture = CCTextureCache::get()->addImage("deserved-star.png"_spr, false);
		for (auto row : CCArrayExt<CCNode*>(column->getChildren())) {
			auto content = row->getChildByType<CCNode>(0);
			if (!content) continue;
			auto star = content->getChildByType<CCSprite>(0);
			auto label = content->getChildByType<Label>(0);
			if (!star || !label || star->getTexture() != texture) continue;

			label->setString(("+" + ds::text(s_lastReward)).c_str());
			s_lastReward = 0;
			return;
		}
	}
};

// Main menu: count beaten levels each time it opens.
class $modify(DSMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		ds::countBeatenLevels();
		return true;
	}
};

// The garage's stats list only takes whole numbers, so once it has made
// our row we swap in the exact total (like 975.5).
static void showExactTotal(CCNode* star) {
	auto row = star->getParent();
	if (!row) return;
	for (auto child : CCArrayExt<CCNode*>(row->getChildren())) {
		if (auto label = typeinfo_cast<Label*>(child)) {
			label->setString(ds::text(ds::total()).c_str());
			row->updateLayout();
			return;
		}
	}
}

// Garage: adds your total to the list of stats in the top right.
class $modify(DSGarageLayer, GJGarageLayer) {
	bool init() {
		stats_api::registerStatItem("deserved-stars"_spr, []() -> CCNode* {
			auto star = ds::star(15.f);
			Loader::get()->queueInMainThread([star = Ref<CCNode>(star)] { showExactTotal(star); });
			return star;
		}, static_cast<int>(ds::total()), .375f);

		return GJGarageLayer::init();
	}
};
// Level page: shows how many DS the level gives.
class $modify(DSLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;

		auto amount = ds::worth(level);
		auto menu = this->getChildByID("left-side-menu");
		if (level->m_stars.value() <= 0 || !menu) return true;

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