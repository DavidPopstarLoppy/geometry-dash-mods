#include "Farm.hpp"
#include "FarmLayer.hpp"
#include <Geode/modify/LevelPage.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// The "Coming Soon!" page after the main levels becomes the farm.
class $modify(LFLevelPage, LevelPage) {
	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("LevelPage::updateDynamicPage", "geode.node-ids");
	}

	void updateDynamicPage(GJGameLevel* level) {
		LevelPage::updateDynamicPage(level);

		// -2 is The Tower, and real levels are above 0.
		int id = level->m_levelID.value();
		if (id > 0 || id == -2) return;

		// The game can update the same page twice, so don't add a second island.
		if (this->getChildByID("farm-menu"_spr)) return;

		auto label = typeinfo_cast<CCLabelBMFont*>(this->getChildByID("coming-soon-label"));
		if (!label) return;

		auto middle = label->getPosition();
		label->setString("Level FARMing");
		label->setPosition(middle - CCPoint { 0, 58 });

		auto menu = CCMenu::create();
		menu->setID("farm-menu"_spr);
		menu->setPosition(middle + CCPoint { 0, 22 });
		this->addChild(menu, 5);

		auto button = CCMenuItemSpriteExtra::create(
			farm::picture("farm-island", 130), this, menu_selector(LFLevelPage::onFarm)
		);
		button->setID("farm-button"_spr);
		menu->addChild(button);

		// The game reuses pages, and clears everything on this list when it does.
		m_dynamicObjects->addObject(menu);
	}

	void onFarm(CCObject*) {
		switchToScene(FarmLayer::create());
	}
};

// Autos are the 1-star levels. Stereo Madness gives 1 star too, but it's not an auto!
static bool isAuto(GJGameLevel* level) {
	if (level->m_levelType == GJLevelType::Main) return false;
	return level->m_autoLevel || level->m_stars.value() == 1;
}

// Rated levels give stars or moons. The main levels count as rated too.
static bool isRated(GJGameLevel* level) {
	return level->m_levelType == GJLevelType::Main || level->m_stars.value() > 0;
}

// Some main levels give 10 or more stars without being demons, so check those by ID:
// Clubstep, Theory of Everything 2 and Deadlocked.
static bool isDemon(GJGameLevel* level) {
	if (level->m_levelType == GJLevelType::Main) {
		int id = level->m_levelID.value();
		return id == 14 || id == 18 || id == 20;
	}
	return level->m_stars.value() >= 10;
}

// Beating a rated level makes your plants grow.
class $modify(LFPlayLayer, PlayLayer) {
	void levelComplete() {
		PlayLayer::levelComplete();

		// Practice mode, start positions and levels in your own editor don't count.
		if (m_isPracticeMode || m_isTestMode) return;
		if (m_level->m_levelType == GJLevelType::Editor || isAuto(m_level) || !isRated(m_level)) return;

		bool demon = isDemon(m_level);
		auto growth = farm::levelBeaten(m_level->m_levelID.value(), demon);
		if (growth.gotWater) {
			Notification::create("You can water a plant!", farm::picture("watering-can", 20), 2.f)->show();
		}
		if (growth.ready > 0) {
			Notification::create("Your plants are ready to harvest!", farm::picture(farm::CROPS[growth.readyCrop].item, 18), 2.5f)->show();
		}
		else if (growth.growing > 0) {
			Notification::create(demon ? "Demon! Your plants grew 2 times!" : "Your plants grew!", farm::picture(farm::CROPS[growth.growingCrop].item, 18), 2.f)->show();
		}
	}
};