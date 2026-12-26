#include "Plan.hpp"
#include "PlanLayer.hpp"
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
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

// Puts a level on a path and says so.
static void addLevel(GJGameLevel* level, int path, int after, plan::Where where) {
	plan::add(path, after, where, level);
	Notification::create(fmt::format("Added to {}!", plan::PATHS[path]), NotificationIcon::Success)->show();
	plan::claimExp();
}

// Asks which level the new one should go after, then which side. Shows 4 choices at a time.
class ChooseSpotPopup : public Popup {
protected:
	static constexpr int PER_PAGE = 4;

	Ref<GJGameLevel> m_level;
	int m_path = 0;
	int m_page = 0;
	CCMenu* m_choices = nullptr;
	CCMenuItemSpriteExtra* m_back = nullptr;
	CCMenuItemSpriteExtra* m_next = nullptr;

	bool init(GJGameLevel* level, int path) {
		if (!Popup::init(340, 220)) return false;
		m_level = level;
		m_path = path;
		this->setTitle("After which level?");

		m_choices = CCMenu::create();
		m_choices->setPosition({ 0, 0 });
		m_mainLayer->addChild(m_choices);

		auto arrows = CCMenu::create();
		arrows->setPosition({ 0, 0 });
		m_mainLayer->addChild(arrows);

		m_back = CCMenuItemExt::createSpriteExtra(
			CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png"), [this](auto) { this->showPage(m_page - 1); }
		);
		m_back->setPosition({ 26, 100 });
		arrows->addChild(m_back);

		auto nextPicture = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		nextPicture->setFlipX(true);
		m_next = CCMenuItemExt::createSpriteExtra(nextPicture, [this](auto) { this->showPage(m_page + 1); });
		m_next->setPosition({ 314, 100 });
		arrows->addChild(m_next);

		this->showPage(0);
		return true;
	}

	void showPage(int page) {
		m_page = page;
		m_choices->removeAllChildren();
		this->setTitle("After which level?");

		// Choice 0 is the start of the path, choice 1 is after the first level, and so on.
		auto& levels = plan::levels(m_path);
		int choices = levels.size() + 1;
		for (int row = 0; row < PER_PAGE; row++) {
			int spot = page * PER_PAGE + row;
			if (spot >= choices) break;

			auto text = spot == 0 ? std::string("Put it first") : fmt::format("{}. {}", spot, levels[spot - 1].name);
			auto picture = ButtonSprite::create(text.c_str(), "goldFont.fnt", spot == 0 ? "GJ_button_02.png" : "GJ_button_01.png");
			picture->setScale(std::min(.75f, 230 / picture->getContentSize().width));
			auto button = CCMenuItemExt::createSpriteExtra(picture, [this, spot](auto) {
				// Next frame, because this deletes the button that was just clicked.
				Loader::get()->queueInMainThread([self = Ref(this), spot] { self->chooseLevel(spot); });
			});
			button->setPosition({ 170, 160.f - row * 36 });
			m_choices->addChild(button);
		}

		m_back->setVisible(page > 0);
		m_next->setVisible((page + 1) * PER_PAGE < choices);
	}

	void chooseLevel(int spot) {
		auto& levels = plan::levels(m_path);
		if (spot == 0 || spot > static_cast<int>(levels.size())) this->finish(0, plan::Where::Between);
		else this->showSides(levels[spot - 1]);
	}

	// Left and right make a new branch. In between goes before the levels that are already there.
	void showSides(const plan::PlanLevel& level) {
		m_choices->removeAllChildren();
		m_back->setVisible(false);
		m_next->setVisible(false);
		this->setTitle("Which side?");

		auto name = CCLabelBMFont::create(fmt::format("Next to {}", level.name).c_str(), "bigFont.fnt");
		name->limitLabelWidth(280, .45f, .1f);
		name->setPosition({ 170, 155 });
		m_choices->addChild(name);

		auto addButton = [&](const char* text, const char* background, CCPoint position, plan::Where where) {
			auto picture = ButtonSprite::create(text, "goldFont.fnt", background);
			picture->setScale(.8f);
			auto button = CCMenuItemExt::createSpriteExtra(picture, [this, after = level.id, where](auto) { this->finish(after, where); });
			button->setPosition(position);
			m_choices->addChild(button);
		};
		addButton("< Left", "GJ_button_01.png", { 95, 110 }, plan::Where::Left);
		addButton("Right >", "GJ_button_01.png", { 245, 110 }, plan::Where::Right);
		if (plan::hasLevelsAfter(level.id, level.general)) {
			addButton("In between", "GJ_button_02.png", { 170, 60 }, plan::Where::Between);
		}
	}

	void finish(int after, plan::Where where) {
		addLevel(m_level, m_path, after, where);
		this->onClose(nullptr);
	}

public:
	static ChooseSpotPopup* create(GJGameLevel* level, int path) {
		auto popup = new ChooseSpotPopup();
		if (popup->init(level, path)) {
			popup->autorelease();
			return popup;
		}
		delete popup;
		return nullptr;
	}
};

// Asks where on a path a level should go. An empty path has nothing to go after, so just add it.
static void askSpot(GJGameLevel* level, int path) {
	if (plan::levels(path).empty()) addLevel(level, path, 0, plan::Where::Between);
	else ChooseSpotPopup::create(level, path)->show();
}

// Asks which path of the Specific map a level should go on.
class ChoosePathPopup : public Popup {
protected:
	Ref<GJGameLevel> m_level;

	bool init(GJGameLevel* level) {
		if (!Popup::init(300, 190)) return false;
		m_level = level;
		this->setTitle("Choose this level?");

		auto text = CCLabelBMFont::create(
			fmt::format("What path should {} go on?", std::string(level->m_levelName)).c_str(), "bigFont.fnt"
		);
		text->limitLabelWidth(260, .4f, .1f);
		text->setPosition({ 150, 145 });
		m_mainLayer->addChild(text);

		auto menu = CCMenu::create();
		menu->setPosition({ 0, 0 });
		m_mainLayer->addChild(menu);

		for (int path = 0; path < plan::GENERAL; path++) {
			auto picture = ButtonSprite::create(plan::PATHS[path]);
			picture->setScale(.8f);
			auto button = CCMenuItemExt::createSpriteExtra(picture, [this, path](auto) { this->choose(path); });
			button->setPosition({ 150, 112.f - path * 36 });
			menu->addChild(button);
		}
		return true;
	}

	void choose(int path) {
		askSpot(m_level, path);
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

// Asks if you want to take a level out of one of the maps.
static void askToTakeOut(int id, bool general) {
	createQuickPopup("Level Plan", fmt::format(
		"This level is in <cy>{}</c>. Do you want to take it out?", plan::PATHS[plan::pathOf(id, general)]
	), "Keep it", "Take out", [id, general](auto, bool remove) {
		if (!remove) return;
		plan::remove(id, general);
		Notification::create("Taken out of Level Plan", NotificationIcon::Success)->show();
	});
}

// Asks which map a level should go on. This comes before the other questions.
// The level can be on both maps, and picking one it's already on asks to take it out.
class ChooseMapPopup : public Popup {
protected:
	Ref<GJGameLevel> m_level;

	bool init(GJGameLevel* level) {
		if (!Popup::init(300, 150)) return false;
		m_level = level;
		this->setTitle("General or Specific?");

		auto text = CCLabelBMFont::create(
			fmt::format("Where should {} go?", std::string(level->m_levelName)).c_str(), "bigFont.fnt"
		);
		text->limitLabelWidth(260, .4f, .1f);
		text->setPosition({ 150, 100 });
		m_mainLayer->addChild(text);

		auto menu = CCMenu::create();
		menu->setPosition({ 0, 0 });
		m_mainLayer->addChild(menu);
		auto addButton = [&](const char* name, const char* background, float x, bool general) {
			auto picture = ButtonSprite::create(name, "goldFont.fnt", background);
			picture->setScale(.8f);
			auto button = CCMenuItemExt::createSpriteExtra(picture, [this, general](auto) {
				int id = m_level->m_levelID.value();
				if (plan::find(id, general)) askToTakeOut(id, general);
				else if (general) askSpot(m_level, plan::GENERAL);
				else ChoosePathPopup::create(m_level)->show();
				this->onClose(nullptr);
			});
			button->setPosition({ x, 56 });
			menu->addChild(button);

			int path = plan::pathOf(m_level->m_levelID.value(), general);
			auto status = CCLabelBMFont::create(
				path == -1 ? "Not added yet" : general ? "Added" : fmt::format("Added to {}", plan::PATHS[path]).c_str(), "bigFont.fnt"
			);
			status->limitLabelWidth(125, .3f, .1f);
			status->setPosition({ x, 30 });
			status->setColor(path == -1 ? ccColor3B { 190, 200, 225 } : ccColor3B { 120, 255, 120 });
			m_mainLayer->addChild(status);
		};
		addButton("General", "GJ_button_01.png", 82, true);
		addButton("Specific", "GJ_button_02.png", 218, false);
		return true;
	}

public:
	static ChooseMapPopup* create(GJGameLevel* level) {
		auto popup = new ChooseMapPopup();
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

// Choosing a level in the search: View adds it to the map.
class $modify(LPLevelCell, LevelCell) {
	void onClick(CCObject* sender) {
		auto map = PlanLayer::getPicking();
		if (map && m_level) map->pick(m_level);
		else LevelCell::onClick(sender);
	}
};

// Going back from the search returns to the map.
class $modify(LPSearchLayer, LevelSearchLayer) {
	void onBack(CCObject* sender) {
		if (auto map = PlanLayer::getPicking()) map->returnFromSearch();
		else LevelSearchLayer::onBack(sender);
	}

	void keyBackClicked() {
		if (auto map = PlanLayer::getPicking()) map->returnFromSearch();
		else LevelSearchLayer::keyBackClicked();
	}
};

// Level pages: a button that puts the level on a path.
class $modify(LPLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;
		if (!plan::canEdit()) return true; // only the owner can add levels

		if (auto menu = this->getChildByID("left-side-menu")) {
			auto button = CCMenuItemSpriteExtra::create(planButtonPicture(), this, menu_selector(LPLevelInfoLayer::onChooseLevel));
			button->setID("level-plan-button"_spr);
			menu->addChild(button);
			menu->updateLayout();
		}
		return true;
	}

	void onChooseLevel(CCObject*) {
		ChooseMapPopup::create(m_level)->show();
	}
};

// Beating a level: say when it unlocks more levels.
class $modify(LPStats, GameStatsManager) {
	void completedLevel(GJGameLevel* level) {
		auto locked = plan::lockedLevels();
		GameStatsManager::completedLevel(level);

		std::vector<std::string> unlocked;
		for (auto [id, general] : locked) {
			auto planned = plan::find(id, general);
			if (!planned || !plan::isUnlocked(*planned)) continue;
			// A level on both maps only needs to be in the message once.
			if (std::ranges::find(unlocked, planned->name) == unlocked.end()) unlocked.push_back(planned->name);
		}
		if (unlocked.empty()) return;
		Notification::create(fmt::format("Unlocked {}!", fmt::join(unlocked, " and ")), NotificationIcon::Success, 3.f)->show();
	}
};
// Beating a level in the plan gives 1 exp for each star.
class $modify(LPPlayLayer, PlayLayer) {
	void levelComplete() {
		PlayLayer::levelComplete();

		// Practice mode, start positions and levels in your own editor don't count.
		if (m_isPracticeMode || m_isTestMode) return;
		if (m_level->m_levelType == GJLevelType::Editor || m_level->m_levelType == GJLevelType::Main) return;

		int amount = plan::earnExp(m_level);
		if (amount > 0) Notification::create(fmt::format("+{} Level Plan Exp!", amount), NotificationIcon::Success, 2.5f)->show();
	}
};