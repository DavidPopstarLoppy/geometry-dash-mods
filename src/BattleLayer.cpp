#include "BattleLayer.hpp"
#include "Bonus.hpp"
#include "Dojo.hpp"
#include "GemsPopup.hpp"
#include "Popups.hpp"
#include "SkillLayer.hpp"
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

constexpr float BAR_WIDTH = 84;

static constexpr ccColor3B OVERKILL = { 200, 120, 255 };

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

// The team gets a little smaller if it doesn't fit between the buffs and the gems.
static float teamScale() {
	return std::min(1.f, (CCDirector::get()->getWinSize().width - 172) / (battle::teamSize() * 86));
}

static CCPoint fighterPosition(int slot) {
	int size = battle::teamSize();
	float gap = (size > rules::TEAM_SIZE ? 86 : 92) * teamScale();
	return { CCDirector::get()->getWinSize().width / 2 + (slot - (size - 1) / 2.f) * gap, 52 };
}

static CCPoint monsterPosition(int monster, int count) {
	auto winSize = CCDirector::get()->getWinSize();
	return { winSize.width / 2 + (monster - (count - 1) / 2.f) * 132, winSize.height / 2 + 30 };
}

// The game's own monster object, made of two jaws and an eye.
static CCNode* monsterPicture(bool boss, bool gold) {
	float scale = boss ? 1.75f : 1.15f;
	auto body = CCNode::create();
	body->setContentSize({ 76, 64 });
	body->setAnchorPoint({ .5f, .5f });
	body->setScale(scale);

	auto color = gold ? ccColor3B { 215, 160, 20 } : boss ? ccColor3B { 95, 0, 15 } : ccColor3B { 0, 0, 0 };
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

// Also runs when you come back from the Skill Tree.
void BattleLayer::onEnter() {
	CCLayer::onEnter();
	this->refreshSoon();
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
	m_swapMenu = CCMenu::create();
	m_swapMenu->setPosition({ 0, 0 });
	m_content->addChild(m_swapMenu, 5);

	int ready = battle::allAttacks();
	bool choosing = now.choosing || now.choosingGem();
	if (m_chosen != -1 && (choosing || battle::attacks(m_chosen) < 1)) m_chosen = -1;

	auto title = now.choosing ? "Pick a buff!" : now.choosingGem() ? "Pick a gem!" : fmt::format("{}Level {}", now.isBoss() ? "BOSS! " : "", now.level);
	addText(m_content, title, "goldFont.fnt", { winSize.width / 2, winSize.height - 20 }, 280, .9f);
	auto prize = now.choosingGem() ? "You get to pick a special gem! It has its own power."
		: now.choosing
		? fmt::format("You beat level {}! This lasts forever.", now.level - 1)
		: fmt::format("Pack Score: +{} for each monster, +{} for winning",
			battle::bigText(now.monsterReward() * bonus::battleTimes()), battle::bigText(now.reward() * bonus::battleTimes()));
	addText(m_content, prize, "bigFont.fnt", { winSize.width / 2, winSize.height - 43 }, 280, .4f);

	auto attacks = addText(
		m_content, fmt::format("Attacks: {}", ready), "bigFont.fnt", { winSize.width - 10, winSize.height - 20 }, 110, .5f
	);
	attacks->setAnchorPoint({ 1, .5f });
	if (ready > 0) attacks->setColor({ 120, 255, 120 });

	auto infoPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	infoPicture->setScale(.8f);
	auto info = CCMenuItemExt::createSpriteExtra(infoPicture, [](auto) {
		FLAlertLayer::create(nullptr, "Battle", fmt::format(
			"You can attack once you beat a level.\n"
			"<cy>Rated level</c>: each fighter gets <cg>1 attack</c>.\n"
			"<cr>Demon</c>: each fighter gets <cg>2 attacks</c>!\n"
			"Autos and unrated levels don't give any.\n"
			"If {} fighters are from the <cy>same pack</c>, everyone hits <cg>x{}</c> harder!\n"
			"You pick a <cp>gem</c> after level {}, then every {} levels. A turn is 1 attack for each fighter.\n"
			"After level {}, monsters can have a <cb>shield</c> that blocks <cr>{}%</c> of attacks.",
			rules::TEAM_SIZE, packs::text(battle::SAME_PACK), rules::FIRST_GEM, rules::LEVELS_PER_GEM,
			rules::SHIELDS_AFTER, packs::text(rules::BLOCK_CHANCE * 100)
		), "OK", nullptr, 360)->show();
	});
	info->setPosition({ winSize.width - 22, winSize.height - 44 });
	m_menu->addChild(info);

	if (now.choosing) this->drawBuffs();
	else if (now.choosingGem()) this->drawGemChoices();
	else this->drawMonsters();
	this->drawTeam();
	this->drawGemSpots();
	this->drawSkillButton();
	this->drawExp();

	auto help = !battle::hasTeam() ? "Click a + to pick who fights!"
		: choosing ? ""
		: m_chosen != -1 ? "Now click the monster to attack!"
		: ready > 0 ? "Click a fighter, then click a monster!"
		: "Beat a rated level so everyone can attack! Demons count twice.";
	addText(m_content, help, "bigFont.fnt", { winSize.width / 2, 98 }, 340, .4f);

	auto resetPicture = ButtonSprite::create("Reset", "goldFont.fnt", "GJ_button_06.png", .8f);
	resetPicture->setScale(.65f);
	auto reset = CCMenuItemExt::createSpriteExtra(resetPicture, [this](auto) { this->askReset(); });
	reset->setPosition({ winSize.width - reset->getScaledContentSize().width / 2 - 8, 20 });
	m_menu->addChild(reset);

	// The buffs you have, in the bottom left.
	float y = 14;
	float buffWidth = fighterPosition(0).x - 44 * teamScale() - 14;
	auto addBuff = [&](const char* name, double times, ccColor3B color) {
		if (times == 1) return;
		auto label = addText(m_content, fmt::format("{} x{}", name, battle::bigText(times)), "bigFont.fnt", { 8, y }, buffWidth, .35f);
		label->setAnchorPoint({ 0, .5f });
		label->setColor(color);
		y += 14;
	};
	addBuff("Monster HP", now.healthTimes(), { 255, 150, 220 });
	addBuff("Pack Score", std::pow(rules::BUFF, now.scoreBuffs), { 255, 230, 110 });
	addBuff("Win prize", now.prizeTimes(), { 255, 200, 80 });
	addBuff("Attack", now.attackTimes() * now.slayerTimes(), { 130, 220, 255 });
	addBuff("Warm Up", now.warmUpTimes(), { 255, 150, 60 });
	addBuff("Same pack", battle::teamBonus(), { 120, 255, 120 });
	if (now.overkill > 0 || now.nextOverkill > 0) {
		// The overkill that's ready to hit, or what you've got so far for the next level.
		auto words = now.overkill > 0 ? fmt::format("Overkill ready: {}", battle::bigText(now.overkill * now.overkillTimes()))
			: fmt::format("Next overkill: {}", battle::bigText(now.nextOverkill * now.overkillTimes()));
		auto label = addText(m_content, words, "bigFont.fnt", { 8, y }, buffWidth, .35f);
		label->setAnchorPoint({ 0, .5f });
		label->setColor(OVERKILL);
		y += 14;
	}
	if (now.isBoosted()) addBuff("This turn", now.redTimes(), gemColor(rules::Gem::Red));
	if (now.has(rules::Gem::Red) || now.has(rules::Gem::Blue)) {
		// How far through the turn you are, and its damage if you have the Blue Gem.
		auto words = fmt::format("Turn {}/{}", now.turnAttacks, battle::teamCount());
		if (now.has(rules::Gem::Blue)) words += fmt::format(": {}", battle::bigText(now.turnDamage));
		auto label = addText(m_content, words, "bigFont.fnt", { 8, y }, buffWidth, .35f);
		label->setAnchorPoint({ 0, .5f });
		label->setColor({ 110, 175, 255 });
	}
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

		auto body = monsterPicture(now.isBoss(), now.isGold(i));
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

		if (now.shields[i] && now.health[i] > 0) {
			auto shield = shieldPicture(22);
			shield->setPosition(back->getPosition() + CCPoint { -14, 4 });
			m_content->addChild(shield, 3);
			if (now.skill(rules::Skill::WeakerShields)) {
				// How close the shield is to breaking.
				auto hits = addText(m_content, fmt::format("{}/{}", now.shieldHits[i], rules::SHIELD_HITS), "bigFont.fnt", shield->getPosition() - CCPoint { 0, 17 }, 24, .3f);
				hits->setZOrder(3);
				hits->setColor({ 150, 205, 255 });
			}
		}
		if (now.isWeak(i) && now.health[i] > 0) {
			auto weak = weakPicture(17);
			weak->setPosition(back->getPosition() + CCPoint { BAR_WIDTH + 13, 4 });
			m_content->addChild(weak, 3);
		}

		if (now.isGold(i) && now.health[i] > 0) {
			addText(m_content, fmt::format("Gold! x{} prize", packs::text(rules::GOLD_TIMES)), "goldFont.fnt", position + CCPoint { 0, now.isBoss() ? 66.f : 47.f }, 110, .45f);
		}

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
		bool isMax = choice.buff == rules::Buff::Health && battle::current().healthIsMax();
		auto card = CCNode::create();
		card->setContentSize({ 128, 100 });
		card->setAnchorPoint({ .5f, .5f });
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 128, 100 });
		back->setPosition({ 64, 50 });
		back->setColor(isMax ? ccColor3B { 80, 80, 80 } : choice.color);
		card->addChild(back);
		addText(card, choice.name, "goldFont.fnt", { 64, 74 }, 112, .7f);

		auto about = CCLabelBMFont::create(
			(isMax ? fmt::format("MAX! Monster HP\nis already x{}", packs::text(rules::LOWEST_HEALTH))
				: fmt::format(fmt::runtime(choice.about), packs::text(rules::BUFF))).c_str(), "bigFont.fnt", 500, kCCTextAlignmentCenter
		);
		about->limitLabelWidth(114, .4f, .1f);
		about->setPosition({ 64, 35 });
		card->addChild(about);

		auto button = CCMenuItemExt::createSpriteExtra(card, [this, buff = choice.buff, isMax](auto) {
			if (isMax) {
				Notification::create("That one is maxed out! Pick another buff.", NotificationIcon::Info)->show();
				return;
			}
			if (!rules::pick(battle::current(), buff)) return;
			battle::save();
			playSound("achievement_01.ogg");
			this->refreshSoon();
		});
		button->setPosition({ winSize.width / 2 + (i - 1) * 142, winSize.height / 2 + 25 });
		m_menu->addChild(button);
	}
}

// A card for each gem you don't have yet.
void BattleLayer::drawGemChoices() {
	auto winSize = CCDirector::get()->getWinSize();
	std::vector<rules::Gem> choices;
	for (auto gem : rules::GEMS) {
		if (!battle::current().owns(gem)) choices.push_back(gem);
	}

	int count = choices.size();
	float scale = std::min(1.f, (winSize.width - 16) / (count * 120));
	for (int i = 0; i < count; i++) {
		auto gem = choices[i];
		auto card = CCNode::create();
		card->setContentSize({ 114, 126 });
		card->setAnchorPoint({ .5f, .5f });
		for (bool edge : { true, false }) {
			auto back = CCScale9Sprite::create("square02b_001.png");
			back->setContentSize(edge ? CCSize { 114, 126 } : CCSize { 106, 118 });
			back->setPosition({ 57, 63 });
			back->setColor(edge ? gemColor(gem) : ccColor3B { 30, 30, 45 });
			card->addChild(back);
		}
		auto picture = gemPicture(gem, 40);
		picture->setPosition({ 57, 92 });
		card->addChild(picture, 1);
		addText(card, battle::gemName(gem), "goldFont.fnt", { 57, 54 }, 100, .55f);
		auto about = CCLabelBMFont::create(battle::gemAbout(gem).c_str(), "bigFont.fnt", 500, kCCTextAlignmentCenter);
		about->limitLabelWidth(100, .35f, .1f);
		about->setPosition({ 57, 27 });
		card->addChild(about);

		auto button = CCMenuItemExt::createSpriteExtra(card, [this, gem](auto) {
			if (!rules::pickGem(battle::current(), gem)) return;
			battle::save();
			playSound("achievement_01.ogg");
			packs::news(
				battle::current().has(gem) ? fmt::format("You got the {}! It's equipped.", battle::gemName(gem))
					: fmt::format("You got the {}! Equip it in the bottom right.", battle::gemName(gem)),
				NotificationIcon::Success, 2.5f
			);
			this->refreshSoon();
		});
		button->setScale(scale);
		button->m_baseScale = scale;
		button->setPosition({ winSize.width / 2 + (i - (count - 1) / 2.f) * 120 * scale, winSize.height / 2 + 24 });
		m_menu->addChild(button);
	}
}

// The gems you're using, in the bottom right. Click them to change them.
void BattleLayer::drawGemSpots() {
	auto& equipped = battle::current().equipped;
	auto picture = CCNode::create();
	picture->setContentSize({ 66, 46 });
	picture->setAnchorPoint({ .5f, .5f });
	addText(picture, "Gems", "goldFont.fnt", { 33, 39 }, 60, .45f);
	for (int spot = 0; spot < rules::GEM_SPOTS; spot++) {
		CCPoint position(10.5f + spot * 22.5f, 18);
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 21, 21 });
		back->setPosition(position);
		back->setColor({ 0, 0, 0 });
		back->setOpacity(130);
		picture->addChild(back);
		if (spot < static_cast<int>(equipped.size())) {
			auto gem = gemPicture(equipped[spot], 15);
			gem->setPosition(position);
			picture->addChild(gem, 1);
		}
		else addText(picture, "+", "bigFont.fnt", position, 18, .4f);
	}
	auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) {
		if (m_busy) return;
		GemsPopup::create([self = Ref(this)] { self->refreshSoon(); })->show();
	});
	button->setPosition({ CCDirector::get()->getWinSize().width - 39, 60 });
	m_menu->addChild(button);
}

// The Skill Tree button, just above the gems.
void BattleLayer::drawSkillButton() {
	float x = CCDirector::get()->getWinSize().width - 39;
	int points = battle::current().skillPoints();
	auto picture = ButtonSprite::create("Skill Tree", "goldFont.fnt", points > 0 ? "GJ_button_01.png" : "GJ_button_04.png", .8f);
	picture->setScale(68 / picture->getContentSize().width);
	auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) {
		if (!m_busy) switchToScene(SkillLayer::create());
	});
	button->setPosition({ x, 97 });
	m_menu->addChild(button);
	if (points < 1) return;
	auto label = addText(m_content, fmt::format("{} point{}!", points, points == 1 ? "" : "s"), "bigFont.fnt", { x, 114 }, 68, .35f);
	label->setColor({ 120, 255, 120 });
}

// Your Battle EXP, under the back button. The bar shows how close the next big prize is.
void BattleLayer::drawExp() {
	auto& now = battle::current();
	auto picture = CCNode::create();
	picture->setContentSize({ 72, 28 });
	picture->setAnchorPoint({ .5f, .5f });
	auto back = CCScale9Sprite::create("square02b_001.png");
	back->setContentSize({ 72, 28 });
	back->setPosition({ 36, 14 });
	back->setColor({ 0, 0, 0 });
	back->setOpacity(130);
	picture->addChild(back);
	addText(picture, fmt::format("EXP: {}", battle::bigText(now.exp)), "goldFont.fnt", { 36, 18 }, 62, .45f);
	auto empty = CCLayerColor::create({ 0, 0, 0, 150 }, 60, 4);
	empty->setPosition({ 6, 5 });
	picture->addChild(empty, 1);
	auto bar = CCLayerColor::create({ 90, 200, 255, 255 }, 60.f * (now.exp % rules::EXP_PER_PRIZE) / rules::EXP_PER_PRIZE, 4);
	bar->setPosition({ 6, 5 });
	picture->addChild(bar, 2);

	auto button = CCMenuItemExt::createSpriteExtra(picture, [](auto) {
		auto& now = battle::current();
		auto more = [](double times) { return packs::text(times); };
		FLAlertLayer::create(nullptr, "Battle EXP", fmt::format(
			"Beat battle level 1 for <cg>1 EXP</c>, level 2 for <cg>2 EXP</c>, level 3 for <cg>3 EXP</c> and so on. Each level only counts once.\n"
			"You have <cy>{} EXP</c>!\n"
			"Every {}: <cb>+{}x Attack</c> (you have +{}x)\n"
			"Every {}: <cy>+{}x Pack Score</c> (you have +{}x)\n"
			"Every {}: <co>+{}x critical damage</c> ({})\n"
			"Every {}: <cg>{} Pack Score</c> ({} more EXP to go)",
			now.exp,
			rules::EXP_PER_ATTACK, more(rules::EXP_BONUS), more(now.expAttack() - 1),
			rules::EXP_PER_SCORE, more(rules::EXP_BONUS), more(now.expScore() - 1),
			rules::EXP_PER_CRITICAL, more(rules::EXP_BONUS),
			now.skill(rules::Skill::Critical) ? fmt::format("you have +{}x", more(now.criticalTimes() - rules::CRITICAL_TIMES))
				: "needs the Critical Hits skill",
			rules::EXP_PER_PRIZE, rules::EXP_PRIZE, rules::EXP_PER_PRIZE - now.exp % rules::EXP_PER_PRIZE
		), "OK", nullptr, 380)->show();
	});
	button->setPosition({ 44, CCDirector::get()->getWinSize().height - 64 });
	m_menu->addChild(button);
}

void BattleLayer::drawTeam() {
	float scale = teamScale();
	for (int slot = 0; slot < battle::teamSize(); slot++) {
		auto thing = battle::fighter(slot);
		int attacks = battle::attacks(slot);
		auto card = CCNode::create();
		card->setContentSize({ 80, 72 });
		card->setAnchorPoint({ .5f, .5f });

		// The fighter you clicked gets a bright edge.
		if (m_chosen == slot) {
			auto edge = CCScale9Sprite::create("square02b_001.png");
			edge->setContentSize({ 88, 80 });
			edge->setPosition({ 40, 36 });
			edge->setColor({ 255, 255, 100 });
			card->addChild(edge, -1);
		}
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 80, 72 });
		back->setPosition({ 40, 36 });
		back->setColor(thing ? packs::rarityColor(packs::get(*thing).rarity) : ccColor3B { 0, 0, 0 });
		back->setOpacity(thing && attacks > 0 ? 255 : 130);
		card->addChild(back);

		if (thing) {
			auto icon = packs::itemIcon(*thing, 36);
			icon->setPosition({ 40, 46 });
			card->addChild(icon);
			double damage = battle::damage(slot) * battle::current().attackTimes() * battle::current().slayerTimes() * battle::current().warmUpTimes();
			addText(card, fmt::format("{} Attack", battle::bigText(damage)), "bigFont.fnt", { 40, 20 }, 70, .35f);
			if (int id = battle::trainedFighter(slot)) {
				auto trained = addText(
					card, fmt::format("x{}", packs::text(dojo::find(id)->times)), "goldFont.fnt", { 5, 62 }, 34, .4f
				);
				trained->setAnchorPoint({ 0, .5f });
			}
			auto left = addText(card, attacks > 0 ? fmt::format("Ready x{}", attacks) : "Waiting", "bigFont.fnt", { 40, 9 }, 70, .3f);
			left->setColor(attacks > 0 ? ccColor3B { 120, 255, 120 } : ccColor3B { 190, 190, 190 });
		}
		else {
			addText(card, "+", "bigFont.fnt", { 40, 42 }, 60, 1);
			addText(card, "Pick", "bigFont.fnt", { 40, 12 }, 70, .35f);
		}

		auto position = fighterPosition(slot);
		auto button = CCMenuItemExt::createSpriteExtra(card, [this, slot](auto) { this->clickFighter(slot); });
		button->setScale(scale);
		button->m_baseScale = scale;
		button->setPosition(position);
		m_menu->addChild(button);

		// The little button in the corner puts someone else here.
		if (thing) {
			auto picture = CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png");
			picture->setScale(22 / picture->getContentSize().width);
			auto swap = CCMenuItemExt::createSpriteExtra(picture, [this, slot](auto) { this->swapFighter(slot); });
			swap->setPosition(position + CCPoint { 35, 31 } * scale);
			m_swapMenu->addChild(swap);
		}
	}
}

void BattleLayer::clickFighter(int slot) {
	if (m_busy) return;
	if (!battle::fighter(slot)) {
		this->swapFighter(slot);
		return;
	}
	if (battle::current().choosing) {
		Notification::create("Pick a buff first!", NotificationIcon::Info)->show();
		return;
	}
	if (battle::current().choosingGem()) {
		Notification::create("Pick a gem first!", NotificationIcon::Info)->show();
		return;
	}
	if (battle::attacks(slot) < 1) {
		Notification::create("Beat a rated level so this fighter can attack!", NotificationIcon::Info)->show();
		return;
	}
	// Clicking the same one again lets go of it.
	m_chosen = m_chosen == slot ? -1 : slot;
	this->refreshSoon();
}

void BattleLayer::swapFighter(int slot) {
	if (m_busy) return;
	ChoosePopup::create(slot, [self = Ref(this)] { self->refreshSoon(); })->show();
}

void BattleLayer::askReset() {
	if (m_busy) return;
	createQuickPopup("Reset?",
		"Go back to <cy>level 1</c>? You <cr>lose</c> your buffs, gems and saved attacks, but you <cg>keep</c> your fighters, Pack Score, EXP and Skill Tree.",
		"Cancel", "Reset", [self = Ref(this)](auto, bool yes) {
			if (!yes) return;
			battle::reset();
			self->m_chosen = -1;
			self->refreshSoon();
		}
	);
}

void BattleLayer::attack(int monster) {
	if (m_busy) return;
	if (m_chosen == -1) {
		auto message = !battle::hasTeam() ? "Pick who fights first!"
			: battle::allAttacks() > 0 ? "Click one of your fighters first!"
			: "Beat a rated level to attack!";
		Notification::create(message, NotificationIcon::Info)->show();
		return;
	}

	int slot = m_chosen;
	int level = battle::current().level;
	auto turn = battle::attack(slot, monster);
	if (!turn.happened()) return;
	m_busy = true;
	m_chosen = -1;

	// It's already saved, so this part just shows what happened, one thing at a time.
	float time = 0;
	auto later = [this](float wait, std::function<void()> next) {
		this->runAction(CCSequence::create(CCDelayTime::create(wait), CallFuncExt::create(std::move(next)), nullptr));
	};
	// Wait a bit longer after beating a monster, so you can read what you got.
	auto wait = [](const rules::Hit& hit) { return hit.score > 0 ? 1.25f : .85f; };
	for (auto& hit : turn.overkill) {
		later(time, [this, hit, free = turn.hits.empty()] {
			auto winSize = CCDirector::get()->getWinSize();
			auto words = addText(
				m_content, free ? "Overkill! You keep your attack!" : "Overkill!", "goldFont.fnt", { winSize.width / 2, winSize.height / 2 + 84 }, 280, .8f
			);
			words->setZOrder(12);
			words->runAction(CCFadeOut::create(free ? 1.2f : .8f));
			playSound("explode_11.ogg");
			this->showDamage(hit, OVERKILL);
		});
		time += wait(hit);
	}
	for (size_t i = 0; i < turn.hits.size(); i++) {
		later(time, [this, slot, hit = turn.hits[i], again = i > 0] { this->showHit(slot, hit, again); });
		time += wait(turn.hits[i]);
		auto& explosion = turn.hits[i].explosion;
		if (explosion.empty()) continue;
		later(time, [this, explosion] {
			auto winSize = CCDirector::get()->getWinSize();
			auto words = addText(
				m_content, "Shield Explosion!", "goldFont.fnt", { winSize.width / 2, winSize.height / 2 + 84 }, 240, .8f
			);
			words->setZOrder(12);
			words->runAction(CCFadeOut::create(.8f));
			playSound("explode_11.ogg");
			for (auto& hit : explosion) this->showDamage(hit, { 150, 205, 255 });
		});
		float longest = 0;
		for (auto& hit : explosion) longest = std::max(longest, wait(hit));
		time += longest;
	}
	if (!turn.blast.empty()) {
		later(time, [this, blast = turn.blast] {
			auto winSize = CCDirector::get()->getWinSize();
			auto words = addText(
				m_content, "Blue Gem!", "goldFont.fnt", { winSize.width / 2, winSize.height / 2 + 84 }, 200, .8f
			);
			words->setZOrder(12);
			words->runAction(CCFadeOut::create(.8f));
			playSound("explode_11.ogg");
			for (auto& hit : blast) this->showDamage(hit, { 110, 175, 255 });
		});
		float longest = 0;
		for (auto& hit : turn.blast) longest = std::max(longest, wait(hit));
		time += longest;
	}
	later(time, [this, turn, level] {
		if (turn.won) {
			playSound("achievement_01.ogg");
			auto icon = CCSprite::create("packs-icon.png"_spr);
			icon->setScale(20 / icon->getContentSize().width);
			packs::news(
				fmt::format("You beat level {}! +{} Pack Score{}", level, battle::bigText(turn.reward),
					turn.newExp > 0 ? fmt::format(", +{} EXP", turn.newExp) : ""), icon, 2.5f
			);
			if (turn.expPrize > 0) packs::news(
				fmt::format("Battle EXP prize! +{} Pack Score", battle::bigText(turn.expPrize)), NotificationIcon::Success, 2.5f
			);
			if (turn.newPoints > 0) packs::news(
				fmt::format("You got {} Skill Point{}! Use {} in the Skill Tree.", turn.newPoints, turn.newPoints == 1 ? "" : "s", turn.newPoints == 1 ? "it" : "them"),
				NotificationIcon::Success, 2.5f
			);
			if (turn.newDouble) packs::news("You get x2 Pack Score forever! (not for battles or selling)", NotificationIcon::Success, 3.f);
		}
		this->refreshSoon();
	});
}

// The fighter flies into the monster.
void BattleLayer::showHit(int slot, rules::Hit hit, bool again) {
	auto thing = battle::fighter(slot);
	if (!thing) return;
	auto target = monsterPosition(hit.monster, m_monsters.size());
	auto flying = packs::itemIcon(*thing, 40);
	flying->setPosition(fighterPosition(slot));
	m_content->addChild(flying, 10);
	if (again) {
		auto words = addText(m_content, "Again!", "goldFont.fnt", fighterPosition(slot) + CCPoint { 0, 50 }, 90, .7f);
		words->setZOrder(12);
		words->setColor({ 120, 255, 120 });
		words->runAction(CCFadeOut::create(.8f));
	}

	flying->runAction(CCRotateBy::create(.3f, 360));
	flying->runAction(CCSequence::create(
		CCEaseIn::create(CCMoveTo::create(.3f, target), 2),
		CallFuncExt::create([this, slot, hit, target, flying] {
			flying->setVisible(false);
			if (hit.paid > 0) {
				// Priced Attacks, above the fighter that attacked.
				auto words = addText(m_content, fmt::format("+{} Pack Score", battle::bigText(hit.paid)), "bigFont.fnt", fighterPosition(slot) + CCPoint { 0, 24 }, 110, .45f);
				words->setZOrder(12);
				words->setColor({ 255, 215, 70 });
				words->runAction(CCMoveBy::create(.6f, { 0, 16 }));
				words->runAction(CCFadeOut::create(.8f));
			}
			if (hit.broke && hit.left > 0) {
				auto words = addText(m_content, "Shield broken!", "goldFont.fnt", target + CCPoint { 0, 62 }, 140, .6f);
				words->setZOrder(12);
				words->runAction(CCFadeOut::create(.8f));
			}
			if (hit.blocked) {
				playSound("playSound_01.ogg");
				auto shield = shieldPicture(56);
				shield->setPosition(target);
				m_content->addChild(shield, 11);
				shield->runAction(CCSequence::create(CCDelayTime::create(.2f), CCScaleTo::create(.25f, 0), CCHide::create(), nullptr));
				auto words = addText(m_content, "Blocked!", "bigFont.fnt", target + CCPoint { 0, 38 }, 120, .7f);
				words->setZOrder(12);
				words->setColor({ 150, 205, 255 });
				words->runAction(CCFadeOut::create(.5f));
				return;
			}
			playSound(hit.left > 0 ? "playSound_01.ogg" : "explode_11.ogg");
			if (hit.critical) {
				auto words = addText(m_content, "Critical!", "goldFont.fnt", target - CCPoint { 0, 24 }, 120, .8f);
				words->setZOrder(12);
				words->runAction(CCFadeOut::create(.5f));
			}
			this->showDamage(hit, hit.boosted ? ccColor3B { 255, 200, 40 } : ccColor3B { 255, 90, 70 });
		}),
		nullptr
	));
}

// The monster shakes or disappears, and a number floats up.
void BattleLayer::showDamage(rules::Hit hit, ccColor3B color) {
	auto target = monsterPosition(hit.monster, m_monsters.size());
	this->showHealth(hit.monster, hit.left);
	auto words = fmt::format("-{}{}", battle::bigText(hit.damage), hit.boosted ? "!" : "");
	auto number = addText(m_content, words, "bigFont.fnt", target + CCPoint { 0, 30 }, 120, hit.boosted ? 1.f : .8f);
	number->setZOrder(11);
	number->setColor(color);
	number->runAction(CCMoveBy::create(.5f, { 0, 28 }));
	number->runAction(CCFadeOut::create(.5f));

	auto body = m_monsters[hit.monster].body;
	if (hit.left > 0) {
		body->runAction(CCSequence::create(
			CCMoveBy::create(.04f, { 7, 0 }), CCMoveBy::create(.08f, { -14, 0 }), CCMoveBy::create(.04f, { 7, 0 }), nullptr
		));
		return;
	}
	body->runAction(CCSequence::create(CCScaleTo::create(.2f, 0), CCHide::create(), nullptr));
	if (hit.score > 0) {
		auto prize = addText(m_content, fmt::format("+{} Pack Score", battle::bigText(hit.score)), "bigFont.fnt", target, 110, .5f);
		prize->setZOrder(12);
		prize->setColor({ 120, 255, 120 });
		prize->runAction(CCSequence::create(CCDelayTime::create(.6f), CCFadeOut::create(.3f), nullptr));
	}
	auto wave = CCCircleWave::create(10, 80, .4f, false, true);
	wave->setPosition(target);
	m_content->addChild(wave, 9);
}
