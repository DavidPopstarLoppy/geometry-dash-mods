#include "PlanLayer.hpp"
#include <Geode/binding/GJDifficultySprite.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelBrowserLayer.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>
#include <Geode/ui/General.hpp>

using namespace geode::prelude;
using plan::PlanLevel;

static constexpr float FACE_SIZE = 24;
static constexpr int PATH_COUNT = plan::PATHS.size();

// TRY THIS: change the colours of the map!
static constexpr ccColor4B BACKGROUND = { 13, 15, 26, 255 };
static constexpr ccColor4F BEATEN = { .3f, 1, .25f, 1 };
static constexpr ccColor4F SKIPPED = { 1, .15f, .4f, 1 };
static constexpr ccColor4F OPEN_LINE = { .85f, .87f, .95f, 1 };
static constexpr ccColor4F LOCKED_LINE = { .27f, .29f, .38f, 1 };

static CCPoint point(places::Spot spot) {
	return { spot.x, spot.y };
}

static bool isPopupOpen() {
	auto scene = CCDirector::get()->getRunningScene();
	return !scene || scene->getChildByType<FLAlertLayer>(0);
}

PlanLayer* PlanLayer::create() {
	auto layer = new PlanLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

bool PlanLayer::init() {
	if (!CCLayer::init()) return false;
	auto winSize = CCDirector::get()->getWinSize();

	this->addChild(CCLayerColor::create(BACKGROUND), -2);

	m_map = CCNode::create();
	m_map->setPosition(winSize / 2);
	this->addChild(m_map);

	auto title = CCLabelBMFont::create("Level Plan", "goldFont.fnt");
	title->setPosition({ winSize.width / 2, winSize.height - 18 });
	title->setScale(.7f);
	this->addChild(title, 5);

	m_exp = CCLabelBMFont::create("", "bigFont.fnt");
	m_exp->setAnchorPoint({ 1, .5f });
	m_exp->setPosition({ winSize.width - 12, winSize.height - 18 });
	m_exp->setScale(.45f);
	m_exp->setColor({ 120, 230, 255 });
	this->addChild(m_exp, 5);

	addBackButton(this);

	this->setTouchEnabled(true);
	this->setMouseEnabled(true);
	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	this->scheduleUpdate();
	return true;
}

// Runs every time the screen opens, including when you come back from a level.
void PlanLayer::onEnter() {
	CCLayer::onEnter();
	plan::updateFaces();
	m_exp->setString(fmt::format("Level Plan Exp: {}", plan::exp()).c_str());
	this->drawMap();
}

void PlanLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void PlanLayer::registerWithTouchDispatcher() {
	CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

bool PlanLayer::ccTouchBegan(CCTouch*, CCEvent*) {
	return true;
}

void PlanLayer::ccTouchMoved(CCTouch* touch, CCEvent*) {
	this->moveMap(touch->getDelta());
}

// Scroll up to zoom in, scroll down to zoom out.
bool PlanLayer::scrollWheel(float y, float) {
	if (isPopupOpen()) return false;

	// TRY THIS: these are the furthest you can zoom out and in.
	constexpr float smallest = .25f, biggest = 2.5f;

	auto mouse = getMousePos();
	auto spotUnderMouse = m_map->convertToNodeSpace(mouse);

	float zoom = std::pow(1.01f, -std::clamp(y, -30.f, 30.f));
	m_map->setScale(std::clamp(m_map->getScale() * zoom, smallest, biggest));

	// Zooming moves things, so slide the map back to keep the mouse on the same spot.
	this->moveMap(mouse - m_map->convertToWorldSpace(spotUnderMouse));
	return true;
}

void PlanLayer::moveMap(CCPoint amount) {
	// Stop you from getting lost: only go as far as the furthest level.
	float left = -100, right = 100, bottom = -100, top = 100;
	for (int path = 0; path < PATH_COUNT; path++) {
		for (auto& level : plan::levels(path)) {
			left = std::min(left, level.spot.x);
			right = std::max(right, level.spot.x);
			bottom = std::min(bottom, level.spot.y);
			top = std::max(top, level.spot.y);
		}
	}
	float zoom = m_map->getScale();
	auto middle = CCDirector::get()->getWinSize() / 2;
	auto position = m_map->getPosition() + amount;
	m_map->setPosition({
		std::clamp(position.x, middle.width - right * zoom, middle.width - left * zoom),
		std::clamp(position.y, middle.height - top * zoom, middle.height - bottom * zoom)
	});
}

void PlanLayer::drawMap() {
	m_map->removeAllChildren();
	if (m_nameTag) m_nameTag->removeFromParent();
	m_nameTag = nullptr;
	m_hovered = 0;

	auto lines = CCDrawNode::create();
	m_map->addChild(lines, 0);
	m_ring = CCDrawNode::create();
	m_map->addChild(m_ring, 1);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_map->addChild(menu, 2);

	for (int path = 0; path < PATH_COUNT; path++) this->drawPath(path, lines, menu);
}

void PlanLayer::drawPath(int path, CCDrawNode* lines, CCMenu* menu) {
	auto& start = places::start(path);
	auto title = CCLabelBMFont::create(plan::PATHS[path], "bigFont.fnt");
	title->setPosition(point(start.title));
	title->setScale(.35f);
	m_map->addChild(title, 3);

	auto& levels = plan::levels(path);

	// An empty path still shows where it starts.
	if (levels.empty()) {
		auto plus = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
		plus->setScale(FACE_SIZE / plus->getContentSize().width);
		auto button = CCMenuItemExt::createSpriteExtra(plus, [path](auto) {
			FLAlertLayer::create("Level Plan", fmt::format(
				"There are no levels in <cy>{}</c> yet! Open a level's page and press the <cg>Level Plan</c> button to add one.",
				plan::PATHS[path]
			), "OK")->show();
		});
		button->setPosition(point(start.first));
		menu->addChild(button);
		return;
	}

	// All the lines go first, so the rings are on top of them.
	for (auto& level : levels) {
		if (auto before = plan::find(path, level.after)) {
			lines->drawSegment(point(before->spot), point(level.spot), .8f, plan::isUnlocked(path, level) ? OPEN_LINE : LOCKED_LINE);
		}
	}

	auto dark = ccColor4F { BACKGROUND.r / 255.f, BACKGROUND.g / 255.f, BACKGROUND.b / 255.f, 1 };
	for (auto& level : levels) {
		auto position = point(level.spot);
		bool unlocked = plan::isUnlocked(path, level);

		// Green ring = beaten, pink ring = skipped.
		if (unlocked && plan::isBeaten(level.id)) lines->drawDot(position, FACE_SIZE / 2 + 5, BEATEN);
		else if (unlocked && level.skipped) lines->drawDot(position, FACE_SIZE / 2 + 5, SKIPPED);
		lines->drawDot(position, FACE_SIZE / 2 + 2, dark);

		auto face = GJDifficultySprite::create(level.face, GJDifficultyName::Short);
		face->setCascadeColorEnabled(true);
		face->updateFeatureState(static_cast<GJFeatureState>(level.glow));
		// Levels you can't play yet are darker.
		if (!unlocked) face->setColor({ 95, 95, 105 });
		face->setScale(FACE_SIZE / face->getContentSize().width);

		auto button = CCMenuItemExt::createSpriteExtra(face, [this, id = level.id](auto) { this->clickLevel(id); });
		button->setPosition(position);
		menu->addChild(button);
	}
}

int PlanLayer::levelUnderMouse() {
	auto mouse = m_map->convertToNodeSpace(getMousePos());
	for (int path = 0; path < PATH_COUNT; path++) {
		for (auto& level : plan::levels(path)) {
			if (ccpDistance(mouse, point(level.spot)) <= FACE_SIZE / 2 + 3) return level.id;
		}
	}
	return 0;
}

// Runs every frame: shows the name of the level under the mouse.
void PlanLayer::update(float) {
	int id = isPopupOpen() ? 0 : this->levelUnderMouse();
	int path = id == 0 ? -1 : plan::pathOf(id);
	auto level = path == -1 ? nullptr : plan::find(path, id);

	if (id != m_hovered) {
		m_hovered = id;
		m_ring->clear();
		if (m_nameTag) m_nameTag->removeFromParent();
		m_nameTag = nullptr;
		if (level) {
			m_ring->drawCircle(point(level->spot), FACE_SIZE / 2 + 5, { 0, 0, 0, 0 }, 1.5f, { 1, 1, 1, 1 }, 40);
			this->showNameTag(path, *level);
		}
	}

	// Keep the name just above the level, even if the map moves, but always on the screen.
	if (m_nameTag && level) {
		auto winSize = CCDirector::get()->getWinSize();
		auto size = m_nameTag->getContentSize();
		auto position = m_map->convertToWorldSpace(point(level->spot));
		float gap = (FACE_SIZE / 2 + 7) * m_map->getScale() + size.height / 2;
		float y = position.y + gap;
		if (y + size.height / 2 > winSize.height - 4) y = position.y - gap;
		m_nameTag->setPosition({ std::clamp(position.x, size.width / 2 + 4, winSize.width - size.width / 2 - 4), y });
	}
}

void PlanLayer::showNameTag(int path, const PlanLevel& level) {
	auto name = CCLabelBMFont::create(level.name.c_str(), "bigFont.fnt");
	name->limitLabelWidth(200, .45f, .1f);

	std::string status = "Ready to play";
	if (!plan::isUnlocked(path, level)) status = "Locked";
	else if (plan::isBeaten(level.id)) status = "Beaten";
	else if (level.skipped) status = "Skipped";
	if (level.stars > 0) status = fmt::format("{} {} - {}", level.stars, level.stars == 1 ? "star" : "stars", status);
	auto info = CCLabelBMFont::create(status.c_str(), "bigFont.fnt");
	info->setScale(.27f);
	info->setColor({ 190, 200, 225 });

	CCSize size(std::max(name->getScaledContentSize().width, info->getScaledContentSize().width) + 16, 32);
	m_nameTag = CCNode::create();
	m_nameTag->setContentSize(size);
	m_nameTag->setAnchorPoint({ .5f, .5f });

	auto back = CCScale9Sprite::create("square02b_001.png");
	back->setScale(.5f);
	back->setContentSize(size * 2);
	back->setPosition(size / 2);
	back->setColor({ 35, 40, 65 });
	back->setOpacity(235);
	m_nameTag->addChild(back);

	name->setPosition({ size.width / 2, 21 });
	m_nameTag->addChild(name);
	info->setPosition({ size.width / 2, 8 });
	m_nameTag->addChild(info);
	this->addChild(m_nameTag, 10);
}

// Right click: skip a level, or stop skipping it.
bool PlanLayer::rightClick(float, float) {
	if (isPopupOpen()) return false;
	int id = this->levelUnderMouse();
	if (id == 0) return false;
	this->askToSkip(id);
	return true;
}

void PlanLayer::askToSkip(int levelID) {
	int path = plan::pathOf(levelID);
	if (path == -1) return;
	auto level = *plan::find(path, levelID);

	if (!plan::isUnlocked(path, level)) {
		FLAlertLayer::create("Locked!", "You can only skip levels you've <cg>unlocked</c>.", "OK")->show();
		return;
	}
	if (plan::isBeaten(level.id)) {
		FLAlertLayer::create("Level Plan", fmt::format("You already beat <cy>{}</c>!", level.name), "OK")->show();
		return;
	}

	auto question = level.skipped
		? fmt::format("Stop skipping <cy>{}</c>? The levels after it will lock again until you beat it.", level.name)
		: fmt::format("Do you want to skip <cy>{}</c>? This unlocks what comes next, but gives no exp.", level.name);
	createQuickPopup(level.skipped ? "Stop skipping?" : "Skip level?", question, "No", "Yes",
		[self = Ref(this), level](auto, bool yes) {
			if (!yes) return;
			plan::setSkipped(level.id, !level.skipped);
			self->drawMap();
		}
	);
}

void PlanLayer::clickLevel(int levelID) {
	int path = plan::pathOf(levelID);
	if (path == -1) return;
	auto level = *plan::find(path, levelID);

	if (!plan::isUnlocked(path, level)) {
		// Find the closest level in the way.
		auto before = plan::find(path, level.after);
		while (before && (before->skipped || plan::isBeaten(before->id))) before = plan::find(path, before->after);
		createQuickPopup("Locked!", fmt::format(
			"Beat or skip <cy>{}</c> to unlock <cg>{}</c>.", before ? before->name : "the levels before it", level.name
		), "OK", "Remove", [self = Ref(this), level](auto, bool remove) {
			if (!remove) return;
			plan::remove(level.id);
			self->drawMap();
		});
		return;
	}

	// Open the level's page. If the game forgot the level, search for it instead.
	CCScene* scene;
	if (auto saved = GameLevelManager::get()->getSavedLevel(level.id)) {
		scene = LevelInfoLayer::scene(saved, false);
	}
	else {
		scene = LevelBrowserLayer::scene(GJSearchObject::create(SearchType::Search, fmt::to_string(level.id)));
	}
	CCDirector::get()->pushScene(CCTransitionFade::create(.5f, scene));
}