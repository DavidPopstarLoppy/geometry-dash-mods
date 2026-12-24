#include "PlanLayer.hpp"
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelBrowserLayer.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

// Where the circles go, copied from David's drawing. (0, 0) is the middle of the screen.
struct PathShape {
	CCPoint title;
	std::array<CCPoint, 4> spots;     // the first four circles
	std::array<CCPoint, 2> keepGoing; // steps to repeat for more circles
};

static const std::array<PathShape, 3> SHAPES = {{
	// Nerve Control: left, then up
	{ { -10, 104 }, {{ { -75, 60 }, { -155, 75 }, { -165, 130 }, { -100, 150 } }}, {{ { -50, 55 }, { 50, 55 } }} },
	// Timings: down
	{ { 120, 48 }, {{ { 120, 0 }, { 120, -65 }, { 90, -115 }, { 30, -140 } }}, {{ { 45, -55 }, { -45, -55 } }} },
	// Fast: left
	{ { -80, -16 }, {{ { -75, -62 }, { -140, -95 }, { -205, -110 }, { -265, -75 } }}, {{ { -65, -40 }, { -65, 40 } }} }
}};

static CCPoint spotPosition(int path, int spot) {
	auto& shape = SHAPES[path];
	auto position = shape.spots[std::min(spot, 3)];
	for (int extra = 4; extra <= spot; extra++) position = position + shape.keepGoing[extra % 2];
	return position;
}

// The circles get smaller along the path, like in the drawing.
static float spotSize(int spot) {
	constexpr std::array<float, 4> sizes = { 52, 42, 36, 34 };
	return sizes[std::min(spot, 3)];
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

	this->addChild(createLayerBG(), -2);
	addSideArt(this, SideArt::Bottom);

	m_map = CCNode::create();
	m_map->setPosition(winSize / 2);
	this->addChild(m_map);

	auto title = CCLabelBMFont::create("Level Plan", "goldFont.fnt");
	title->setPosition({ winSize.width / 2 + 120, winSize.height - 20 });
	title->setScale(.8f);
	this->addChild(title, 5);

	addBackButton(this);

	this->setTouchEnabled(true);
	this->setMouseEnabled(true);
	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	return true;
}

// Runs every time the screen opens, including when you come back from a level.
void PlanLayer::onEnter() {
	CCLayer::onEnter();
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
	// Don't zoom if a pop-up is open.
	auto scene = CCDirector::get()->getRunningScene();
	if (!scene || scene->getChildByType<FLAlertLayer>(0)) return false;

	// TRY THIS: these are the furthest you can zoom out and in.
	constexpr float smallest = .4f, biggest = 2.f;

	auto mouse = getMousePos();
	auto spotUnderMouse = m_map->convertToNodeSpace(mouse);

	float zoom = std::pow(1.01f, -std::clamp(y, -30.f, 30.f));
	m_map->setScale(std::clamp(m_map->getScale() * zoom, smallest, biggest));

	// Zooming moves things, so slide the map back to keep the mouse on the same spot.
	this->moveMap(mouse - m_map->convertToWorldSpace(spotUnderMouse));
	return true;
}

void PlanLayer::moveMap(CCPoint amount) {
	// Stop you from getting lost: only go as far as the furthest circle.
	float left = -100, right = 100, bottom = -100, top = 100;
	for (int path = 0; path < static_cast<int>(plan::PATHS.size()); path++) {
		for (size_t spot = 0; spot < plan::levels(path).size(); spot++) {
			auto position = spotPosition(path, spot);
			left = std::min(left, position.x);
			right = std::max(right, position.x);
			bottom = std::min(bottom, position.y);
			top = std::max(top, position.y);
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

	auto lines = CCDrawNode::create();
	m_map->addChild(lines, 0);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_map->addChild(menu, 1);

	for (int path = 0; path < static_cast<int>(plan::PATHS.size()); path++) this->drawPath(path, lines, menu);
}

void PlanLayer::drawPath(int path, CCDrawNode* lines, CCMenu* menu) {
	auto title = CCLabelBMFont::create(plan::PATHS[path], "bigFont.fnt");
	title->setPosition(SHAPES[path].title);
	title->setScale(.5f);
	m_map->addChild(title, 2);

	auto& levels = plan::levels(path);

	// An empty path still shows its starting circle.
	if (levels.empty()) {
		auto plus = CCLabelBMFont::create("+", "bigFont.fnt");
		auto circle = CircleButtonSprite::create(plus, CircleBaseColor::Pink, CircleBaseSize::MediumAlt);
		circle->setScale(spotSize(0) / circle->getContentSize().width);
		auto button = CCMenuItemExt::createSpriteExtra(circle, [path](auto) {
			FLAlertLayer::create("Level Plan", fmt::format(
				"There are no levels in <cy>{}</c> yet! Open a level's page and press the <cg>Level Plan</c> button to add one.",
				plan::PATHS[path]
			), "OK")->show();
		});
		button->setPosition(spotPosition(path, 0));
		menu->addChild(button);
		return;
	}

	for (int spot = 0; spot < static_cast<int>(levels.size()); spot++) {
		auto position = spotPosition(path, spot);
		bool unlocked = plan::isUnlocked(path, spot);
		bool beaten = unlocked && plan::isBeaten(levels[spot].id);

		if (spot > 0) {
			auto color = unlocked ? ccColor4F { 1, .85f, .2f, 1 } : ccColor4F { .35f, .35f, .4f, 1 };
			lines->drawSegment(spotPosition(path, spot - 1), position, 2.5f, color);
		}

		// Green with a tick = beaten, pink with arrows = skipped, blue with a number = play this one, grey = locked.
		CCNode* picture;
		auto color = CircleBaseColor::Cyan;
		if (beaten) {
			picture = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
			color = CircleBaseColor::Green;
		}
		else if (unlocked && levels[spot].skipped) {
			picture = CCLabelBMFont::create(">>", "bigFont.fnt");
			color = CircleBaseColor::Pink;
		}
		else if (unlocked) {
			picture = CCLabelBMFont::create(fmt::to_string(spot + 1).c_str(), "bigFont.fnt");
		}
		else {
			picture = CCSprite::createWithSpriteFrameName("GJLargeLock_001.png");
			color = CircleBaseColor::Gray;
		}

		auto circle = CircleButtonSprite::create(picture, color, CircleBaseSize::MediumAlt);
		circle->setScale(spotSize(spot) / circle->getContentSize().width);
		auto button = CCMenuItemExt::createSpriteExtra(circle, [this, path, spot](auto) { this->clickLevel(path, spot); });
		button->setPosition(position);
		menu->addChild(button);

		auto name = CCLabelBMFont::create(levels[spot].name.c_str(), "bigFont.fnt");
		name->limitLabelWidth(62, .3f, .1f);
		name->setPosition(position - CCPoint { 0, spotSize(spot) / 2 + 5 });
		if (!unlocked) name->setColor({ 150, 150, 150 });
		m_map->addChild(name, 2);
	}
}

// Right click: skip a level, or stop skipping it.
bool PlanLayer::rightClick(float, float) {
	// Don't do anything if a pop-up is already open.
	auto scene = CCDirector::get()->getRunningScene();
	if (!scene || scene->getChildByType<FLAlertLayer>(0)) return false;

	auto mouse = m_map->convertToNodeSpace(getMousePos());
	for (int path = 0; path < static_cast<int>(plan::PATHS.size()); path++) {
		for (int spot = 0; spot < static_cast<int>(plan::levels(path).size()); spot++) {
			if (ccpDistance(mouse, spotPosition(path, spot)) <= spotSize(spot) / 2 + 2) {
				this->askToSkip(path, spot);
				return true;
			}
		}
	}
	return false;
}

void PlanLayer::askToSkip(int path, int spot) {
	auto level = plan::levels(path)[spot];

	if (!plan::isUnlocked(path, spot)) {
		FLAlertLayer::create("Locked!", "You can only skip levels you've <cg>unlocked</c>.", "OK")->show();
		return;
	}
	if (plan::isBeaten(level.id)) {
		FLAlertLayer::create("Level Plan", fmt::format("You already beat <cy>{}</c>!", level.name), "OK")->show();
		return;
	}

	auto question = level.skipped
		? fmt::format("Stop skipping <cy>{}</c>? The levels after it will lock again until you beat it.", level.name)
		: fmt::format("Do you want to skip <cy>{}</c>? This unlocks the next level.", level.name);
	createQuickPopup(level.skipped ? "Stop skipping?" : "Skip level?", question, "No", "Yes",
		[self = Ref(this), level](auto, bool yes) {
			if (!yes) return;
			plan::setSkipped(level.id, !level.skipped);
			self->drawMap();
		}
	);
}

void PlanLayer::clickLevel(int path, int spot) {
	auto level = plan::levels(path)[spot];

	if (!plan::isUnlocked(path, spot)) {
		createQuickPopup("Locked!", fmt::format(
			"Beat or skip <cy>{}</c> to unlock <cg>{}</c>.", plan::levels(path)[spot - 1].name, level.name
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