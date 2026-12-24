#include "Plan.hpp"
#include "PlanLayer.hpp"
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/ui/Popup.hpp>

using namespace geode::prelude;

// The Level Plan icon with its name underneath.
static CCNode* planButtonPicture() {
	auto picture = CCNode::create();
	picture->setContentSize({ 44, 48 });
	picture->setAnchorPoint({ .5f, .5f });

	auto icon = CCSprite::create("plan-icon.png"_spr);
	icon->setScale(38 / icon->getContentSize().width);
	icon->setPosition({ 22, 29 });
	picture->addChild(icon);

	auto name = CCLabelBMFont::create("Level Plan", "bigFont.fnt");
	name->limitLabelWidth(44, .4f, .1f);
	name->setPosition({ 22, 5 });
	picture->addChild(name);
	return picture;
}

// Asks which path a level should go on.
class ChoosePathPopup : public Popup {
protected:
	Ref<GJGameLevel> m_level;

	bool init(GJGameLevel* level) {
		if (!Popup::init(300, 190)) return false;
		m_level = level;
		this->setTitle("Choose this level?");

		auto text = CCLabelBMFont::create(
			fmt::format("Where should {} go?", std::string(level->m_levelName)).c_str(), "bigFont.fnt"
		);
		text->limitLabelWidth(260, .4f, .1f);
		text->setPosition({ 150, 145 });
		m_mainLayer->addChild(text);

		auto menu = CCMenu::create();
		menu->setPosition({ 0, 0 });
		m_mainLayer->addChild(menu);

		for (int path = 0; path < static_cast<int>(plan::PATHS.size()); path++) {
			auto picture = ButtonSprite::create(plan::PATHS[path]);
			picture->setScale(.8f);
			auto button = CCMenuItemExt::createSpriteExtra(picture, [this, path](auto) { this->choose(path); });
			button->setPosition({ 150, 112.f - path * 36 });
			menu->addChild(button);
		}
		return true;
	}

	void choose(int path) {
		plan::add(path, m_level->m_levelID.value(), m_level->m_levelName);
		Notification::create(fmt::format("Added to {}!", plan::PATHS[path]), NotificationIcon::Success)->show();
		this->onClose(nullptr);
	}

public:
	static ChoosePathPopup* create(GJGameLevel* level) {
		auto popup = new ChoosePathPopup();
		if (popup->init(level)) {
			popup->autorelease();
			return popup;
		}
		delete popup;
		return nullptr;
	}
};

// The create menu: a button that opens Level Plan.
class $modify(LPCreatorLayer, CreatorLayer) {
	bool init() {
		if (!CreatorLayer::init()) return false;

		if (auto menu = this->getChildByID("bottom-left-menu")) {
			auto button = CCMenuItemSpriteExtra::create(planButtonPicture(), this, menu_selector(LPCreatorLayer::onLevelPlan));
			button->setID("level-plan-button"_spr);
			menu->addChild(button);
			menu->updateLayout();
		}
		return true;
	}

	void onLevelPlan(CCObject*) {
		switchToScene(PlanLayer::create());
	}
};

// Level pages: a button that puts the level on a path.
class $modify(LPLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;

		if (auto menu = this->getChildByID("left-side-menu")) {
			auto button = CCMenuItemSpriteExtra::create(planButtonPicture(), this, menu_selector(LPLevelInfoLayer::onChooseLevel));
			button->setID("level-plan-button"_spr);
			menu->addChild(button);
			menu->updateLayout();
		}
		return true;
	}

	void onChooseLevel(CCObject*) {
		int id = m_level->m_levelID.value();
		int path = plan::pathOf(id);
		if (path == -1) {
			ChoosePathPopup::create(m_level)->show();
			return;
		}

		createQuickPopup("Level Plan", fmt::format(
			"This level is in <cy>{}</c>. Do you want to take it out?", plan::PATHS[path]
		), "Keep it", "Take out", [id](auto, bool remove) {
			if (!remove) return;
			plan::remove(id);
			Notification::create("Taken out of Level Plan", NotificationIcon::Success)->show();
		});
	}
};

// Beating a level: say when it unlocks the next one.
class $modify(LPStats, GameStatsManager) {
	void completedLevel(GJGameLevel* level) {
		int id = level->m_levelID.value();
		int path = level->m_levelType == GJLevelType::Main ? -1 : plan::pathOf(id);
		bool wasBeaten = path != -1 && plan::isBeaten(id);
		if (path != -1) {
			// If you skipped it, the next level was unlocked already.
			for (auto& planned : plan::levels(path)) {
				if (planned.id == id && planned.skipped) wasBeaten = true;
			}
		}

		GameStatsManager::completedLevel(level);
		if (path == -1 || wasBeaten || !plan::isBeaten(id)) return;

		auto& levels = plan::levels(path);
		for (int spot = 1; spot < static_cast<int>(levels.size()); spot++) {
			if (levels[spot - 1].id == id && plan::isUnlocked(path, spot)) {
				Notification::create(fmt::format("Unlocked {}!", levels[spot].name), NotificationIcon::Success, 3.f)->show();
			}
		}
	}
};