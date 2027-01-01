#include "SkillLayer.hpp"
#include "Battle.hpp"
#include "GemsPopup.hpp"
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
static constexpr ccColor4F LOCKED = { .27f, .29f, .38f, 1 };

static constexpr float SKILL_SIZE = 44;

struct SkillInfo {
	Skill skill;
	const char* name;
	const char* about;
	float angle, distance; // from the middle
	int before = -1;       // the one you need first
	int also = -1;         // and this one, if it's in between two
};
// The first 3 make a triangle, the next 6 go straight out from its corners, and the last 3 are in between those.
static const std::array<SkillInfo, rules::SKILL_COUNT> SKILLS = {{
	{ Skill::Damage, "+10% Damage", "Your fighters do <cg>10%</c> more damage.", 90, 75 },
	{ Skill::Prize, "+10% Win Prize", "You get <cg>10%</c> more Pack Score for beating a battle level.", -30, 75 },
	{ Skill::Health, "-0.05 Monster HP", "Takes <cg>0.05</c> off the Monster HP multiplier. It can't go below <cy>x0.25</c>.", 210, 75 },
	{ Skill::Critical, "Critical Hits", "Every attack has a <cg>10%</c> chance to do <cg>2.5x</c> damage, plus your EXP bonus!", 90, 165, 0 },
	{ Skill::OtherScore, "x2 Pack Score", "You get <cg>2x</c> more Pack Score from everything except battles and selling.", -30, 165, 1 },
	{ Skill::Shields, "Fewer Shields", "New monsters have a <cg>7.5%</c> chance of a shield instead of <cr>15%</c>.", 210, 165, 2 },
	{ Skill::MoreCritical, "+5% Critical Chance", "Critical hits happen <cg>5%</c> more often.", 90, 255, 3 },
	{ Skill::Weakness, "Weakened Monsters", "New monsters have a <cg>+10%</c> chance to be <cp>weak</c>. Weak monsters take <cg>33%</c> more damage, and their shields work <cg>5%</c> less often.", 210, 255, 5 },
	{ Skill::MonsterPrize, "+2x Monster Prize", "Every monster you beat gives <cg>+2x its level</c> more Pack Score.", -30, 255, 4 },
	{ Skill::WeakerShields, "Weaker Shields", "<cg>9 hits</c> or <cg>3 critical hits</c> break a monster's <cb>shield</c>. Blocked hits count too!", 150, 145, 3, 5 },
	{ Skill::SkilledMethods, "Skilled Methods", "You get extra Skill Points every <cy>25 battle levels</c>: <cg>1</c> at level 25, <cg>2</c> at level 50, <cg>3</c> at level 75 and so on. You also get the ones from levels you already beat!", -90, 145, 5, 4 },
	{ Skill::Overkill, "Overkill", "If an attack does more damage than a monster needs, the <cg>extra damage</c> hits a <cy>random monster</c> in the next level. Shields can't block it!", 30, 145, 4, 3 }
}};

static CCPoint point(const SkillInfo& info) {
	float angle = CC_DEGREES_TO_RADIANS(info.angle);
	return { std::cos(angle) * info.distance, std::sin(angle) * info.distance };
}

static bool isPopupOpen() {
	auto scene = CCDirector::get()->getRunningScene();
	return !scene || scene->getChildByType<FLAlertLayer>(0);
}

static void addShape(CCDrawNode* node, std::vector<CCPoint> corners, ccColor4F color) {
	node->drawPolygon(corners.data(), corners.size(), color, 0, color);
}

// The game's drawDot makes squares, so this is a real circle.
static void addCircle(CCDrawNode* node, CCPoint middle, float radius, ccColor4F color) {
	std::vector<CCPoint> corners;
	for (int i = 0; i < 32; i++) {
		float angle = i * 2 * M_PI / 32;
		corners.push_back(middle + CCPoint { std::cos(angle), std::sin(angle) } * radius);
	}
	addShape(node, corners, color);
}

// The pictures are drawn 100 big and then shrunk, so the edges stay smooth.
static CCNode* skillPicture(Skill skill) {
	auto box = CCNode::create();
	auto addWords = [&](const char* words, CCPoint position, float scale) {
		auto label = CCLabelBMFont::create(words, "bigFont.fnt");
		label->setScale(scale);
		label->setPosition(position);
		box->addChild(label, 1);
	};
	if (skill == Skill::Weakness) {
		auto weak = weakPicture(28);
		weak->setPosition({ 0, 0 });
		box->addChild(weak);
		return box;
	}
	if (skill == Skill::Prize || skill == Skill::OtherScore || skill == Skill::MonsterPrize) {
		auto picture = CCSprite::create("packs-icon.png"_spr);
		auto size = picture->getContentSize();
		picture->setScale(28 / std::max(size.width, size.height));
		box->addChild(picture);
		if (skill == Skill::OtherScore) addWords("x2", { 9, -9 }, .45f);
		if (skill == Skill::MonsterPrize) addWords("+2", { 9, -9 }, .45f);
		return box;
	}
	if (skill == Skill::WeakerShields) {
		// A shield with a crack in it.
		auto shield = shieldPicture(28);
		shield->setPosition({ 0, 0 });
		box->addChild(shield);
		auto crack = CCDrawNode::create();
		const CCPoint corners[] = { { 2, 14 }, { -3, 6 }, { 3, 0 }, { -3, -6 }, { 0, -14 } };
		for (int i = 0; i < 4; i++) crack->drawSegment(corners[i], corners[i + 1], 1, { .05f, .06f, .1f, 1 });
		box->addChild(crack, 1);
		return box;
	}
	if (skill == Skill::Shields) {
		auto shield = shieldPicture(28);
		shield->setPosition({ 0, 0 });
		box->addChild(shield);
		addWords("-", { 0, 1 }, .6f);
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
	else if (skill == Skill::Critical || skill == Skill::MoreCritical) {
		// A burst.
		ccColor4F yellow = { 1, .75f, .1f, 1 };
		for (int i = 0; i < 10; i++) {
			auto around = [&](float turn, float distance) {
				float angle = (i + turn) * 2 * M_PI / 10;
				return CCPoint { std::cos(angle) * distance, std::sin(angle) * distance };
			};
			addShape(shapes, { around(-.5f, 28), around(0, 52), around(.5f, 28) }, yellow);
		}
		addCircle(shapes, { 0, 0 }, 30, yellow);
		addWords(skill == Skill::Critical ? "!" : "+", { 0, 0 }, .55f);
	}
	else if (skill == Skill::SkilledMethods) {
		// A blue star.
		ccColor4F blue = { .3f, .75f, 1, 1 };
		for (int i = 0; i < 5; i++) {
			auto around = [&](float turn, float distance) {
				float angle = (i + turn) * 2 * M_PI / 5 + M_PI / 2;
				return CCPoint { std::cos(angle) * distance, std::sin(angle) * distance };
			};
			addShape(shapes, { { 0, 0 }, around(-.5f, 25), around(0, 54), around(.5f, 25) }, blue);
		}
		addWords("+", { 0, 0 }, .55f);
	}
	else if (skill == Skill::Overkill) {
		// A skull.
		ccColor4F bone = { .93f, .9f, 1, 1 };
		ccColor4F hole = { .45f, .12f, .6f, 1 };
		addCircle(shapes, { 0, 10 }, 38, bone);
		addShape(shapes, { { -21, -44 }, { 21, -44 }, { 21, -10 }, { -21, -10 } }, bone);
		addCircle(shapes, { -15, 6 }, 11, hole);
		addCircle(shapes, { 15, 6 }, 11, hole);
		addShape(shapes, { { -5, -16 }, { 5, -16 }, { 0, -6 } }, hole);
		for (float x : { -9.f, 5.f }) addShape(shapes, { { x, -44 }, { x + 4, -44 }, { x + 4, -28 }, { x, -28 } }, hole);
	}
	else {
		// A heart with a minus on it.
		ccColor4F pink = { 1, .3f, .5f, 1 };
		addCircle(shapes, { -21, 17 }, 24, pink);
		addCircle(shapes, { 21, 17 }, 24, pink);
		addShape(shapes, { { 0, -46 }, { 40, 2 }, { 20, 18 }, { -20, 18 }, { -40, 2 } }, pink);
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
	// This fits the whole tree on the screen.
	m_map->setScale(.55f);
	m_map->setPosition({ winSize.width / 2, winSize.height / 2 - 29 });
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
			"You get Skill Points every <cy>{} battle levels</c>: <cg>1</c> at level {}, <cg>2</c> at level {}, <cg>3</c> at level {} and so on.\n"
			"Most skills cost <cg>1</c>. The 3 in between the others cost <cg>{}</c>, and you need the skills on both sides first.\n"
			"Resetting your battle doesn't take your skills away, but you can't get the same points again.\n"
			"Every <cy>{} battle levels</c> also gives you <cg>x2 Pack Score</c> forever, for everything except battles and selling.\n"
			"Your highest level beaten: <cy>{}</c>",
			rules::LEVELS_PER_POINT, rules::LEVELS_PER_POINT, rules::LEVELS_PER_POINT * 2, rules::LEVELS_PER_POINT * 3, rules::BIG_COST, rules::LEVELS_PER_DOUBLE, battle::current().best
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
	for (int i = 0; i < 3; i++) lines->drawSegment(point(SKILLS[i]), point(SKILLS[(i + 1) % 3]), .8f, LINE);
	for (auto& info : SKILLS) {
		if (info.before == -1) continue;
		for (int from : { info.before, info.also }) {
			if (from != -1) lines->drawSegment(point(SKILLS[from]), point(info), .8f, rules::isUnlocked(now, info.skill) ? LINE : LOCKED);
		}
	}

	auto dark = ccColor4F { BACKGROUND.r / 255.f, BACKGROUND.g / 255.f, BACKGROUND.b / 255.f, 1 };
	for (auto& info : SKILLS) {
		int bought = now.skill(info.skill);
		int most = rules::skillMax(info.skill);
		bool unlocked = rules::isUnlocked(now, info.skill);
		bool full = !rules::canBuy(now, info.skill);
		// Green ring = maxed out, yellow ring = you have some of it.
		lines->drawDot(point(info), SKILL_SIZE / 2 + 2.5f, full ? FINISHED : bought > 0 ? STARTED : unlocked ? EMPTY : LOCKED);
		lines->drawDot(point(info), SKILL_SIZE / 2, dark);

		auto picture = skillPicture(info.skill);
		picture->setPosition(point(info));
		m_map->addChild(picture, 2);
		m_pictures.push_back(picture);
		if (!unlocked) {
			auto shade = CCDrawNode::create();
			shade->drawDot(point(info), SKILL_SIZE / 2, { dark.r, dark.g, dark.b, .6f });
			m_map->addChild(shade, 3);
			auto lock = CCSprite::createWithSpriteFrameName("GJLargeLock_001.png");
			lock->setScale(24 / lock->getContentSize().height);
			lock->setPosition(point(info));
			m_map->addChild(lock, 4);
		}

		// The words go under each one, or next to it if there's a line in the way.
		bool left = info.skill == Skill::WeakerShields;
		bool beside = left || info.skill == Skill::Critical || info.skill == Skill::MoreCritical || info.skill == Skill::Overkill;
		float side = left ? -1 : 1;
		float edge = SKILL_SIZE / 2;
		auto count = CCLabelBMFont::create(
			full && bought < most ? "MAX" : fmt::format("{}/{}", bought, most).c_str(), "bigFont.fnt"
		);
		count->setScale(.4f);
		if (beside) count->setAnchorPoint({ left ? 1.f : 0.f, .5f });
		count->setPosition(point(info) + (beside ? CCPoint { side * (edge + 8), 8 } : CCPoint { 0, -edge - 12 }));
		if (full) count->setColor({ 120, 255, 120 });
		m_map->addChild(count, 2);
		auto name = CCLabelBMFont::create(info.name, "bigFont.fnt");
		name->setScale(.32f);
		if (beside) name->setAnchorPoint({ left ? 1.f : 0.f, .5f });
		name->setPosition(point(info) + (beside ? CCPoint { side * (edge + 8), -7 } : CCPoint { 0, -edge - 25 }));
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
	float furthest = 290 * m_map->getScale();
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
	if (battle::current().usedPoints() == 0) {
		Notification::create("You haven't bought any skills yet!", NotificationIcon::Info)->show();
		return;
	}
	// Skilled Methods goes away too, so its extra points do as well until you buy it again.
	auto after = battle::current();
	rules::respec(after);
	int left = after.skillPoints();
	auto points = fmt::format("{} Skill Point{}", left, left == 1 ? "" : "s");
	createQuickPopup("Respec?", fmt::format(
		"This <cr>takes away</c> all your skills, and then you have <cg>{}</c> to use again.{}", points,
		battle::current().skill(Skill::SkilledMethods) ? "\nThe extra points from <cy>Skilled Methods</c> come back when you buy it again." : ""
	), "Cancel", "Respec", [self = Ref(this), points](auto, bool yes) {
		if (!yes || !rules::respec(battle::current())) return;
		battle::save();
		packs::news(fmt::format("You have {} to use!", points), NotificationIcon::Success);
		self->drawMap();
	});
}

void SkillLayer::clickSkill(int index) {
	auto& info = SKILLS[index];
	auto& now = battle::current();
	int bought = now.skill(info.skill);
	auto about = fmt::format("{}\nYou have <cy>{}/{}</c>.", info.about, bought, rules::skillMax(info.skill));

	if (!rules::isUnlocked(now, info.skill)) {
		std::string needed;
		for (int from : { info.before, info.also }) {
			if (from == -1 || now.skill(SKILLS[from].skill) > 0) continue;
			needed += fmt::format("{}<cy>{}</c>", needed.empty() ? "" : " and ", SKILLS[from].name);
		}
		about += fmt::format("\nIt's <cr>locked</c>! Buy {} first.", needed);
		FLAlertLayer::create(info.name, about, "OK")->show();
		return;
	}

	if (!rules::canBuy(now, info.skill)) {
		about += bought >= rules::skillMax(info.skill) ? " It's <cg>maxed out</c>!" : " Monster HP is already as low as it can go!";
		FLAlertLayer::create(info.name, about, "OK")->show();
		return;
	}
	int cost = rules::skillCost(info.skill);
	auto price = fmt::format("{} Skill Point{}", cost, cost == 1 ? "" : "s");
	if (now.skillPoints() < cost) {
		int next = now.best + 1;
		while (now.pointsAt(next) == 0) next++;
		about += fmt::format("\nIt costs <cr>{}</c>, and you have {}. Beat <cy>battle level {}</c> to get {}!", price, now.skillPoints(), next, now.pointsAt(next));
		FLAlertLayer::create(info.name, about, "OK")->show();
		return;
	}
	createQuickPopup(info.name, about + fmt::format("\nBuy it for <cg>{}</c>?", price), "Cancel", "Buy", [self = Ref(this), skill = info.skill, cost](auto, bool yes) {
		int before = battle::current().skillPoints();
		if (!yes || !rules::buy(battle::current(), skill)) return;
		battle::save();
		int extra = battle::current().skillPoints() - before + cost;
		if (extra > 0) packs::news(fmt::format("Skilled Methods gave you {} Skill Point{}!", extra, extra == 1 ? "" : "s"), NotificationIcon::Success);
		FMODAudioEngine::sharedEngine()->playEffect("achievement_01.ogg");
		self->drawMap();
	});
}
