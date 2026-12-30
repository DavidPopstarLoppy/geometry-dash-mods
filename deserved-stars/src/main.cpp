#include "DeservedStars.hpp"
#include <arcticwoof.currency-reward-api/API.hpp>
#include <capeling.garage-stats-menu/stats_api.hpp>
#include <Geode/modify/CurrencyRewardLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>

using namespace geode::prelude;

// The amount from the level that was just beaten.
static double s_lastReward = 0;

// Rounds to the nearest whole number, for the garage and profile. The real total
// keeps its decimals: 0.5 shows as 1 but is still 0.5.
static int rounded(double amount) {
	// Tidy to 2 decimals first, so a tiny maths error can't turn 0.5 into 0.4999.
	return static_cast<int>(std::round(std::round(amount * 100) / 100));
}

// What the flying star counter should show.
struct StarCounter {
	double start = 0; // your exact total before these stars
	double added = 0; // the exact amount you just got
	int flying = 0;   // how many little stars fly in
};
static StarCounter s_counter;

// Gets the flying star animation ready. At least 1 star always flies, but
// the numbers on screen show the exact amount (see DSRewardLayer below).
static bool lineUpStars(double amount) {
	auto reward = arcticwoof::CurrencyQueue::createWithSprite(ds::star(30.f), "deserved-stars"_spr, true);
	if (!reward) return false;

	s_counter = { ds::total() - amount, amount, std::max(rounded(amount), 1) };
	reward->setFlyingCurrencySprite(CCSprite::create("deserved-star-small.png"_spr));
	reward->setValue(0);
	reward->setCount(s_counter.flying);
	reward->setColor({ 255, 225, 80 });
	return true;
}

// The counter in the corner: Currency Reward API can only count whole stars
// (0, 1, 2...), so we swap in the exact numbers, like "+0.5" and "970.5".
class $modify(DSRewardLayer, CurrencyRewardLayer) {
	struct Fields {
		bool searched = false;
		CCLabelBMFont* total = nullptr;
		CCLabelBMFont* plus = nullptr;
		StarCounter counter;
		std::string shown;
	};

	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("CurrencyRewardLayer::update", "arcticwoof.currency-reward-api");
	}

	// Finds the number next to our star.
	void findCounter() {
		if (s_counter.flying <= 0 || !m_mainNode) return;

		auto texture = CCTextureCache::get()->addImage("deserved-star.png"_spr, false);
		CCNode* star = nullptr;
		for (auto child : CCArrayExt<CCNode*>(m_mainNode->getChildren())) {
			auto sprite = typeinfo_cast<CCSprite*>(child);
			if (sprite && sprite->getTexture() == texture) star = sprite;
		}
		if (!star) return;

		// Each currency has its own row, so ours is the closest one up or down.
		float closest = 20.f;
		for (auto child : CCArrayExt<CCNode*>(m_mainNode->getChildren())) {
			auto label = typeinfo_cast<CCLabelBMFont*>(child);
			if (!label) continue;
			float middle = label->getPositionY() - label->getScaledContentSize().height / 2;
			float distance = std::abs(middle - star->getPositionY());
			if (distance < closest) {
				closest = distance;
				m_fields->total = label;
			}
		}
		if (!m_fields->total) return;

		m_fields->counter = s_counter;
		s_counter = {};

		auto plus = CCLabelBMFont::create(("+" + ds::text(m_fields->counter.added)).c_str(), "bigFont.fnt");
		plus->setAnchorPoint({ 1.f, 1.f });
		plus->setScale(.45f);
		plus->setColor({ 120, 255, 120 });
		m_mainNode->addChild(plus, 10);
		m_fields->plus = plus;
	}

	void update(float dt) {
		CurrencyRewardLayer::update(dt);

		if (!m_fields->searched) {
			m_fields->searched = true;
			this->findCounter();
		}
		auto label = m_fields->total;
		if (!label || m_fields->shown == label->getString()) return;

		// The number changed, so work out how many little stars have landed.
		std::string digits;
		for (char c : std::string(label->getString())) {
			if (c >= '0' && c <= '9') digits += c;
		}
		auto& counter = m_fields->counter;
		int landed = std::min(numFromString<int>(digits).unwrapOr(0), counter.flying);

		m_fields->shown = ds::text(counter.start + counter.added * landed / counter.flying);
		label->setString(m_fields->shown.c_str());
		m_fields->plus->setPosition(label->getPosition() - CCPoint { label->getScaledContentSize().width + 8.f, 3.f });
	}
};
// Beating a level: give out the Deserved Stars.
static void giveStars(GJGameLevel* level) {
	auto amount = ds::award(level);
	// The level complete screen will show these.
	if (amount > 0 && lineUpStars(amount)) s_lastReward = amount;
}

class $modify(DSStats, GameStatsManager) {
	void completedLevel(GJGameLevel* level) {
		GameStatsManager::completedLevel(level);
		giveStars(level);
	}
};

// Dying with a new best: give out part of the stars.
class $modify(DSPlayLayer, PlayLayer) {
	// In case the game doesn't count an unrated level above. This can't pay twice.
	void levelComplete() {
		PlayLayer::levelComplete();
		if (!m_isPracticeMode && !m_isTestMode) giveStars(m_level);
	}

	void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
		auto amount = ds::award(m_level);
		if (amount > 0) lineUpStars(amount);

		PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);

		// If the game had no orbs or diamonds to show, our stars are still waiting.
		if (amount > 0 && arcticwoof::CurrencyQueue::getID("deserved-stars"_spr)) {
			arcticwoof::CurrencyQueue::createEmptyLayer(CCDirector::get()->getWinSize() / 2.f);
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

// Main menu: count your levels each time it opens.
class $modify(DSMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		ds::countLevels();
		return true;
	}
};

// The garage's stats list can shorten big numbers (like 1.05K), so once it
// has made our row we swap in the whole number.
static void showRoundedTotal(CCNode* star) {
	auto row = star->getParent();
	if (!row) return;
	for (auto child : CCArrayExt<CCNode*>(row->getChildren())) {
		if (auto label = typeinfo_cast<Label*>(child)) {
			label->setString(fmt::to_string(rounded(ds::total())).c_str());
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
			Loader::get()->queueInMainThread([star = Ref<CCNode>(star)] { showRoundedTotal(star); });
			return star;
		}, rounded(ds::total()), .375f);

		return GJGarageLayer::init();
	}
};
// Level page: shows how many DS the level gives.
class $modify(DSLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;

		auto amount = ds::worth(level);
		auto menu = this->getChildByID("left-side-menu");
		if (!ds::isRated(level) || !menu) return true;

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
		if (m_level->isPlatformer()) {
			FLAlertLayer::create("Deserved Stars", "<cy>Platformer levels</c> don't give any Deserved Stars.", "OK")->show();
			return;
		}
		FLAlertLayer::create("Deserved Stars", fmt::format(
			"This level gives <cy>{} Deserved Stars</c>.\nYou have <cg>{}</c> of them so far!",
			ds::text(ds::worth(m_level)), ds::text(ds::earnedFrom(m_level))
		), "OK")->show();
	}
};

// Your own profile: adds your rounded total next to your stars.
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

		auto label = CCLabelBMFont::create(fmt::to_string(rounded(ds::total())).c_str(), "bigFont.fnt");
		label->setScale(.6f);
		label->setID("deserved-stars-label"_spr);
		menu->addChild(label);

		auto star = ds::star(20.f);
		star->setID("deserved-stars-icon"_spr);
		menu->addChild(star);
		menu->updateLayout();
	}
};