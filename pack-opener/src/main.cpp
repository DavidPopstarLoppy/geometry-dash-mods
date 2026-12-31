#include "Battle.hpp"
#include "Bonus.hpp"
#include "Dojo.hpp"
#include "Packs.hpp"
#include "PacksLayer.hpp"
#include <Geode/modify/ChallengesPage.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Where something is on the screen, measured from inside another node.
static CCRect rectInside(CCNode* space, CCNode* node) {
	auto box = node->boundingBox();
	auto low = space->convertToNodeSpace(node->getParent()->convertToWorldSpace(box.origin));
	auto high = space->convertToNodeSpace(node->getParent()->convertToWorldSpace({ box.getMaxX(), box.getMaxY() }));
	return { low.x, low.y, high.x - low.x, high.y - low.y };
}

// The create menu: a Packs button to the right of Level Plan.
class $modify(POCreatorLayer, CreatorLayer) {
	bool init() {
		if (!CreatorLayer::init()) return false;
		bonus::countExtras();

		auto picture = CCNode::create();
		picture->setContentSize({ 44, 48 });
		picture->setAnchorPoint({ .5f, .5f });
		auto icon = CCSprite::create("packs-icon.png"_spr);
		icon->setScale(40 / icon->getContentSize().width);
		icon->setPosition({ 22, 29 });
		picture->addChild(icon);
		auto name = CCLabelBMFont::create("Packs", "bigFont.fnt");
		name->limitLabelWidth(44, .4f, .1f);
		name->setPosition({ 22, 5 });
		picture->addChild(name);

		auto menu = CCMenu::create();
		menu->setID("packs-menu"_spr);
		menu->setPosition({ 72, 30 });
		this->addChild(menu, 2);
		auto button = CCMenuItemSpriteExtra::create(picture, this, menu_selector(POCreatorLayer::onPacks));
		button->setID("packs-button"_spr);
		menu->addChild(button);

		// Wait a frame, so every mod has finished moving its buttons.
		Loader::get()->queueInMainThread([self = Ref(this)] { self->placeButton(); });
		return true;
	}

	void placeButton() {
		auto menu = this->getChildByID("packs-menu"_spr);
		if (!menu) return;
		if (auto plan = this->getChildByIDRecursive("davidpopstarloppy.level-plan/level-plan-button")) {
			auto rect = rectInside(this, plan);
			menu->setPosition({ rect.getMaxX() + 25, rect.getMidY() });
		}

		// If a big button is in the way, shrink the big buttons a little. They stay in the middle.
		auto big = this->getChildByID("creator-buttons-menu");
		if (!big) return;
		auto center = menu->getPosition();
		CCRect mine(center.x - 22, center.y - 24, 44, 48);
		auto blocked = [&] {
			for (auto child : CCArrayExt<CCNode*>(big->getChildren())) {
				if (child->isVisible() && rectInside(this, child).intersectsRect(mine)) return true;
			}
			return false;
		};
		for (int i = 0; i < 8 && blocked(); i++) big->setScale(big->getScale() * .98f);
	}

	void onPacks(CCObject*) {
		switchToScene(PacksLayer::create());
	}
};

// Check for new Mana Orbs, Map Coins and plants on the main menu too.
class $modify(POMenuLayer, MenuLayer) {
	bool init() {
		if (!MenuLayer::init()) return false;
		bonus::countExtras();
		return true;
	}
};

// Claiming a quest gives you Pack Score.
class $modify(POChallengesPage, ChallengesPage) {
	void claimItem(ChallengeNode* node, GJChallengeItem* item, CCPoint position) {
		if (!item) return ChallengesPage::claimItem(node, item, position);
		// Claiming can swap this quest for a new one, so hold on to it and read its diamonds first.
		Ref<GJChallengeItem> quest = item;
		int diamonds = item->m_reward.value();
		auto stats = GameStatsManager::get();
		bool before = stats->hasCompletedChallenge(quest);

		ChallengesPage::claimItem(node, item, position);

		// Only pay if this click is what claimed it.
		int score = bonus::forQuest(diamonds);
		if (before || score <= 0 || !stats->hasCompletedChallenge(quest)) return;
		auto got = packs::text(bonus::earn(score));
		log::info("Claimed a {} diamond quest: +{} Pack Score", diamonds, got);
		auto icon = CCSprite::create("packs-icon.png"_spr);
		icon->setScale(20 / icon->getContentSize().width);
		Notification::create(fmt::format("+{} Pack Score ({} diamond quest)", got, diamonds), icon, 2.5f)->show();
	}
};

// Beating a level gives you Pack Score.
class $modify(POPlayLayer, PlayLayer) {
	void levelComplete() {
		// Check these first, because beating the level changes them.
		bool beatenBefore = bonus::beatenBefore(m_level);
		Ref<GJMapPack> gauntlet = bonus::unfinishedGauntlet(m_level);
		PlayLayer::levelComplete();

		// Practice mode, start positions and levels in your own editor don't count.
		if (m_isPracticeMode || m_isTestMode || m_level->m_levelType == GJLevelType::Editor) return;

		// Your battle team gets to attack.
		if (int attacks = bonus::attacks(m_level); attacks > 0) {
			battle::addAttacks(attacks);
			bool training = dojo::isTraining();
			bool demon = attacks > 1; // demons give 2 attacks
			dojo::train(demon ? 0 : 1, demon ? 1 : 0);
			bonus::remember(m_level, training);
			log::info("Beat {}: {} attacks, dojo {}", m_level->m_levelID.value(), attacks, training ? "trained" : "empty");
			if (battle::hasTeam()) Notification::create(
				attacks > 1 ? fmt::format("Demon! Your team can attack {} times!", attacks) : "Your team can attack!",
				NotificationIcon::Info, 2.f
			)->show();
		}

		// Each level only gives Pack Score the first time.
		if (beatenBefore) return;

		// Wait a frame, so the game and Deserved Stars have finished counting this level.
		Loader::get()->queueInMainThread([level = Ref(m_level), gauntlet] {
			auto reward = bonus::forLevel(level, gauntlet);
			if (reward.score <= 0) return;
			for (auto& reason : bonus::timesReasons()) reward.reasons.push_back(reason);
			double got = bonus::earn(reward.score);

			auto message = fmt::format("+{} Pack Score", packs::text(got));
			if (!reward.reasons.empty()) message += fmt::format(" ({})", fmt::join(reward.reasons, ", "));
			if (packs::canOpen()) message += ". You can open a pack!";

			auto icon = CCSprite::create("packs-icon.png"_spr);
			icon->setScale(20 / icon->getContentSize().width);
			Notification::create(message, icon, 3.f)->show();
		});
	}
};