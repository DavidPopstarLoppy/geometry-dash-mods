#include "SkillLayer.hpp"
#include "Battle.hpp"
#include <Geode/ui/General.hpp>
#include <array>
#include <cmath>

using namespace geode::prelude;
using rules::Skill;

// TRY THIS: change the colours of the Skill Tree!
static constexpr ccColor4B BACKGROUND = { 13, 15, 26, 255 };
static constexpr ccColor4F FINISHED = { .3f, 1, .25f, 1 };
static constexpr ccColor4F STARTED = { 1, .8f, .2f, 1 };
static constexpr ccColor4F EMPTY = { .45f, .48f, .6f, 1 };
static constexpr ccColor4F LINE = { .85f, .87f, .95f, 1 };

static constexpr float SKILL_SIZE = 44;

struct SkillInfo {
	Skill skill;
	const char* name;
	const char* about;
	float x, y;
};
// These make a triangle.
static const std::array<SkillInfo, 3> SKILLS = {{
	{ Skill::Damage, "+10% Damage", "Your fighters do <cg>10%</c> more damage.", 0, 58 },
	{ Skill::Prize, "+10% Win Prize", "You get <cg>10%</c> more Pack Score for beating a battle level.", 85, -48 },
	{ Skill::Health, "-0.05 Monster HP", "Takes <cg>0.05</c> off the Monster HP multiplier. It can't go below <cy>x0.25</c>.", -85, -48 }
}};

static CCPoint point(const SkillInfo& info) {
	return { info.x, info.y };
}

static bool isPopupOpen() {
	auto scene = CCDirector::get()->getRunningScene();
	return !scene || scene->getChildByType<FLAlertLayer>(0);
}

static void addShape(CCDrawNode* node, std::vector<CCPoint> corners, ccColor4F color) {
	node->drawPolygon(corners.data(), corners.size(), color, 0, color);
}

// The pictures are drawn 100 big and then shrunk, so the edges stay smooth.
static CCNode* skillPicture(Skill skill) {
	auto box = CCNode::create();
	if (skill == Skill::Prize) {
		auto picture = CCSprite::create("packs-icon.png"_spr);
		auto size = picture->getContentSize();
		picture->setScale(28 / std::max(size.width, size.height));
		box->addChild(picture);
		return box;
	}

	auto shapes = CCDrawNode::create();
	shapes->setScale(.3f);
	box->addChild(shapes);
	if (skill == Skill::Damage) {
		// A sword.
		addShape(shapes, { { -9, -15 }, { 9, -15 }, { 9, 38 }, { 0, 54 }, { -9, 38 } }, { .8f, .9f, 1, 1 });
		addShape(shapes, { { 0, -15 }, { 9, -15 }, { 9, 38 }, { 0, 54 } }, { .55f, .7f, .9f, 1 });
		addShape(shapes, { { -26, -24 }, { 26, -24 }, { 26, -14 }, { -26, -14 } }, { 1, .8f, .2f, 1 });
		addShape(shapes, { { -6, -48 }, { 6, -48 }, { 6, -24 }, { -6, -24 } }, { .6f, .35f, .15f, 1 });
		shapes->setRotation(40);
	}
	else {
		// A heart with a minus on it.
		ccColor4F pink = { 1, .3f, .5f, 1 };
		shapes->drawDot({ -21, 17 }, 24, pink);
		shapes->drawDot({ 21, 17 }, 24, pink);
		addShape(shapes, { { 0, -46 }, { 41, 4 }, { 20, 24 }, { -20, 24 }, { -41, 4 } }, pink);
		addShape(shapes, { { -20, 0 }, { 20, 0 }, { 20, 11 }, { -20, 11 } }, { 1, 1, 1, 1 });
	}
	return box;
}

SkillLayer* SkillLayer::create() {
	auto layer = new SkillLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

bool SkillLayer::init() {
	if (!CCLayer::init()) return false;
	auto winSize = CCDirector::get()->getWinSize();
	this->addChild(CCLayerColor::create(BACKGROUND), -2);

	m_map = CCNode::create();
	m_map->setPosition(winSize / 2);
	this->addChild(m_map);

	auto title = CCLabelBMFont::create("Skill Tree", "goldFont.fnt");
	title->setPosition({ winSize.width / 2, winSize.height - 18 });
	title->setScale(.7f);
	this->addChild(title, 5);

	m_points = CCLabelBMFont::create("", "bigFont.fnt");
	m_points->setAnchorPoint({ 1, .5f });
	m_points->setPosition({ winSize.width - 12, winSize.height - 18 });
	m_points->setScale(.45f);
	m_points->setColor({ 120, 230, 255 });
	this->addChild(m_points, 5);

	auto help = CCLabelBMFont::create("Click: buy   Drag: look around   Scroll: zoom", "bigFont.fnt");
	help->setScale(.25f);
	help->setOpacity(130);
	help->setPosition({ winSize.width / 2, 9 });
	this->addChild(help, 5);
	addBackButton(this);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	this->addChild(menu, 5);
	auto infoPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	infoPicture->setScale(.7f);
	auto info = CCMenuItemExt::createSpriteExtra(infoPicture, [](auto) {
		FLAlertLayer::create(nullptr, "Skill Tree", fmt::format(
			"You get <cg>1 Skill Point</c> for every <cy>{} battle levels</c> you beat.\n"
			"Each skill costs <cg>1</c>, and you can buy it <cy>{} times</c>.\n"
			"Resetting your battle doesn't take your skills away, but you can't get the same points again.\n"
			"Every <cy>{} battle levels</c> also gives you <cg>x2 Pack Score</c> forever, for everything except battles and selling.\n"
			"Your highest level beaten: <cy>{}</c>",
			rules::LEVELS_PER_POINT, rules::SKILL_MAX, rules::LEVELS_PER_DOUBLE, battle::current().best
		), "OK", nullptr, 360)->show();
	});
	info->setPosition({ winSize.width - 22, winSize.height - 40 });
	menu->addChild(info);

	// The respec button, in the bottom right corner.
	auto respecPicture = ButtonSprite::create("Respec Skill Tree", "goldFont.fnt", "GJ_button_06.png", .8f);
	respecPicture->setScale(.55f);
	auto respec = CCMenuItemExt::createSpriteExtra(respecPicture, [this](auto) { this->askRespec(); });
	respec->setPosition({ winSize.width - respec->getScaledContentSize().width / 2 - 8, 20 });
	menu->addChild(respec);

	this->setTouchEnabled(true);
	this->setMouseEnabled(true);
	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	this->scheduleUpdate();
	this->drawMap();
	return true;
}

void SkillLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void SkillLayer::registerWithTouchDispatcher() {
	CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

void SkillLayer::drawMap() {
	m_map->removeAllChildren();
	m_pictures.clear();
	m_hovered = -1;
	m_pressed = -1;

	auto& now = battle::current();
	m_points->setString(fmt::format("Skill Points: {}", now.skillPoints()).c_str());

	auto lines = CCDrawNode::create();
	m_map->addChild(lines, 0);
	m_ring = CCDrawNode::create();
	m_map->addChild(m_ring, 1);
	for (size_t i = 0; i < SKILLS.size(); i++) {
		lines->drawSegment(point(SKILLS[i]), point(SKILLS[(i + 1) % SKILLS.size()]), .8f, LINE);
	}

	auto dark = ccColor4F { BACKGROUND.r / 255.f, BACKGROUND.g / 255.f, BACKGROUND.b / 255.f, 1 };
	for (auto& info : SKILLS) {
		int bought = now.skill(info.skill);
		bool full = !rules::canBuy(now, info.skill);
		// Green ring = maxed out, yellow ring = you have some of it.
		lines->drawDot(point(info), SKILL_SIZE / 2 + 2.5f, full ? FINISHED : bought > 0 ? STARTED : EMPTY);
		lines->drawDot(point(info), SKILL_SIZE / 2, dark);

		auto picture = skillPicture(info.skill);
		picture->setPosition(point(info));
		m_map->addChild(picture, 2);
		m_pictures.push_back(picture);

		// The words go on the outside of the triangle, so they aren't on top of the lines.
		float side = info.y > 0 ? 1 : -1;
		auto count = CCLabelBMFont::create(
			full && bought < rules::SKILL_MAX ? "MAX" : fmt::format("{}/{}", bought, rules::SKILL_MAX).c_str(), "bigFont.fnt"
		);
		count->setScale(.4f);
		count->setPosition(point(info) + CCPoint { 0, side * (SKILL_SIZE / 2 + 12) });
		if (full) count->setColor({ 120, 255, 120 });
		m_map->addChild(count, 2);
		auto name = CCLabelBMFont::create(info.name, "bigFont.fnt");
		name->setScale(.32f);
		name->setPosition(point(info) + CCPoint { 0, side * (SKILL_SIZE / 2 + 25) });
		m_map->addChild(name, 2);
	}
}

int SkillLayer::skillUnderMouse() {
	auto mouse = m_map->convertToNodeSpace(getMousePos());
	for (size_t i = 0; i < SKILLS.size(); i++) {
		if (ccpDistance(mouse, point(SKILLS[i])) < SKILL_SIZE / 2 + 3) return i;
	}
	return -1;
}

bool SkillLayer::ccTouchBegan(CCTouch* touch, CCEvent*) {
	m_pressed = this->skillUnderMouse();
	m_pressedAt = touch->getLocation();
	if (m_pressed != -1) m_pictures[m_pressed]->setScale(1.2f);
	return true;
}

void SkillLayer::ccTouchMoved(CCTouch* touch, CCEvent*) {
	// Tiny movements still count as a click.
	if (m_pressed != -1 && ccpDistance(touch->getLocation(), m_pressedAt) < 5) return;
	this->letGo();
	this->moveMap(touch->getDelta());
}

void SkillLayer::ccTouchEnded(CCTouch*, CCEvent*) {
	int clicked = m_pressed;
	this->letGo();
	if (clicked != -1) this->clickSkill(clicked);
}

void SkillLayer::ccTouchCancelled(CCTouch*, CCEvent*) {
	this->letGo();
}

void SkillLayer::letGo() {
	if (m_pressed != -1) m_pictures[m_pressed]->setScale(1);
	m_pressed = -1;
}

// Scroll up to zoom in, scroll down to zoom out.
bool SkillLayer::scrollWheel(float y, float) {
	if (isPopupOpen()) return false;
	auto mouse = getMousePos();
	auto spotUnderMouse = m_map->convertToNodeSpace(mouse);
	float zoom = std::pow(1.01f, -std::clamp(y, -30.f, 30.f));
	m_map->setScale(std::clamp(m_map->getScale() * zoom, .5f, 2.5f));
	// Zooming moves things, so slide the map back to keep the mouse on the same spot.
	this->moveMap(mouse - m_map->convertToWorldSpace(spotUnderMouse));
	return true;
}

void SkillLayer::moveMap(CCPoint amount) {
	// Stop you from getting lost.
	float furthest = 130 * m_map->getScale();
	auto middle = CCDirector::get()->getWinSize() / 2;
	auto position = m_map->getPosition() + amount;
	m_map->setPosition({
		std::clamp(position.x, middle.width - furthest, middle.width + furthest),
		std::clamp(position.y, middle.height - furthest, middle.height + furthest)
	});
}

// Runs every frame: puts a white ring around the skill under the mouse.
void SkillLayer::update(float) {
	int index = isPopupOpen() ? -1 : m_pressed != -1 ? m_pressed : this->skillUnderMouse();
	if (index == m_hovered) return;
	m_hovered = index;
	m_ring->clear();
	if (index == -1) return;
	m_ring->drawCircle(point(SKILLS[index]), SKILL_SIZE / 2 + 5, { 0, 0, 0, 0 }, 1.5f, { 1, 1, 1, 1 }, 40);
}

void SkillLayer::askRespec() {
	int used = 0;
	for (int times : battle::current().skills) used += times;
	if (used == 0) {
		Notification::create("You haven't bought any skills yet!", NotificationIcon::Info)->show();
		return;
	}
	auto points = fmt::format("{} Skill Point{}", used, used == 1 ? "" : "s");
	createQuickPopup("Respec?", fmt::format(
		"This <cr>takes away</c> all your skills, but you get your <cg>{}</c> back to use again.", points
	), "Cancel", "Respec", [self = Ref(this), points](auto, bool yes) {
		if (!yes || !rules::respec(battle::current())) return;
		battle::save();
		Notification::create(fmt::format("You got {} back!", points), NotificationIcon::Success)->show();
		self->drawMap();
	});
}

void SkillLayer::clickSkill(int index) {
	auto& info = SKILLS[index];
	auto& now = battle::current();
	int bought = now.skill(info.skill);
	auto about = fmt::format("{}\nYou have <cy>{}/{}</c>.", info.about, bought, rules::SKILL_MAX);

	if (!rules::canBuy(now, info.skill)) {
		about += bought >= rules::SKILL_MAX ? " It's <cg>maxed out</c>!" : " Monster HP is already as low as it can go!";
		FLAlertLayer::create(info.name, about, "OK")->show();
		return;
	}
	if (now.skillPoints() < 1) {
		int next = (now.best / rules::LEVELS_PER_POINT + 1) * rules::LEVELS_PER_POINT;
		about += fmt::format("\nYou don't have any Skill Points. Beat <cy>battle level {}</c> to get one!", next);
		FLAlertLayer::create(info.name, about, "OK")->show();
		return;
	}
	createQuickPopup(info.name, about + "\nBuy it for <cg>1 Skill Point</c>?", "Cancel", "Buy", [self = Ref(this), skill = info.skill](auto, bool yes) {
		if (!yes || !rules::buy(battle::current(), skill)) return;
		battle::save();
		FMODAudioEngine::sharedEngine()->playEffect("achievement_01.ogg");
		self->drawMap();
	});
}
