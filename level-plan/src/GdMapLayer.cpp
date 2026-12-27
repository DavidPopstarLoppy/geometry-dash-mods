#include "GdMapLayer.hpp"
#include "Face.hpp"
#include "Plan.hpp"
#include <Geode/ui/General.hpp>
#include <random>
#include <unordered_set>

using namespace geode::prelude;
using gdmap::State;

// TRY THIS: change the colours of the GD Map!
static constexpr ccColor4B BACKGROUND = { 11, 15, 25, 255 };
static constexpr ccColor4F BEATEN = { .3f, 1, .25f, 1 };
static constexpr ccColor4F SKIPPED = { .75f, .35f, 1, 1 };
static constexpr ccColor4F OPEN = { 1, .2f, .35f, 1 };
static constexpr ccColor4F OPEN_LINE = { .85f, .87f, .95f, 1 };
static constexpr ccColor4F LOCKED_LINE = { .2f, .23f, .32f, 1 };

// When you're zoomed out further than this, levels are dots instead of faces.
static constexpr float FACES_ZOOM = .6f;
// TRY THIS: these are the furthest you can zoom out and in. The whole map fits at about .005!
static constexpr float SMALLEST = .004f, BIGGEST = 2.5f;

// When you're zoomed out further than this, locked lines are hidden, because there are too many to see.
static constexpr float LINES_ZOOM = .08f;

static ccColor4F ringColor(State state) {
	return state == State::Beaten ? BEATEN : state == State::Skipped ? SKIPPED : OPEN;
}

static CCPoint point(const gdmap::Level& level) {
	return { level.x, level.y };
}

static ccColor4F dotColor(int face, bool bright) {
	ccColor4F color;
	switch (face) {
		case -1: color = { 1, .85f, .3f, 1 }; break;  // auto
		case 1: color = { .25f, .65f, 1, 1 }; break;  // easy
		case 2: color = { .2f, .9f, .3f, 1 }; break;  // normal
		case 3: color = { 1, .8f, .2f, 1 }; break;    // hard
		case 4: color = { 1, .4f, .2f, 1 }; break;    // harder
		case 5: color = { 1, .4f, .85f, 1 }; break;   // insane
		case 7: color = { .7f, .4f, 1, 1 }; break;    // easy demon
		case 8: color = { .95f, .35f, .7f, 1 }; break; // medium demon
		case 6: color = { .95f, .15f, .15f, 1 }; break; // hard demon
		case 9: color = { .75f, .1f, .25f, 1 }; break; // insane demon
		case 10: color = { .6f, .05f, .1f, 1 }; break; // extreme demon
		default: color = { .6f, .6f, .6f, 1 }; break;
	}
	if (bright) return color;
	return { color.r * .4f, color.g * .4f, color.b * .4f, 1 };
}

GdMapLayer* GdMapLayer::create() {
	auto layer = new GdMapLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

bool GdMapLayer::init() {
	if (!CCLayer::init()) return false;
	auto winSize = CCDirector::get()->getWinSize();
	this->addChild(CCLayerColor::create(BACKGROUND), -2);

	m_map = CCNode::create();
	m_map->setPosition(winSize / 2);
	this->addChild(m_map);
	m_lines = CCDrawNode::create();
	m_map->addChild(m_lines, 0);
	m_ring = CCDrawNode::create();
	m_map->addChild(m_ring, 1);
	m_faces = CCNode::create();
	m_map->addChild(m_faces, 2);

	auto title = CCLabelBMFont::create("GDmap", "goldFont.fnt");
	title->setScale(.7f);
	title->setPosition({ winSize.width / 2, winSize.height - 18 });
	this->addChild(title, 5);

	m_exp = CCLabelBMFont::create("", "bigFont.fnt");
	m_exp->setAnchorPoint({ 1, .5f });
	m_exp->setScale(.45f);
	m_exp->setColor({ 120, 230, 255 });
	m_exp->setPosition({ winSize.width - 12, winSize.height - 18 });
	this->addChild(m_exp, 5);

	m_count = CCLabelBMFont::create("", "bigFont.fnt");
	m_count->setAnchorPoint({ 1, .5f });
	m_count->setScale(.3f);
	m_count->setColor({ 120, 255, 120 });
	m_count->setPosition({ winSize.width - 12, winSize.height - 33 });
	this->addChild(m_count, 5);

	auto help = CCLabelBMFont::create("Click: play   Right click: skip   Drag: look around   Scroll: zoom", "bigFont.fnt");
	help->setScale(.25f);
	help->setOpacity(130);
	help->setPosition({ winSize.width / 2, 20 });
	this->addChild(help, 5);
	auto credit = CCLabelBMFont::create("Map by Turbulentt, from gdmap.xyz", "bigFont.fnt");
	credit->setScale(.25f);
	credit->setOpacity(170);
	credit->setPosition({ winSize.width / 2, 9 });
	this->addChild(credit, 5);

	m_message = CCLabelBMFont::create("", "bigFont.fnt", 800, kCCTextAlignmentCenter);
	m_message->setScale(.5f);
	m_message->setPosition(winSize / 2);
	this->addChild(m_message, 5);
	addBackButton(this);

	// These show up when the map is ready.
	m_buttons = CCMenu::create();
	m_buttons->setPosition({ 0, 0 });
	m_buttons->setVisible(false);
	this->addChild(m_buttons, 5);
	auto addButton = [&](CCMenu* menu, const char* name, const char* background, float x, bool right, auto clicked) {
		auto picture = ButtonSprite::create(name, "goldFont.fnt", background, .8f);
		picture->setScale(.65f);
		auto button = CCMenuItemExt::createSpriteExtra(picture, clicked);
		float width = button->getScaledContentSize().width;
		button->setPosition({ right ? x - width / 2 : x + width / 2, 20 });
		menu->addChild(button);
		return x + width;
	};
	float next = addButton(m_buttons, "Start", "GJ_button_01.png", 8, false, [this](auto) { this->lookAt(gdmap::map().start); });
	addButton(m_buttons, "Random", "GJ_button_02.png", next + 6, false, [this](auto) { this->lookAtRandom(); });

	// The credit button always shows, even while the map is downloading.
	auto creditMenu = CCMenu::create();
	creditMenu->setPosition({ 0, 0 });
	this->addChild(creditMenu, 5);
	addButton(creditMenu, "Credit", "GJ_button_03.png", winSize.width - 8, true, [](auto) {
		FLAlertLayer::create("Credit", "from https://gdmap.xyz/", "OK")->show();
	});

	this->setTouchEnabled(true);
	this->setMouseEnabled(true);
	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	this->scheduleUpdate();
	gdmap::load();
	return true;
}

// Runs every time the screen opens, including when you come back from a level.
void GdMapLayer::onEnter() {
	CCLayer::onEnter();
	if (m_ready) this->countBeaten();
}

void GdMapLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void GdMapLayer::countBeaten() {
	auto& levels = gdmap::map().levels;
	std::vector<bool> beaten(levels.size()), skipped(levels.size());
	auto skips = gdmap::skips();
	std::unordered_set<int> skippedIDs(skips.begin(), skips.end());
	int count = 0, exp = 0;
	for (size_t i = 0; i < levels.size(); i++) {
		beaten[i] = plan::isBeaten(levels[i].id);
		skipped[i] = skippedIDs.contains(levels[i].id);
		if (!beaten[i]) continue;
		count++;
		exp += gdmap::expFor(levels[i]);
	}
	m_states = gdmap::unlock(gdmap::map(), beaten, skipped);
	m_exp->setString(fmt::format("Map Exp: {}", exp).c_str());
	m_count->setString(fmt::format("Beaten: {}/{}", count, levels.size()).c_str());
	m_drawnZoom = 0;
	m_hovered = -2; // so the name gets made again
}

void GdMapLayer::lookAt(int level) {
	m_map->setScale(1);
	m_map->setPosition(CCDirector::get()->getWinSize() / 2 - point(gdmap::map().levels[level]));
}

// Goes to a random level that you can play and haven't beaten.
void GdMapLayer::lookAtRandom() {
	std::vector<int> open;
	for (int i = 0; i < static_cast<int>(m_states.size()); i++) {
		if (m_states[i] == State::Open) open.push_back(i);
	}
	if (open.empty()) {
		Notification::create("There aren't any more levels to play! Wow!", NotificationIcon::Success)->show();
		return;
	}
	static std::mt19937 random(std::random_device {}());
	this->lookAt(open[std::uniform_int_distribution<size_t>(0, open.size() - 1)(random)]);
}

gdmap::Box GdMapLayer::screenBox(float extra) {
	auto winSize = CCDirector::get()->getWinSize();
	float zoom = m_map->getScale();
	auto corner = m_map->getPosition() * (-1 / zoom);
	float width = winSize.width / zoom, height = winSize.height / zoom;
	return {
		corner.x - width * extra, corner.y - height * extra,
		corner.x + width * (1 + extra), corner.y + height * (1 + extra)
	};
}

// Draws again if you moved past the part that's drawn, or zoomed a lot.
void GdMapLayer::drawIfNeeded() {
	auto screen = this->screenBox(0);
	float zoom = m_map->getScale();
	bool inside = screen.left >= m_drawn.left && screen.right <= m_drawn.right
		&& screen.bottom >= m_drawn.bottom && screen.top <= m_drawn.top;
	bool sameLook = m_drawnZoom > 0 && (zoom >= FACES_ZOOM) == (m_drawnZoom >= FACES_ZOOM)
		&& zoom / m_drawnZoom < 1.4f && m_drawnZoom / zoom < 1.4f;
	if (!inside || !sameLook) this->drawMap();
}

void GdMapLayer::drawMap() {
	auto& map = gdmap::map();
	float zoom = m_map->getScale();
	bool faces = zoom >= FACES_ZOOM;
	m_drawn = this->screenBox(.15f);
	m_drawnZoom = zoom;
	m_lines->clear();
	m_faces->removeAllChildren();

	// Locked lines go first, so the bright ones are on top.
	bool showLocked = zoom >= LINES_ZOOM;
	std::vector<int> lines;
	if (showLocked) lines = map.linesIn(m_drawn);
	else {
		for (int i = 0; i < static_cast<int>(map.lines.size()); i++) lines.push_back(i);
	}
	float thick = faces ? .8f : .5f / zoom;
	for (bool bright : { false, true }) {
		if (!bright && !showLocked) continue;
		for (int i : lines) {
			auto [a, b] = map.lines[i];
			// The line is bright when you can go along it.
			bool open = gdmap::isDone(m_states[a]) || gdmap::isDone(m_states[b]);
			if (open != bright) continue;
			m_lines->drawSegment(point(map.levels[a]), point(map.levels[b]), thick, open ? OPEN_LINE : LOCKED_LINE);
		}
	}

	// Faces near the edge still need to show, so look a little further.
	auto box = m_drawn;
	box.left -= 20, box.right += 20, box.bottom -= 20, box.top += 20;
	auto dark = ccColor4F { BACKGROUND.r / 255.f, BACKGROUND.g / 255.f, BACKGROUND.b / 255.f, 1 };
	auto levels = map.levelsIn(box);
	if (!faces) {
		// Dark dots are locked. Bright ones are bigger and go on top, so you can find them from far away.
		float lockedSize = std::max(std::min(3.2f / zoom, 13.f), .6f / zoom);
		float openSize = std::max(lockedSize, 1.5f / zoom);
		for (auto now : { State::Locked, State::Open, State::Skipped, State::Beaten }) {
			for (int i : levels) {
				if (m_states[i] != now) continue;
				auto& level = map.levels[i];
				if (now == State::Open) m_lines->drawDot(point(level), openSize * 1.4f, OPEN);
				m_lines->drawDot(
					point(level), now == State::Locked ? lockedSize : openSize,
					gdmap::isDone(now) ? ringColor(now) : dotColor(level.face, now == State::Open)
				);
			}
		}
		return;
	}
	for (int i : levels) {
		auto& level = map.levels[i];
		auto state = m_states[i];
		if (state != State::Locked) m_lines->drawDot(point(level), face::SIZE / 2 + 5, ringColor(state));
		m_lines->drawDot(point(level), face::SIZE / 2 + 2, dark);

		plan::PlanLevel look;
		look.id = level.id;
		look.face = level.face;
		look.glow = level.glow;
		look.stars = level.stars;
		look.moons = level.moons;
		auto picture = face::create(look, state != State::Locked);
		picture->setPosition(point(level));
		m_faces->addChild(picture);
	}
}

int GdMapLayer::levelUnderMouse() {
	auto mouse = m_map->convertToNodeSpace(getMousePos());
	auto& map = gdmap::map();
	// Dots are small, so you don't have to be exactly on them.
	float closest = std::max(face::SIZE / 2 + 3, 6 / m_map->getScale());
	int found = -1;
	for (int i : map.levelsIn({ mouse.x - closest, mouse.y - closest, mouse.x + closest, mouse.y + closest })) {
		float distance = ccpDistance(mouse, point(map.levels[i]));
		if (distance > closest) continue;
		closest = distance;
		found = i;
	}
	return found;
}

void GdMapLayer::update(float) {
	if (!m_ready) {
		switch (gdmap::status()) {
			case gdmap::Status::Ready:
				m_ready = true;
				m_message->setVisible(false);
				m_buttons->setVisible(true);
				this->countBeaten();
				this->lookAt(gdmap::map().start);
				break;
			case gdmap::Status::Failed:
				m_message->setString("Couldn't get the map.\nCheck your internet, then go back and try again!");
				return;
			default:
				m_message->setString("Getting the map...\nThe first time can take a little while!");
				return;
		}
	}
	this->drawIfNeeded();

	int level = face::isPopupOpen() || m_dragging ? -1 : m_pressed != -1 ? m_pressed : this->levelUnderMouse();
	if (level != m_hovered) {
		m_hovered = level;
		m_ring->clear();
		if (m_nameTag) m_nameTag->removeFromParent();
		m_nameTag = nullptr;
		if (level != -1) {
			m_ring->drawCircle(
				point(gdmap::map().levels[level]), std::max(face::SIZE / 2 + 5, 5 / m_map->getScale()), { 0, 0, 0, 0 }, std::max(1.5f, 1 / m_map->getScale()), { 1, 1, 1, 1 }, 40
			);
			this->showNameTag(level);
		}
	}
	if (m_nameTag && level != -1) {
		face::placeTag(m_nameTag, m_map->convertToWorldSpace(point(gdmap::map().levels[level])), m_map->getScale());
	}
}

void GdMapLayer::showNameTag(int index) {
	auto& level = gdmap::map().levels[index];
	auto state = m_states[index];
	auto status = state == State::Open ? "Ready to play"
		: state == State::Beaten ? "Beaten"
		: state == State::Skipped ? "Skipped"
		: plan::isBeaten(level.id) ? "Beaten, but not unlocked" : "Locked";
	auto words = fmt::format("by {} - {} {}{} - {}",
		level.creator, level.stars, level.moons ? "moon" : "star", level.stars == 1 ? "" : "s", status);
	m_nameTag = face::nameTag(level.name.empty() ? "No name" : level.name, words);
	this->addChild(m_nameTag, 10);
}

void GdMapLayer::registerWithTouchDispatcher() {
	CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

bool GdMapLayer::ccTouchBegan(CCTouch* touch, CCEvent*) {
	m_pressed = m_ready ? this->levelUnderMouse() : -1;
	m_pressedAt = touch->getLocation();
	m_dragging = false;
	return true;
}

void GdMapLayer::ccTouchMoved(CCTouch* touch, CCEvent*) {
	if (!m_ready) return;
	// Tiny movements still count as a click.
	if (!m_dragging && ccpDistance(touch->getLocation(), m_pressedAt) < 5) return;
	if (!m_dragging) m_map->setPosition(m_map->getPosition() + touch->getLocation() - m_pressedAt);
	else m_map->setPosition(m_map->getPosition() + touch->getDelta());
	m_dragging = true;
}

void GdMapLayer::ccTouchEnded(CCTouch*, CCEvent*) {
	int clicked = m_dragging ? -1 : m_pressed;
	m_pressed = -1;
	m_dragging = false;
	if (clicked != -1) this->clickLevel(clicked);
}

// Scroll up to zoom in, scroll down to zoom out.
bool GdMapLayer::scrollWheel(float y, float) {
	if (!m_ready || face::isPopupOpen()) return false;
	auto mouse = getMousePos();
	auto spotUnderMouse = m_map->convertToNodeSpace(mouse);
	float zoom = std::pow(1.015f, -std::clamp(y, -30.f, 30.f));
	m_map->setScale(std::clamp(m_map->getScale() * zoom, SMALLEST, BIGGEST));
	// Zooming moves things, so slide the map back to keep the mouse on the same spot.
	m_map->setPosition(m_map->getPosition() + mouse - m_map->convertToWorldSpace(spotUnderMouse));
	return true;
}

// Right click: skip a level, or stop skipping it.
bool GdMapLayer::rightClick(float, float) {
	if (!m_ready || face::isPopupOpen()) return false;
	int index = this->levelUnderMouse();
	if (index == -1) return true;
	auto state = m_states[index];
	if (state != State::Open && state != State::Skipped) return true; // locked and beaten levels can't be skipped

	auto& level = gdmap::map().levels[index];
	bool skip = state == State::Open;
	createQuickPopup(skip ? "Skip this level?" : "Stop skipping?", fmt::format(fmt::runtime(
		skip ? "Skipping <cy>{}</c> unlocks the levels after it, but it gives <cr>no Map Exp</c> and doesn't count as <cg>beaten</c>."
			: "If you stop skipping <cy>{}</c>, the levels after it might lock again."), level.name
	), "Cancel", skip ? "Skip" : "Stop skipping", [self = Ref(this), id = level.id, skip](auto, bool yes) {
		if (!yes) return;
		gdmap::setSkipped(id, skip);
		self->countBeaten();
	});
	return true;
}

void GdMapLayer::clickLevel(int index) {
	auto& level = gdmap::map().levels[index];
	if (m_states[index] != State::Locked) {
		face::openPage(level.id);
		return;
	}
	std::vector<std::string> names;
	for (int other : level.joined) names.push_back(fmt::format("<cy>{}</c>", gdmap::map().levels[other].name));
	FLAlertLayer::create("Locked!", fmt::format(
		"You need to unlock and get past {} to unlock <cg>{}</c>.", fmt::join(names, " or "), level.name
	), "OK")->show();
}
