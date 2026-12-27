#include "Face.hpp"
#include <Geode/binding/GJDifficultySprite.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelBrowserLayer.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>

using namespace geode::prelude;
using plan::PlanLevel;

bool face::isPopupOpen() {
	auto scene = CCDirector::get()->getRunningScene();
	return !scene || scene->getChildByType<FLAlertLayer>(0);
}

// If you have the More Difficulties mod by Uproxide, some levels get one of its faces.
// This follows the same rules as that mod, and its settings. Gives back nullptr for a normal face.
static CCSprite* moreDifficultiesFace(const PlanLevel& level) {
	auto mod = Loader::get()->getLoadedMod("uproxide.more_difficulties");
	if (!mod) return nullptr;

	std::string name;
	int stars = level.stars > 0 ? level.stars : level.requested;
	if (level.id == 79669868) name = "CP"; // these two levels have their own faces
	else if (level.id == 137147681) name = "YO";
	else if ((stars == 4 && mod->getSavedValue<bool>("casual", true))
		|| (stars == 7 && mod->getSavedValue<bool>("tough", true))
		|| (stars == 9 && mod->getSavedValue<bool>("cruel", true))) {
		name = fmt::format("0{}", stars);
		bool legacy = mod->getSettingValue<bool>("legacy-difficulties");
		bool godlike = mod->getSettingValue<bool>("godlike-faces");
		if (legacy && !godlike) name += "_Legacy";
		else if (godlike && !legacy && level.glow == 3) name += "_Legendary";
		else if (godlike && !legacy && level.glow == 4) name += "_Mythic";
	}
	else return nullptr;

	auto frame = CCSpriteFrameCache::get()->spriteFrameByName(
		fmt::format("uproxide.more_difficulties/MD_Difficulty{}.png", name).c_str()
	);
	return frame ? CCSprite::createWithSpriteFrame(frame) : nullptr;
}

CCNode* face::create(const PlanLevel& level, bool unlocked) {
	auto face = GJDifficultySprite::create(level.face, GJDifficultyName::Short);
	face->setCascadeColorEnabled(true);
	face->updateFeatureState(static_cast<GJFeatureState>(level.glow));
	// Levels you can't play yet are darker, even if you've beaten them before.
	if (!unlocked) face->setColor({ 95, 95, 105 });
	// The picture has the word under the face, and some words are wider than others.
	// The round part is always 30 wide, so use that to make every face the same size.
	face->setScale(SIZE / 30);
	face->setPosition({ 0, -6.2f * face->getScale() }); // puts the round part in the middle

	auto box = CCNode::create();
	box->addChild(face);

	// Hide the normal face, but keep its glow.
	if (auto better = moreDifficultiesFace(level)) {
		better->setScale(face->getScale());
		better->setPosition(face->getPosition());
		better->setColor(face->getColor());
		box->addChild(better);
		face->setOpacity(0);
	}

	// Levels you can't play yet get a lock.
	if (!unlocked) {
		auto lock = CCSprite::createWithSpriteFrameName("GJLargeLock_001.png");
		lock->setScale(17 / lock->getContentSize().height);
		box->addChild(lock, 2);
	}

	// The star count, just under the word.
	if (level.stars > 0) {
		auto count = CCLabelBMFont::create(fmt::to_string(level.stars).c_str(), "bigFont.fnt");
		count->setScale(.25f);
		auto star = CCSprite::createWithSpriteFrameName(level.moons ? "GJ_moonsIcon_001.png" : "GJ_starsIcon_001.png");
		star->setScale(8 / star->getContentSize().width);

		// Keep the number and the star in the middle together.
		float width = count->getScaledContentSize().width;
		count->setPosition({ -4.5f, -26.5f });
		star->setPosition({ width / 2 + .5f, -26.5f });
		if (!unlocked) {
			count->setColor({ 150, 150, 160 });
			star->setColor({ 150, 150, 160 });
		}
		box->addChild(count, 1);
		box->addChild(star, 1);
	}
	return box;
}


CCNode* face::nameTag(const std::string& title, const std::string& status) {
	auto name = CCLabelBMFont::create(title.c_str(), "bigFont.fnt");
	name->limitLabelWidth(200, .45f, .1f);

	auto info = CCLabelBMFont::create(status.c_str(), "bigFont.fnt");
	info->setScale(.27f);
	info->setColor({ 190, 200, 225 });

	CCSize size(std::max(name->getScaledContentSize().width, info->getScaledContentSize().width) + 16, 32);
	auto tag = CCNode::create();
	tag->setContentSize(size);
	tag->setAnchorPoint({ .5f, .5f });

	auto back = CCScale9Sprite::create("square02b_001.png");
	back->setScale(.5f);
	back->setContentSize(size * 2);
	back->setPosition(size / 2);
	back->setColor({ 35, 40, 65 });
	back->setOpacity(235);
	tag->addChild(back);

	name->setPosition({ size.width / 2, 21 });
	tag->addChild(name);
	info->setPosition({ size.width / 2, 8 });
	tag->addChild(info);
	return tag;
}


void face::placeTag(CCNode* tag, CCPoint level, float zoom) {
	auto winSize = CCDirector::get()->getWinSize();
	auto size = tag->getContentSize();
	float gap = (SIZE / 2 + 7) * zoom + size.height / 2;
	float y = level.y + gap;
	if (y + size.height / 2 > winSize.height - 4) y = level.y - gap;
	tag->setPosition({ std::clamp(level.x, size.width / 2 + 4, winSize.width - size.width / 2 - 4), y });
}

void face::openPage(int levelID) {
	CCScene* scene;
	if (auto saved = GameLevelManager::get()->getSavedLevel(levelID)) {
		scene = LevelInfoLayer::scene(saved, false);
	}
	else {
		scene = LevelBrowserLayer::scene(GJSearchObject::create(SearchType::Search, fmt::to_string(levelID)));
	}
	CCDirector::get()->pushScene(CCTransitionFade::create(.5f, scene));
}
