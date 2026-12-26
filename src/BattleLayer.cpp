#include "BattleLayer.hpp"
#include "Popups.hpp"
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

constexpr float BAR_WIDTH = 84;

static CCLabelBMFont* addText(
	CCNode* parent, const std::string& words, const char* font, CCPoint position, float width, float scale
) {
	auto label = CCLabelBMFont::create(words.c_str(), font);
	label->limitLabelWidth(width, scale, .1f);
	label->setPosition(position);
	parent->addChild(label);
	return label;
}

static void playSound(const char* file) {
	FMODAudioEngine::sharedEngine()->playEffect(file);
}

static CCPoint fighterPosition(int slot) {
	return { CCDirector::get()->getWinSize().width / 2 + (slot - 1) * 92.f, 52 };
}

static CCPoint monsterPosition(int monster, int count) {
	auto winSize = CCDirector::get()->getWinSize();
	return { winSize.width / 2 + (monster - (count - 1) / 2.f) * 132, winSize.height / 2 + 30 };
}

// The game's own monster object, made of two jaws and an eye.
static CCNode* monsterPicture(bool boss) {
	float scale = boss ? 1.75f : 1.15f;
	auto body = CCNode::create();
	body->setContentSize({ 76, 64 });
	body->setAnchorPoint({ .5f, .5f });
	body->setScale(scale);

	auto color = boss ? ccColor3B { 95, 0, 15 } : ccColor3B { 0, 0, 0 };
	auto jaw = [&](const char* name, CCPoint position, float move) {
		auto sprite = CCSprite::createWithSpriteFrameName(name);
		if (!sprite) return static_cast<CCSprite*>(nullptr);
		sprite->setColor(color);
		sprite->setPosition(position);
		body->addChild(sprite);
		// Open and close its mouth.
		sprite->runAction(CCRepeatForever::create(CCSequence::create(
			CCEaseSineInOut::create(CCMoveBy::create(.7f, { 0, move })),
			CCEaseSineInOut::create(CCMoveBy::create(.7f, { 0, -move })),
			nullptr
		)));
		return sprite;
	};
	jaw("GJBeast01_02_001.png", { 38, 21.5f }, -3);
	auto top = jaw("GJBeast01_01_001.png", { 38.5f, 43.5f }, 3);
	auto eye = CCSprite::createWithSpriteFrameName("GJBeast01_03_001.png");
	if (top && eye) {
		// This picture has empty space around the eye, so move it back by that much.
		auto offset = eye->displayFrame()->getOffset();
		eye->setPosition(top->getContentSize() / 2 + CCPoint { -9.75f, 5.75f } - offset);
		if (boss) eye->setColor({ 255, 60, 60 });
		top->addChild(eye);
	}
	return body;
}

BattleLayer* BattleLayer::create() {
	auto layer = new BattleLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

bool BattleLayer::init() {
	if (!CCLayer::init()) return false;
	// The monster's pictures are normally only loaded inside levels.
	CCSpriteFrameCache::get()->addSpriteFramesWithFile("FireSheet_01.plist");

	auto background = createLayerBG();
	background->setColor({ 175, 75, 85 });
	this->addChild(background, -2);
	addBackButton(this);

	m_content = CCNode::create();
	this->addChild(m_content);
	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	this->refresh();
	return true;
}

void BattleLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

// Next frame, because this redraws the button that was just clicked.
void BattleLayer::refreshSoon() {
	Loader::get()->queueInMainThread([self = Ref(this)] { self->refresh(); });
}

void BattleLayer::refresh() {
	m_content->removeAllChildren();
	m_monsters.clear();
	m_busy = false;
	auto winSize = CCDirector::get()->getWinSize();
	auto& now = battle::current();

	m_menu = CCMenu::create();
	m_menu->setPosition({ 0, 0 });
	m_content->addChild(m_menu);

	auto title = now.choosing ? "Pick a buff!" : fmt::format("{}Level {}", now.isBoss() ? "BOSS! " : "", now.level);
	addText(m_content, title, "goldFont.fnt", { winSize.width / 2, winSize.height - 20 }, 280, .9f);
	auto prize = now.choosing
		? fmt::format("You beat level {}! This lasts forever.", now.level - 1)
		: fmt::format("Win to get {} Pack Score", battle::bigText(now.reward()));
	addText(m_content, prize, "bigFont.fnt", { winSize.width / 2, winSize.height - 43 }, 280, .4f);

	auto attacks = addText(
		m_content, fmt::format("Attacks: {}", now.attacks), "bigFont.fnt", { winSize.width - 10, winSize.height - 20 }, 110, .5f
	);
	attacks->setAnchorPoint({ 1, .5f });
	if (now.attacks > 0) attacks->setColor({ 120, 255, 120 });

	if (now.choosing) this->drawBuffs();
	else this->drawMonsters();
	this->drawTeam();

	auto help = !battle::hasTeam() ? "Click a + to pick who fights!"
		: now.choosing ? ""
		: now.attacks > 0 ? "Click the monster you want to attack!"
		: "Beat rated levels to attack! Demons give 2 attacks.";
	addText(m_content, help, "bigFont.fnt", { winSize.width / 2, 98 }, 340, .4f);

	// The buffs you have, in the bottom left.
	float y = 14;
	auto addBuff = [&](const char* name, double times, ccColor3B color) {
		if (times == 1) return;
		auto label = addText(m_content, fmt::format("{} x{}", name, battle::bigText(times)), "bigFont.fnt", { 8, y }, 110, .35f);
		label->setAnchorPoint({ 0, .5f });
		label->setColor(color);
		y += 14;
	};
	addBuff("Monster HP", std::pow(1 / rules::BUFF, now.healthBuffs), { 255, 150, 220 });
	addBuff("Pack Score", std::pow(rules::BUFF, now.scoreBuffs), { 255, 230, 110 });
	addBuff("Attack", now.attackTimes(), { 130, 220, 255 });
}

void BattleLayer::drawMonsters() {
	auto& now = battle::current();
	auto full = now.fullHealth();
	int count = now.health.size();
	for (int i = 0; i < count; i++) {
		auto position = monsterPosition(i, count);
		Monster monster;
		monster.full = full[i];
		float bottom = now.isBoss() ? 68 : 50;

		auto body = monsterPicture(now.isBoss());
		auto button = CCMenuItemExt::createSpriteExtra(body, [this, i](auto) { this->attack(i); });
		button->setPosition(position);
		m_menu->addChild(button);
		monster.body = button;

		auto back = CCLayerColor::create({ 0, 0, 0, 150 }, BAR_WIDTH, 8);
		back->setPosition(position - CCPoint { BAR_WIDTH / 2, bottom });
		m_content->addChild(back, 1);
		monster.bar = CCLayerColor::create({ 80, 230, 80, 255 }, BAR_WIDTH, 8);
		monster.bar->setPosition(back->getPosition());
		m_content->addChild(monster.bar, 2);
		monster.text = addText(m_content, "HP", "bigFont.fnt", position - CCPoint { 0, bottom + 9 }, 110, .4f);

		m_monsters.push_back(monster);
		this->showHealth(i, now.health[i]);
		if (now.health[i] <= 0) {
			button->setEnabled(false);
			button->setVisible(false);
		}
	}
}

void BattleLayer::showHealth(int index, double hp) {
	auto& monster = m_monsters[index];
	float part = std::clamp(hp / monster.full, 0., 1.);
	monster.bar->setContentSize({ BAR_WIDTH * part, 8 });
	if (part <= .3f) monster.bar->setColor({ 255, 80, 60 });
	auto words = hp > 0 ? fmt::format("{}/{} HP", battle::bigText(hp), battle::bigText(monster.full)) : "Beaten!";
	monster.text->setString(words.c_str());
	monster.text->limitLabelWidth(110, .4f, .1f);
}

void BattleLayer::drawBuffs() {
	auto winSize = CCDirector::get()->getWinSize();
	struct Choice {
		rules::Buff buff;
		const char* name;
		const char* about;
		ccColor3B color;
	};
	const Choice choices[] = {
		{ rules::Buff::Attack, "Attack", "{} times more\nattack damage", { 60, 130, 220 } },
		{ rules::Buff::Score, "Pack Score", "{} times more\nfor every level", { 200, 150, 30 } },
		{ rules::Buff::Health, "Weaker", "Monsters have\n{} times less HP", { 190, 60, 150 } }
	};

	for (int i = 0; i < 3; i++) {
		auto& choice = choices[i];
		auto card = CCNode::create();
		card->setContentSize({ 128, 100 });
		card->setAnchorPoint({ .5f, .5f });
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 128, 100 });
		back->setPosition({ 64, 50 });
		back->setColor(choice.color);
		card->addChild(back);
		addText(card, choice.name, "goldFont.fnt", { 64, 74 }, 112, .7f);

		auto about = CCLabelBMFont::create(
			fmt::format(fmt::runtime(choice.about), packs::text(rules::BUFF)).c_str(), "bigFont.fnt", 500, kCCTextAlignmentCenter
		);
		about->limitLabelWidth(114, .4f, .1f);
		about->setPosition({ 64, 35 });
		card->addChild(about);

		auto button = CCMenuItemExt::createSpriteExtra(card, [this, buff = choice.buff](auto) {
			if (!rules::pick(battle::current(), buff)) return;
			battle::save();
			playSound("achievement_01.ogg");
			this->refreshSoon();
		});
		button->setPosition({ winSize.width / 2 + (i - 1) * 142, winSize.height / 2 + 25 });
		m_menu->addChild(button);
	}
}

void BattleLayer::drawTeam() {
	for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
		auto thing = battle::fighter(slot);
		auto card = CCNode::create();
		card->setContentSize({ 80, 72 });
		card->setAnchorPoint({ .5f, .5f });
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 80, 72 });
		back->setPosition({ 40, 36 });
		back->setColor(thing ? packs::rarityColor(packs::get(*thing).rarity) : ccColor3B { 0, 0, 0 });
		back->setOpacity(150);
		card->addChild(back);

		if (thing) {
			auto icon = packs::itemIcon(*thing, 40);
			icon->setPosition({ 40, 44 });
			card->addChild(icon);
			double damage = packs::damage(*thing) * battle::current().attackTimes();
			addText(card, fmt::format("{} Attack", battle::bigText(damage)), "bigFont.fnt", { 40, 12 }, 70, .35f);
		}
		else {
			addText(card, "+", "bigFont.fnt", { 40, 42 }, 60, 1);
			addText(card, "Pick", "bigFont.fnt", { 40, 12 }, 70, .35f);
		}

		auto button = CCMenuItemExt::createSpriteExtra(card, [this, slot](auto) { this->chooseFighter(slot); });
		button->setPosition(fighterPosition(slot));
		m_menu->addChild(button);
	}
}

void BattleLayer::chooseFighter(int slot) {
	log::info("Clicked fighter spot {}", slot + 1);
	if (m_busy) return;
	ChoosePopup::create(slot, [self = Ref(this)] { self->refreshSoon(); })->show();
}

void BattleLayer::attack(int monster) {
	log::info("Clicked monster {}", monster + 1);
	if (m_busy) return;
	if (!battle::hasTeam()) {
		Notification::create("Pick who fights first!", NotificationIcon::Info)->show();
		return;
	}
	if (battle::current().attacks < 1) {
		Notification::create("Beat a rated level to attack!", NotificationIcon::Info)->show();
		return;
	}

	int level = battle::current().level;
	auto turn = battle::attack(monster);
	if (turn.hits.empty()) return;
	m_busy = true;

	// It's already saved, so this part just shows what happened.
	auto steps = CCArray::create();
	for (auto& hit : turn.hits) {
		steps->addObject(CallFuncExt::create([this, hit] { this->showHit(hit); }));
		steps->addObject(CCDelayTime::create(.45f));
	}
	steps->addObject(CCDelayTime::create(.45f));
	steps->addObject(CallFuncExt::create([this, turn, level] {
		if (turn.won) {
			playSound("achievement_01.ogg");
			auto icon = CCSprite::create("packs-icon.png"_spr);
			icon->setScale(20 / icon->getContentSize().width);
			Notification::create(
				fmt::format("You beat level {}! +{} Pack Score", level, battle::bigText(turn.reward)), icon, 2.5f
			)->show();
		}
		this->refreshSoon();
	}));
	this->runAction(CCSequence::create(steps));
}

// A fighter flies into the monster.
void BattleLayer::showHit(rules::Hit hit) {
	auto thing = battle::fighter(hit.fighter);
	if (!thing) return;
	auto target = monsterPosition(hit.monster, m_monsters.size());
	auto flying = packs::itemIcon(*thing, 40);
	flying->setPosition(fighterPosition(hit.fighter));
	m_content->addChild(flying, 10);

	flying->runAction(CCRotateBy::create(.3f, 360));
	flying->runAction(CCSequence::create(
		CCEaseIn::create(CCMoveTo::create(.3f, target), 2),
		CallFuncExt::create([this, hit, target, flying] {
			flying->setVisible(false);
			this->showHealth(hit.monster, hit.left);
			playSound(hit.left > 0 ? "playSound_01.ogg" : "explode_11.ogg");

			auto number = addText(
				m_content, fmt::format("-{}", battle::bigText(hit.damage)), "bigFont.fnt", target + CCPoint { 0, 30 }, 120, .8f
			);
			number->setZOrder(11);
			number->setColor({ 255, 90, 70 });
			number->runAction(CCMoveBy::create(.6f, { 0, 28 }));
			number->runAction(CCFadeOut::create(.6f));

			auto body = m_monsters[hit.monster].body;
			if (hit.left > 0) {
				body->runAction(CCSequence::create(
					CCMoveBy::create(.04f, { 7, 0 }), CCMoveBy::create(.08f, { -14, 0 }), CCMoveBy::create(.04f, { 7, 0 }), nullptr
				));
			}
			else {
				body->runAction(CCSequence::create(CCScaleTo::create(.2f, 0), CCHide::create(), nullptr));
				auto wave = CCCircleWave::create(10, 80, .4f, false, true);
				wave->setPosition(target);
				m_content->addChild(wave, 9);
			}
		}),
		nullptr
	));
}
