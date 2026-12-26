#include "PlanLayer.hpp"
#include <Geode/binding/GJDifficultySprite.hpp>
#include <Geode/binding/GJSearchObject.hpp>
#include <Geode/binding/LevelBrowserLayer.hpp>
#include <Geode/binding/LevelInfoLayer.hpp>
#include <Geode/binding/LevelSearchLayer.hpp>
#include <Geode/ui/General.hpp>
#include <Geode/ui/Popup.hpp>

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

static constexpr ccColor4F CONNECTING = { 1, .85f, .2f, 1 };

static PlanLayer* s_picking = nullptr;

static bool isControlHeld() {
	return CCDirector::get()->getKeyboardDispatcher()->getControlKeyPressed();
}

static CCPoint point(places::Spot spot) {
	return { spot.x, spot.y };
}

static bool isPopupOpen() {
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

	auto help = CCLabelBMFont::create(plan::canEdit()
		? "Hold: move   Right click: add, skip or delete   Ctrl + click two levels: connect"
		: "Click: play   Right click: skip   Drag: look around   Scroll: zoom", "bigFont.fnt");
	help->setScale(.25f);
	help->setOpacity(130);
	help->setPosition({ winSize.width / 2, 9 });
	this->addChild(help, 5);

	addBackButton(this);

	// The button that switches maps, between the back button and the title.
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	this->addChild(menu, 5);
	auto addSwitch = [&](const char* name, const char* background) {
		auto picture = ButtonSprite::create(name, "goldFont.fnt", background, .8f);
		picture->setScale(.65f);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) { this->switchMap(); });
		button->setPosition({ 108, winSize.height - 20 });
		menu->addChild(button);
		return button;
	};
	m_generalButton = addSwitch("General", "GJ_button_01.png");
	m_specificButton = addSwitch("Specific", "GJ_button_02.png");
	m_generalButton->setVisible(!m_general);
	m_specificButton->setVisible(m_general);
	m_otherPosition = m_map->getPosition();

	// The info button, under the exp.
	auto infoPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	infoPicture->setScale(.7f);
	auto info = CCMenuItemExt::createSpriteExtra(infoPicture, [](auto) {
		FLAlertLayer::create(nullptr, "Level Plan Exp",
			fmt::format("Beat a level that's in the Level Plan to get <cg>1 exp</c> for each <cy>star</c> or <cy>moon</c> it gives.\n"
			"<cr>Demons</c>: Easy <cg>{}</c>, Medium <cg>{}</c>, Hard <cg>{}</c>, Insane <cg>{}</c>, Extreme <cg>{}</c>.\n"
			"Levels you <cg>already beat</c> count too, even if they're locked here.\n"
			"Each level only gives exp <cy>once</c>. <cr>Skipping</c> a level and <cr>unrated</c> levels don't give any.",
			plan::EASY_DEMON_EXP, plan::MEDIUM_DEMON_EXP, plan::HARD_DEMON_EXP, plan::INSANE_DEMON_EXP, plan::EXTREME_DEMON_EXP),
			"OK", nullptr, 360)->show();
	});
	info->setPosition({ winSize.width - 22, winSize.height - 40 });
	menu->addChild(info);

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
	if (s_picking == this) s_picking = nullptr;
	plan::useNewestMap();
	plan::updateFaces();
	plan::claimExp();
	m_exp->setString(fmt::format("Level Plan Exp: {}", plan::exp()).c_str());
	this->drawMap();
}

// Shows the other map. Each one remembers where you were looking.
void PlanLayer::switchMap() {
	m_general = !m_general;
	m_connecting = 0;
	auto position = m_map->getPosition();
	float zoom = m_map->getScale();
	m_map->setPosition(m_otherPosition);
	m_map->setScale(m_otherZoom);
	m_otherPosition = position;
	m_otherZoom = zoom;

	m_generalButton->setVisible(!m_general);
	m_specificButton->setVisible(m_general);
	this->drawMap();
}

bool PlanLayer::isShowing(int path) {
	return plan::isGeneral(path) == m_general;
}

void PlanLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void PlanLayer::registerWithTouchDispatcher() {
	CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

bool PlanLayer::ccTouchBegan(CCTouch* touch, CCEvent*) {
	int id = this->levelUnderMouse();
	m_moving = false;
	m_pressed = 0;
	m_ignoreDrag = plan::canEdit() && isControlHeld();
	if (m_ignoreDrag) {
		if (id != 0) this->connectLevel(id);
		return true;
	}

	auto level = plan::find(id, m_general);
	if (!level) return true;
	m_pressed = id;
	m_pressedAt = touch->getLocation();
	m_grabbed = m_map->convertToNodeSpace(m_pressedAt) - point(level->spot);
	m_faces[id]->setScale(1.2f);
	return true;
}

// Holding a level moves it. Holding anywhere else moves the whole map.
void PlanLayer::ccTouchMoved(CCTouch* touch, CCEvent*) {
	if (m_ignoreDrag) return;
	if (m_pressed == 0) {
		this->moveMap(touch->getDelta());
		return;
	}

	// Tiny movements still count as a click.
	if (!m_moving && ccpDistance(touch->getLocation(), m_pressedAt) < 5) return;
	// Only the owner can move levels. For everyone else, dragging moves the map.
	if (!plan::canEdit()) {
		this->letGo();
		this->moveMap(touch->getDelta());
		return;
	}
	m_moving = true;
	auto position = m_map->convertToNodeSpace(touch->getLocation()) - m_grabbed;
	plan::move(m_pressed, m_general, { position.x, position.y });
	m_faces[m_pressed]->setPosition(position);
	this->drawLines();
	m_hovered = -1; // so the white ring gets drawn again in the new place
}

void PlanLayer::ccTouchEnded(CCTouch*, CCEvent*) {
	int clicked = m_moving ? 0 : m_pressed;
	this->letGo();
	if (clicked != 0) this->clickLevel(clicked);
}

void PlanLayer::ccTouchCancelled(CCTouch*, CCEvent*) {
	this->letGo();
}

void PlanLayer::letGo() {
	if (auto face = m_faces.find(m_pressed); face != m_faces.end()) face->second->setScale(1);
	if (m_moving) plan::saveAll();
	m_pressed = 0;
	m_moving = false;
}

// Control and click: pick one level, then the one to connect it to.
void PlanLayer::connectLevel(int levelID) {
	if (m_connecting == 0 || m_connecting == levelID) {
		m_connecting = m_connecting == levelID ? 0 : levelID;
		return;
	}
	int first = m_connecting;
	m_connecting = 0;
	if (auto late = plan::connect(first, levelID, m_general)) {
		auto early = plan::find(late->id == first ? levelID : first, m_general);
		Notification::create(fmt::format("{} now comes after {}!", late->name, early->name), NotificationIcon::Success)->show();
	}
	else Notification::create("Disconnected!", NotificationIcon::Info)->show();
	this->drawMap();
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
		if (!this->isShowing(path)) continue;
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
	m_faces.clear();
	if (m_nameTag) m_nameTag->removeFromParent();
	m_nameTag = nullptr;
	m_hovered = 0;
	m_pressed = 0;
	m_moving = false;

	m_lines = CCDrawNode::create();
	m_map->addChild(m_lines, 0);
	m_connectLine = CCDrawNode::create();
	m_map->addChild(m_connectLine, 1);
	m_ring = CCDrawNode::create();
	m_map->addChild(m_ring, 1);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_map->addChild(menu, 2);

	this->drawLines();
	for (int path = 0; path < PATH_COUNT; path++) {
		if (!this->isShowing(path)) continue;
		auto& start = places::start(path);
		if (!plan::isGeneral(path)) {
			auto title = CCLabelBMFont::create(plan::PATHS[path], "bigFont.fnt");
			title->setPosition(point(start.title));
			title->setScale(.35f);
			m_map->addChild(title, 1);
		}

		for (auto& level : plan::levels(path)) this->drawFace(level);
		if (!plan::levels(path).empty()) continue;

		if (plan::isGeneral(path) && !plan::canEdit()) {
			auto empty = CCLabelBMFont::create("No levels here yet!", "bigFont.fnt");
			empty->setScale(.4f);
			m_map->addChild(empty, 1);
			continue;
		}

		// An empty path still shows where it starts.
		auto plus = CCSprite::createWithSpriteFrameName("GJ_plusBtn_001.png");
		plus->setScale(FACE_SIZE / plus->getContentSize().width);
		auto button = CCMenuItemExt::createSpriteExtra(plus, [path](auto) {
			if (!plan::canEdit()) return;
			FLAlertLayer::create("Level Plan", fmt::format(
				"There are no levels in <cy>{}</c> yet! Right click an empty space to add one, "
				"or press the <cg>Level Plan</c> button on a level's page.", plan::PATHS[path]
			), "OK")->show();
		});
		button->setPosition(point(start.first));
		menu->addChild(button);
	}
}

// An arrow in the middle of a line, pointing at the level it unlocks.
static void drawArrow(CCDrawNode* lines, CCPoint from, CCPoint to, const ccColor4F& color) {
	// TRY THIS: change how big the arrows are!
	constexpr float length = 9, width = 8;

	if (ccpDistance(from, to) < 1) return;
	auto forward = ccpNormalize(to - from);
	auto side = ccpPerp(forward) * (width / 2);
	auto middle = ccpMidpoint(from, to);
	auto back = middle - forward * (length / 2);
	CCPoint corners[] = { middle + forward * (length / 2), back + side, back - side };
	lines->drawPolygon(corners, 3, color, 0, color);
}

// Draws the lines between levels, and the coloured rings on top of them.
void PlanLayer::drawLines() {
	m_lines->clear();
	for (int path = 0; path < PATH_COUNT; path++) {
		if (!this->isShowing(path)) continue;
		for (auto& level : plan::levels(path)) {
			for (int id : level.after) {
				auto before = plan::find(id, m_general);
				if (!before) continue;
				// The line is bright when it's a way you can go.
				bool open = (before->skipped || plan::isBeaten(id)) && plan::isUnlocked(*before);
				auto& color = open ? OPEN_LINE : LOCKED_LINE;
				m_lines->drawSegment(point(before->spot), point(level.spot), .8f, color);
				drawArrow(m_lines, point(before->spot), point(level.spot), color);
			}
		}
	}

	auto dark = ccColor4F { BACKGROUND.r / 255.f, BACKGROUND.g / 255.f, BACKGROUND.b / 255.f, 1 };
	for (int path = 0; path < PATH_COUNT; path++) {
		if (!this->isShowing(path)) continue;
		for (auto& level : plan::levels(path)) {
			// Green ring = beaten, pink ring = skipped.
			bool unlocked = plan::isUnlocked(level);
			if (unlocked && plan::isBeaten(level.id)) m_lines->drawDot(point(level.spot), FACE_SIZE / 2 + 5, BEATEN);
			else if (unlocked && level.skipped) m_lines->drawDot(point(level.spot), FACE_SIZE / 2 + 5, SKIPPED);
			m_lines->drawDot(point(level.spot), FACE_SIZE / 2 + 2, dark);
		}
	}
}

void PlanLayer::drawFace(const PlanLevel& level) {
	auto face = GJDifficultySprite::create(level.face, GJDifficultyName::Short);
	face->setCascadeColorEnabled(true);
	face->updateFeatureState(static_cast<GJFeatureState>(level.glow));
	// Levels you can't play yet are darker, even if you've beaten them before.
	bool unlocked = plan::isUnlocked(level);
	if (!unlocked) face->setColor({ 95, 95, 105 });
	// The picture has the word under the face, and some words are wider than others.
	// The round part is always 30 wide, so use that to make every face the same size.
	face->setScale(FACE_SIZE / 30);
	face->setPosition({ 0, -6.2f * face->getScale() }); // puts the round part in the middle

	auto box = CCNode::create();
	box->setPosition(point(level.spot));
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
	m_map->addChild(box, 2);
	m_faces[level.id] = box;
}

int PlanLayer::levelUnderMouse() {
	auto mouse = m_map->convertToNodeSpace(getMousePos());
	float closest = FACE_SIZE / 2 + 3;
	int found = 0;
	for (int path = 0; path < PATH_COUNT; path++) {
		if (!this->isShowing(path)) continue;
		for (auto& level : plan::levels(path)) {
			float distance = ccpDistance(mouse, point(level.spot));
			if (distance > closest) continue;
			closest = distance;
			found = level.id;
		}
	}
	return found;
}
// Runs every frame: shows the name of the level under the mouse.
void PlanLayer::update(float) {
	int id = isPopupOpen() ? 0 : m_pressed != 0 ? m_pressed : this->levelUnderMouse();
	auto level = plan::find(id, m_general);

	// While you're connecting, a yellow line follows the mouse. Letting go of control stops it.
	m_connectLine->clear();
	if (!isControlHeld()) m_connecting = 0;
	if (auto first = plan::find(m_connecting, m_general)) {
		m_connectLine->drawSegment(point(first->spot), m_map->convertToNodeSpace(getMousePos()), 1, CONNECTING);
		m_connectLine->drawDot(point(first->spot), FACE_SIZE / 2 + 5, CONNECTING);
	}

	if (id != m_hovered) {
		m_hovered = id;
		m_ring->clear();
		if (m_nameTag) m_nameTag->removeFromParent();
		m_nameTag = nullptr;
		if (level) {
			m_ring->drawCircle(point(level->spot), FACE_SIZE / 2 + 5, { 0, 0, 0, 0 }, 1.5f, { 1, 1, 1, 1 }, 40);
			this->showNameTag(*level);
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

void PlanLayer::showNameTag(const PlanLevel& level) {
	auto name = CCLabelBMFont::create(level.name.c_str(), "bigFont.fnt");
	name->limitLabelWidth(200, .45f, .1f);

	std::string status = "Ready to play";
	if (plan::isBeaten(level.id)) status = plan::isUnlocked(level) ? "Beaten" : "Beaten, but not unlocked";
	else if (!plan::isUnlocked(level)) status = "Locked";
	else if (level.skipped) status = "Skipped";
	if (level.stars > 0) status = fmt::format("{} {}{} - {}", level.stars, level.moons ? "moon" : "star", level.stars == 1 ? "" : "s", status);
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

// Right click: skip or delete a level, or add one if the space is empty.
bool PlanLayer::rightClick(float, float) {
	if (isPopupOpen()) return false;
	int id = this->levelUnderMouse();
	if (id != 0) this->askSkipOrDelete(id);
	else if (plan::canEdit()) this->askToAdd();
	return true;
}

void PlanLayer::askToAdd() {
	auto mouse = m_map->convertToNodeSpace(getMousePos());
	m_newSpot = { mouse.x, mouse.y };
	createQuickPopup("Add a level here?", "Search for a level, then press <cg>View</c> on the one you want.", "Cancel", "Search",
		[self = Ref(this)](auto, bool yes) {
			if (yes) self->openSearch();
		}
	);
}

// Opens the game's normal search. The map waits underneath until you pick a level.
void PlanLayer::openSearch() {
	s_picking = this;
	m_sceneLevel = CCDirector::get()->sceneCount();
	CCDirector::get()->pushScene(CCTransitionFade::create(.5f, LevelSearchLayer::scene(0)));
}

void PlanLayer::pick(GJGameLevel* level) {
	std::string name = level->m_levelName;
	if (int path = plan::pathOf(level->m_levelID.value(), m_general); path != -1) {
		Notification::create(fmt::format("{} is already in {}!", name, plan::PATHS[path]), NotificationIcon::Error)->show();
		return;
	}
	plan::addAt(m_newSpot, level, m_general);
	Notification::create(fmt::format("Added {}!", name), NotificationIcon::Success)->show();
	this->returnFromSearch();
}

void PlanLayer::returnFromSearch() {
	if (s_picking != this) return;
	s_picking = nullptr;
	// Wait a frame, because this closes the screen whose button was just clicked.
	Loader::get()->queueInMainThread([level = m_sceneLevel] {
		if (CCDirector::get()->sceneCount() > level) CCDirector::get()->popToSceneStackLevel(level);
	});
}

PlanLayer* PlanLayer::getPicking() {
	return s_picking;
}

PlanLayer::~PlanLayer() {
	if (s_picking == this) s_picking = nullptr;
}

// Asks what to do with a level. Skip only shows up when you can skip it.
class LevelMenuPopup : public Popup {
protected:
	bool init(const PlanLevel& level, std::function<void()> onChange) {
		if (!Popup::init(300, 170)) return false;
		this->setTitle(level.name);
		if (m_title) m_title->setScale(std::min(.7f, 230 / m_title->getContentSize().width));

		bool canSkip = plan::isUnlocked(level) && !plan::isBeaten(level.id);
		std::string text = "Do you want to delete this level?";
		if (canSkip && level.skipped) text = "Do you want to stop skipping this level, or delete it?";
		else if (canSkip) text = "Do you want to skip this level, or delete it?";
		bool canDelete = plan::canEdit();
		if (!canDelete) text = level.skipped ? "Do you want to stop skipping this level?" : "Do you want to skip this level?";
		auto question = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
		question->limitLabelWidth(260, .4f, .1f);
		question->setPosition({ 150, 112 });
		m_mainLayer->addChild(question);

		auto info = CCLabelBMFont::create(
			!canSkip ? "" : level.skipped ? "The levels after it might lock again." : "Skipping gives no exp.", "bigFont.fnt"
		);
		info->setScale(.3f);
		info->setColor({ 190, 200, 225 });
		info->setPosition({ 150, 92 });
		m_mainLayer->addChild(info);

		auto menu = CCMenu::create();
		menu->setPosition({ 0, 0 });
		m_mainLayer->addChild(menu);
		auto addButton = [&](const char* name, const char* background, float x, std::function<void()> action) {
			auto picture = ButtonSprite::create(name, "goldFont.fnt", background);
			picture->setScale(std::min(.8f, 120 / picture->getContentSize().width));
			auto button = CCMenuItemExt::createSpriteExtra(picture, [this, action = std::move(action), onChange](auto) mutable {
				action();
				onChange();
				this->onClose(nullptr);
			});
			button->setPosition({ x, 48 });
			menu->addChild(button);
		};

		int id = level.id;
		bool general = level.general;
		if (canSkip) {
			addButton(level.skipped ? "Stop skipping" : "Skip", "GJ_button_01.png", canDelete ? 85 : 150, [id, general, skipped = level.skipped] {
				plan::setSkipped(id, general, !skipped);
			});
		}
		if (canDelete) addButton("Delete", "GJ_button_06.png", canSkip ? 215 : 150, [id, general, name = level.name] {
			plan::remove(id, general);
			Notification::create(fmt::format("Deleted {}", name), NotificationIcon::Success)->show();
		});
		return true;
	}

public:
	static LevelMenuPopup* create(const PlanLevel& level, std::function<void()> onChange) {
		auto popup = new LevelMenuPopup();
		if (popup->init(level, std::move(onChange))) {
			popup->autorelease();
			return popup;
		}
		delete popup;
		return nullptr;
	}
};

void PlanLayer::askSkipOrDelete(int levelID) {
	auto found = plan::find(levelID, m_general);
	if (!found) return;
	auto level = *found;
	// Players can only skip, so there's nothing to ask about locked or beaten levels.
	if (!plan::canEdit() && (!plan::isUnlocked(level) || plan::isBeaten(level.id))) return;
	LevelMenuPopup::create(level, [self = Ref(this)] { self->drawMap(); })->show();
}
void PlanLayer::clickLevel(int levelID) {
	auto found = plan::find(levelID, m_general);
	if (!found) return;
	auto level = *found;

	if (!plan::isUnlocked(level)) {
		std::vector<std::string> before;
		for (int id : level.after) {
			auto other = plan::find(id, m_general);
			if (!other) continue;
			// Beating a level isn't enough if you haven't unlocked it.
			bool done = other->skipped || plan::isBeaten(id);
			before.push_back(fmt::format("{} <cy>{}</c>", done ? "unlock" : "get past", other->name));
		}
		FLAlertLayer::create("Locked!", fmt::format(
			"You need to {} to unlock <cg>{}</c>.", fmt::join(before, " or "), level.name
		), "OK")->show();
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