#include "Popups.hpp"
#include "AutoFuse.hpp"
#include "Battle.hpp"
#include "Bonus.hpp"
#include "DojoPopup.hpp"

using namespace geode::prelude;

OpenPopup* OpenPopup::create(
	packs::Thing thing, bool isNew, std::function<void()> again, std::function<void()> max
) {
	auto popup = new OpenPopup();
	popup->m_again = std::move(again);
	popup->m_max = std::move(max);
	if (popup->init(thing, isNew)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool OpenPopup::init(packs::Thing thing, bool isNew) {
	if (!Popup::init(320, 290)) return false;
	m_thing = thing;
	m_isNew = isNew;
	this->setTitle(packs::all()[thing.pack].name);

	m_picture = packs::packPicture(thing.pack, 165);
	m_picture->setPosition({ 160, 155 });
	m_mainLayer->addChild(m_picture);

	// Shake faster and faster, then open.
	auto shakes = CCArray::create();
	for (float time : { .12f, .12f, .09f, .09f, .06f, .06f, .04f, .04f }) {
		shakes->addObject(CCRotateTo::create(time, 7));
		shakes->addObject(CCRotateTo::create(time, -7));
	}
	shakes->addObject(CallFuncExt::create([this] { this->reveal(); }));
	m_picture->runAction(CCSequence::create(shakes));
	return true;
}

void OpenPopup::reveal() {
	auto& item = packs::get(m_thing);
	auto color = packs::rarityColor(item.rarity);
	m_picture->setVisible(false);

	auto card = CCNode::create();
	card->setContentSize({ 140, 175 });
	card->setAnchorPoint({ .5f, .5f });
	card->setPosition({ 160, 155 });
	m_mainLayer->addChild(card, 2);

	// A coloured edge with a dark middle.
	for (bool edge : { true, false }) {
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize(edge ? CCSize { 140, 175 } : CCSize { 128, 163 });
		back->setPosition({ 70, 87.5f });
		back->setColor(edge ? color : ccColor3B { 30, 30, 45 });
		card->addChild(back);
	}

	auto icon = packs::itemIcon(m_thing, 68);
	icon->setPosition({ 70, 108 });
	card->addChild(icon);

	auto name = CCLabelBMFont::create(item.name, "bigFont.fnt");
	name->limitLabelWidth(118, .6f, .1f);
	name->setPosition({ 70, 50 });
	card->addChild(name);

	auto rarity = CCLabelBMFont::create(packs::rarityName(item.rarity), "bigFont.fnt");
	rarity->limitLabelWidth(118, .4f, .1f);
	rarity->setPosition({ 70, 28 });
	rarity->setColor(color);
	card->addChild(rarity);

	if (m_isNew) {
		auto fresh = CCLabelBMFont::create("NEW!", "goldFont.fnt");
		fresh->setScale(.7f);
		fresh->setRotation(-14);
		fresh->setPosition({ 18, 162 });
		card->addChild(fresh, 1);
	}

	card->setScale(.1f);
	card->runAction(CCEaseBackOut::create(CCScaleTo::create(.4f, 1)));

	auto wave = CCCircleWave::create(10, 170, .5f, false, true);
	wave->m_color = color;
	wave->setPosition({ 160, 155 });
	m_mainLayer->addChild(wave, 1);

	bool special = item.rarity >= packs::Rarity::Legendary;
	FMODAudioEngine::sharedEngine()->playEffect(special ? "achievement_01.ogg" : "gold02.ogg");
	this->addButtons();
}

// How many packs you can pay for.
static int packsLeft() {
	return static_cast<int>(packs::score() / packs::PACK_PRICE);
}

void OpenPopup::addButtons() {
	int left = packsLeft();
	auto words = CCLabelBMFont::create(
		left > 0 ? fmt::format("You can open {} more!", left).c_str()
			: fmt::format("You need {} more Pack Score to open another.", packs::text(packs::PACK_PRICE - packs::score())).c_str(),
		"bigFont.fnt"
	);
	words->limitLabelWidth(290, .4f, .1f);
	words->setPosition({ 160, 54 });
	m_mainLayer->addChild(words);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	auto addButton = [&](const char* name, const char* color, float x, auto clicked) {
		auto picture = ButtonSprite::create(name, "goldFont.fnt", color, .8f);
		picture->setScale(std::min(.8f, 92 / picture->getContentSize().width));
		auto button = CCMenuItemExt::createSpriteExtra(picture, clicked);
		button->setPosition({ x, 28 });
		menu->addChild(button);
	};
	addButton("Cancel", "GJ_button_06.png", 58, [this](auto) { this->onClose(nullptr); });

	// Closing deletes this popup, so copy what to do next before that.
	auto more = [this](const std::function<void()>& next) {
		if (!packs::canOpen()) {
			Notification::create("You don't have enough Pack Score!", NotificationIcon::Info)->show();
			return;
		}
		auto copy = next;
		this->onClose(nullptr);
		copy();
	};
	auto color = left > 0 ? "GJ_button_01.png" : "GJ_button_04.png"; // grey if you can't
	addButton("Open again", color, 160, [this, more](auto) { more(m_again); });
	addButton("Open max", color, 262, [this, more](auto) { more(m_max); });
}

MaxPopup* MaxPopup::create(int pack, const std::vector<Got>& got, int count) {
	auto popup = new MaxPopup();
	if (popup->init(pack, got, count)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool MaxPopup::init(int pack, const std::vector<Got>& got, int count) {
	if (!Popup::init(380, 270)) return false;
	this->setTitle(count == 1 ? "You opened 1 pack!" : fmt::format("You opened {} packs!", count));

	// Only show the things you got.
	std::vector<int> items;
	bool special = false;
	for (int i = 0; i < static_cast<int>(got.size()); i++) {
		if (got[i].amount < 1) continue;
		items.push_back(i);
		if (packs::get({ pack, i }).rarity >= packs::Rarity::Legendary) special = true;
	}

	int total = items.size();
	for (int i = 0; i < total; i++) {
		packs::Thing thing { pack, items[i] };
		auto color = packs::rarityColor(packs::get(thing).rarity);
		int row = i / 6;
		int inRow = std::min(total - row * 6, 6);
		float y = total > 6 ? 185.f - row * 82 : 145.f;
		CCPoint position(190 + (i % 6 - (inRow - 1) / 2.f) * 57, y);

		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 50, 50 });
		back->setPosition(position);
		back->setColor(color);
		back->setOpacity(150);
		m_mainLayer->addChild(back);
		auto icon = packs::itemIcon(thing, 36);
		icon->setPosition(position);
		m_mainLayer->addChild(icon, 1);

		auto amount = CCLabelBMFont::create(fmt::format("x{}", got[items[i]].amount).c_str(), "bigFont.fnt");
		amount->setAnchorPoint({ 1, .5f });
		amount->limitLabelWidth(44, .4f, .1f);
		amount->setPosition(position + CCPoint { 26, -19 });
		m_mainLayer->addChild(amount, 2);
		auto name = CCLabelBMFont::create(packs::get(thing).name, "bigFont.fnt");
		name->limitLabelWidth(53, .35f, .1f);
		name->setPosition(position - CCPoint { 0, 34 });
		name->setColor(color);
		m_mainLayer->addChild(name, 1);

		if (got[items[i]].isNew) {
			auto fresh = CCLabelBMFont::create("NEW!", "goldFont.fnt");
			fresh->setScale(.45f);
			fresh->setRotation(-14);
			fresh->setPosition(position + CCPoint { -14, 25 });
			m_mainLayer->addChild(fresh, 3);
		}
	}

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	auto picture = ButtonSprite::create("OK", "goldFont.fnt", "GJ_button_01.png", .8f);
	auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) { this->onClose(nullptr); });
	button->setPosition({ 190, 30 });
	menu->addChild(button);
	FMODAudioEngine::sharedEngine()->playEffect(special ? "achievement_01.ogg" : "gold02.ogg");
	return true;
}

InfoPopup* InfoPopup::create() {
	auto popup = new InfoPopup();
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool InfoPopup::init() {
	if (!Popup::init(400, 280)) return false;
	this->setTitle("How to get Pack Score");

	// These use the real numbers, so this list is always right.
	const std::pair<std::string, std::string> ways[] = {
		{ "Beat a rated level", fmt::format("+{} per Deserved Star", bonus::PER_DESERVED_STAR) },
		{ "Get a Spark or Bolt from a Rated Unrated", fmt::format("+{}", bonus::PER_SPARK) },
		{ fmt::format("Get {} Gold from Rated Unrateds", bonus::GOLD_PER_SCORE), "+1" },
		{ "Beat the daily level", fmt::format("{} times more", bonus::DAILY_TIMES) },
		{ "Beat the weekly demon", fmt::format("{} times more", bonus::WEEKLY_TIMES) },
		{ "Beat the event level", fmt::format("{} times more", bonus::EVENT_TIMES) },
		{ "Beat any demon", fmt::format("+{} extra", bonus::DEMON_EXTRA) },
		{ "Beat a main level", fmt::format("+{} per star", bonus::MAIN_LEVEL_PER_STAR) },
		{ "Beat a level in your Level Plan", fmt::format("+{} extra", bonus::LEVEL_PLAN_EXTRA) },
		{ "Finish a gauntlet", fmt::format("+{} extra", bonus::GAUNTLET_EXTRA) },
		{ "Get a Map Coin", fmt::format("+{}", bonus::PER_MAP_COIN) },
		{ "Get a user coin", fmt::format("+{}", bonus::PER_USER_COIN) },
		{ "Claim a 10, 15 or 20 diamond quest", fmt::format("+{}, {} or {}", bonus::forQuest(10), bonus::forQuest(15), bonus::forQuest(20)) },
		{ "Harvest a plant in Level FARMing", fmt::format("+{}", bonus::PER_CROP) },
		{ fmt::format("Sell plants for ${}", bonus::DOLLARS_PER_SCORE), "+1" },
		{ fmt::format("Get {} Mana Orbs", bonus::ORBS_PER_SCORE), "+1" },
		{ "Beat a Battle monster", fmt::format("+{} x its level", rules::MONSTER_PER_LEVEL) },
		{ fmt::format("Win a Battle level (x{} for bosses)", battle::current().bossBonus()), fmt::format("+{} x its level", rules::SCORE_PER_LEVEL) },
		{ fmt::format("Do {} damage with the Priced Attacks skill", rules::DAMAGE_PER_SCORE), "+1 (no bonuses)" },
		{ "Sell things in your Collection", fmt::format("+{} to +{}", packs::text(packs::sellPrice({ 0, 0 })), packs::text(packs::sellPrice({ 0, static_cast<int>(packs::all()[0].items.size()) - 1, packs::BEST_KIND }))) },
		{ "Each different collectable (not for selling)", fmt::format("+{}x bonus", packs::text(bonus::PER_COLLECTABLE)) },
		{ fmt::format("Every {} Battle levels (not for battles or selling)", rules::LEVELS_PER_DOUBLE), "x2 forever" },
		{ fmt::format("Every {} Battle EXP (not for selling)", rules::EXP_PER_SCORE), fmt::format("+{}x bonus", packs::text(rules::EXP_BONUS)) },
		{ fmt::format("Every {} Battle EXP", rules::EXP_PER_PRIZE), fmt::format("+{}", rules::EXP_PRIZE) }
	};

	float y = 238;
	for (auto& [way, amount] : ways) {
		auto left = CCLabelBMFont::create(way.c_str(), "bigFont.fnt");
		left->setAnchorPoint({ 0, .5f });
		left->limitLabelWidth(215, .36f, .1f);
		left->setPosition({ 22, y });
		m_mainLayer->addChild(left);

		auto right = CCLabelBMFont::create(amount.c_str(), "bigFont.fnt");
		right->setAnchorPoint({ 1, .5f });
		right->limitLabelWidth(135, .36f, .1f);
		right->setPosition({ 378, y });
		right->setColor({ 120, 255, 120 });
		m_mainLayer->addChild(right);
		y -= 9.1f;
	}

	auto note = CCLabelBMFont::create("Levels only count the first time you beat them!", "goldFont.fnt");
	note->setScale(.45f);
	note->setPosition({ 200, 17 });
	m_mainLayer->addChild(note);
	return true;
}

SettingsPopup* SettingsPopup::create() {
	auto popup = new SettingsPopup();
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool SettingsPopup::init() {
	if (!Popup::init(280, 150)) return false;
	this->setTitle("Packs Settings");

	auto name = CCLabelBMFont::create("Notifications", "bigFont.fnt");
	name->setAnchorPoint({ 0, .5f });
	name->setScale(.6f);
	name->setPosition({ 34, 82 });
	m_mainLayer->addChild(name);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	auto box = CCMenuItemExt::createTogglerWithStandardSprites(.9f, [](auto) { packs::setNews(!packs::newsOn()); });
	box->toggle(packs::newsOn());
	box->setPosition({ 228, 82 });
	menu->addChild(box);

	auto about = CCLabelBMFont::create(
		"Messages like \"+10 Pack Score\".\nYou still get everything when they're off!", "bigFont.fnt", 500, kCCTextAlignmentCenter
	);
	about->limitLabelWidth(240, .35f, .1f);
	about->setPosition({ 140, 38 });
	m_mainLayer->addChild(about);
	return true;
}

bool ItemsPopup::init(const char* title, const char* help, int kinds) {
	if (!Popup::init(420, 294)) return false;
	this->setTitle(title);
	m_kinds = kinds;

	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	m_items = CCMenu::create();
	m_items->setPosition({ 0, 0 });
	m_mainLayer->addChild(m_items);
	auto words = CCLabelBMFont::create(help, "bigFont.fnt");
	words->limitLabelWidth(380, .35f, .1f);
	words->setPosition({ 210, 253 });
	m_mainLayer->addChild(words);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	for (int direction : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.8f);
		arrow->setFlipX(direction == 1);
		auto button = CCMenuItemExt::createSpriteExtra(arrow, [this, direction](auto) {
			// The arrows change the pack, and the buttons at the bottom change the kind.
			int size = packs::all().size();
			int start = m_number / size * size;
			m_number = start + (m_number - start + direction + size) % size;
			this->showPageSoon();
		});
		button->setPosition({ direction == 1 ? 396.f : 24.f, 146 });
		menu->addChild(button);
	}

	m_number = this->bestPage();
	this->showPage();
	return true;
}

// The first page with something you can use, or the first page with something you've found.
int ItemsPopup::bestPage() {
	int packCount = packs::all().size();
	int best = -1;
	for (int page = 0; page < m_kinds * packCount; page++) {
		for (int i = 0; i < static_cast<int>(packs::all()[page % packCount].items.size()); i++) {
			packs::Thing thing { page % packCount, i, page / packCount };
			if (!packs::found(thing)) continue;
			if (this->canUse(thing)) return page;
			if (best == -1) best = page;
		}
	}
	return std::max(best, 0);
}

// Every click does something, so you always know why you can't use a thing.
void ItemsPopup::clicked(packs::Thing thing) {
	log::info("Clicked {}, you have {}", packs::name(thing), packs::owned(thing));
	if (packs::found(thing)) this->picked(thing);
	else Notification::create("You haven't found this one yet!", NotificationIcon::Info)->show();
}

// If you have more than one, ask which one.
void ItemsPopup::trainedClicked(packs::Thing thing) {
	auto list = dojo::resting(thing);
	if (list.empty()) {
		Notification::create(
			"You don't have a trained one! Train it in the Dojo, then take it out.", NotificationIcon::Info
		)->show();
	}
	else if (list.size() == 1) this->trainedPicked(list[0].id);
	else TrainedPopup::create(thing, [self = Ref(this)](int id) { self->trainedPicked(id); })->show();
}

// Next frame, because this redraws the button that was just clicked.
void ItemsPopup::showPageSoon() {
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (self->getParent()) self->showPage();
	});
}

void ItemsPopup::onClose(CCObject* sender) {
	// Closing deletes this popup, so get everything ready first.
	if (m_closed) Loader::get()->queueInMainThread([closed = m_closed] { closed(); });
	Popup::onClose(sender);
}

// Don't call this "draw"! The game already has a draw() that runs every frame, so all the
// buttons would be replaced before you could finish clicking one.
void ItemsPopup::showPage() {
	m_page->removeAllChildren();
	m_items->removeAllChildren();

	// The first 3 pages are the packs, then their Shiny versions, then Diamond, and so on.
	// The Trained button works with all of them.
	int packCount = packs::all().size();
	int kind = m_number / packCount;
	bool isTrained = m_trained;
	int packNumber = m_number % packCount;
	auto& pack = packs::all()[packNumber];
	int count = pack.items.size();
	int found = 0;

	for (int i = 0; i < count; i++) {
		packs::Thing thing { packNumber, i, kind };
		std::vector<dojo::Trained> trained;
		if (isTrained) trained = dojo::resting(thing);
		bool isFound = packs::found(thing);
		if (isTrained ? !trained.empty() : isFound) found++;
		bool bright = isTrained ? !trained.empty() : isFound && this->canUse(thing);
		auto color = packs::rarityColor(pack.items[i].rarity);
		CCPoint position(80.f + i % 6 * 52, i < 6 ? 181.f : 96.f);

		auto box = CCNode::create();
		box->setContentSize({ 46, 46 });
		box->setAnchorPoint({ .5f, .5f });
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 46, 46 });
		back->setPosition({ 23, 23 });
		back->setColor(bright ? color : ccColor3B { 40, 40, 40 });
		back->setOpacity(150);
		box->addChild(back);

		// Things you haven't found yet stay a mystery.
		if (isFound) {
			auto icon = packs::itemIcon(thing, 34);
			icon->setPosition({ 23, 23 });
			box->addChild(icon, 1);
			if (!bright) {
				auto shade = CCScale9Sprite::create("square02b_001.png");
				shade->setContentSize({ 46, 46 });
				shade->setPosition({ 23, 23 });
				shade->setColor({ 0, 0, 0 });
				shade->setOpacity(130);
				box->addChild(shade, 2);
			}
			auto amount = CCLabelBMFont::create(
				(isTrained ? fmt::format("x{}", trained.size()) : this->corner(thing)).c_str(), "bigFont.fnt"
			);
			amount->setAnchorPoint({ 1, .5f });
			amount->limitLabelWidth(42, .3f, .1f);
			amount->setPosition({ 47, 5 });
			box->addChild(amount, 3);
		}
		else {
			auto mystery = CCLabelBMFont::create("?", "bigFont.fnt");
			mystery->setScale(.7f);
			mystery->setOpacity(120);
			mystery->setPosition({ 23, 23 });
			box->addChild(mystery, 1);
		}

		auto button = CCMenuItemExt::createSpriteExtra(box, [this, thing, isTrained](auto) {
			if (isTrained) this->trainedClicked(thing);
			else this->clicked(thing);
		});
		button->setPosition(position);
		m_items->addChild(button);

		auto name = CCLabelBMFont::create(isFound ? pack.items[i].name : "???", "bigFont.fnt");
		name->limitLabelWidth(48, .3f, .1f);
		name->setPosition(position - CCPoint { 0, 31 });
		if (isFound) name->setColor(color);
		m_page->addChild(name, 1);
	}

	// A button for each kind. The one you're looking at is green.
	// Trained turns on and off by itself, so you can see trained Shiny ones.
	int buttonCount = m_kinds + (m_hasTrained ? 1 : 0);
	// They're in 2 rows, because 1 row would make them tiny.
	int firstRow = (buttonCount + 1) / 2;
	constexpr float gap = 98;
	auto buttonPosition = [&](int number) {
		bool isFirst = number < firstRow;
		int inRow = isFirst ? firstRow : buttonCount - firstRow;
		int place = isFirst ? number : number - firstRow;
		return CCPoint { 210 + (place - (inRow - 1) / 2.f) * gap, isFirst ? 43.f : 19.f };
	};
	for (int other = 0; other < buttonCount; other++) {
		bool isOn = other == m_kinds ? isTrained : other == kind;
		auto picture = ButtonSprite::create(
			other == m_kinds ? "Trained" : packs::kindName(other), "goldFont.fnt", isOn ? "GJ_button_01.png" : "GJ_button_04.png", .8f
		);
		picture->setScale(std::min(.6f, (gap - 8) / picture->getContentSize().width));
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, other, packCount](auto) {
			// The same pack, but another kind.
			if (other == m_kinds) m_trained = !m_trained;
			else m_number = other * packCount + m_number % packCount;
			this->showPageSoon();
		});
		button->setPosition(buttonPosition(other));
		m_items->addChild(button);
	}

	auto title = CCLabelBMFont::create(
		fmt::format("{}{}: {}/{}", (isTrained ? "Trained " : "") + packs::kindPrefix(kind), pack.name, found, count).c_str(), "goldFont.fnt"
	);
	title->setScale(.6f);
	title->setPosition({ 210, 235 });
	m_page->addChild(title);
}

CollectionPopup* CollectionPopup::create(std::function<void()> closed) {
	auto popup = new CollectionPopup();
	popup->m_closed = std::move(closed);
	popup->m_hasTrained = true;
	if (popup->init("Collection", "Click something to sell it!", packs::KIND_COUNT)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool CollectionPopup::canUse(packs::Thing thing) { return packs::owned(thing) > 0; }
std::string CollectionPopup::corner(packs::Thing thing) { return fmt::format("x{}", packs::owned(thing)); }

void CollectionPopup::picked(packs::Thing thing) {
	if (!this->canUse(thing)) {
		Notification::create("You don't have any of these left!", NotificationIcon::Info)->show();
		return;
	}
	SellPopup::create(thing, [self = Ref(this)] { self->showPageSoon(); })->show();
}

void CollectionPopup::trainedPicked(int id) {
	auto trained = dojo::find(id);
	if (!trained) return;
	double price = packs::sellPrice(trained->thing);
	createQuickPopup("Sell?", fmt::format(
		"Sell your trained <cy>{}</c> for <cg>{}</c> Pack Score? You <cr>lose</c> its x{} training.",
		packs::name(trained->thing), packs::text(price), packs::text(trained->times)
	), "Cancel", "Sell", [self = Ref(this), id, price](auto, bool yes) {
		if (!yes || !dojo::sell(id)) return;
		FMODAudioEngine::sharedEngine()->playEffect("gold02.ogg");
		packs::news(fmt::format("+{} Pack Score!", packs::text(price)), NotificationIcon::Success);
		self->showPageSoon();
	});
}

FusePopup* FusePopup::create(std::function<void()> closed) {
	auto popup = new FusePopup();
	popup->m_closed = std::move(closed);
	if (popup->init("Fuse", "Fuse 3 of the same to make a stronger one!", packs::KIND_COUNT)) {
		popup->addAutoButton();
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

// In the top right. It's gray until you find your first Vanguard.
void FusePopup::addAutoButton() {
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	auto picture = ButtonSprite::create("Auto-Fuse", "goldFont.fnt", autofuse::isUnlocked() ? "GJ_button_02.png" : "GJ_button_04.png", .8f);
	picture->setScale(76 / picture->getContentSize().width);
	auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) {
		if (autofuse::isUnlocked()) AutoFusePopup::create([self = Ref(this)] { self->showPageSoon(); })->show();
		else FLAlertLayer::create(
			"Auto-Fuse", fmt::format("It's <cr>locked</c>! Make your first <cy>{}</c> to unlock it.", packs::kindName(packs::BEST_KIND)), "OK"
		)->show();
	});
	button->setPosition({ 368, 272 });
	menu->addChild(button);
}

// Trained ones can be fused too, but not while they're in the dojo.
static int fusable(packs::Thing thing) {
	return packs::owned(thing) + static_cast<int>(dojo::resting(thing).size());
}

// Vanguard is the last kind, so those can't be fused.
bool FusePopup::canUse(packs::Thing thing) {
	return thing.kind < packs::BEST_KIND && fusable(thing) >= packs::FUSE_COUNT;
}

std::string FusePopup::corner(packs::Thing thing) {
	if (thing.kind == packs::BEST_KIND) return fmt::format("x{}", fusable(thing));
	return fmt::format("{}/{}", fusable(thing), packs::FUSE_COUNT);
}

void FusePopup::picked(packs::Thing thing) {
	auto name = packs::name(thing);
	if (thing.kind == packs::BEST_KIND) {
		Notification::create(fmt::format("{} is the strongest! You can't fuse it.", packs::kindName(packs::BEST_KIND)), NotificationIcon::Info)->show();
		return;
	}
	if (!this->canUse(thing)) {
		Notification::create(
			fmt::format("You need {} more {}!", packs::FUSE_COUNT - fusable(thing), name), NotificationIcon::Info
		)->show();
		return;
	}
	auto done = [self = Ref(this)] { self->showPageSoon(); };
	// If you don't have 3 normal ones, you need to use trained ones, so you have to pick.
	if (packs::mostFuses(thing) < 1) FusePickPopup::create(thing, done)->show();
	else FuseAskPopup::create(thing, done)->show();
}

FuseAskPopup* FuseAskPopup::create(packs::Thing thing, std::function<void()> fused) {
	auto popup = new FuseAskPopup();
	if (popup->init(thing, std::move(fused))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool FuseAskPopup::init(packs::Thing thing, std::function<void()> fused) {
	if (!Popup::init(400, 210)) return false;
	this->setTitle("Fuse?");
	m_fused = std::move(fused);
	packs::Thing result { thing.pack, thing.item, thing.kind + 1 };

	auto icon = packs::itemIcon(result, 50);
	icon->setPosition({ 100, 135 });
	m_mainLayer->addChild(icon);

	auto addLine = [&](const std::string& words, CCPoint position, float width, ccColor3B color) {
		auto label = CCLabelBMFont::create(words.c_str(), "bigFont.fnt");
		label->limitLabelWidth(width, .4f, .1f);
		label->setPosition(position);
		label->setColor(color);
		m_mainLayer->addChild(label);
		return label;
	};
	auto addInfo = [&](const std::string& words, float y, ccColor3B color) {
		addLine(words, { 145, y }, 200, color)->setAnchorPoint({ 0, .5f });
	};
	int owned = packs::owned(thing);
	addInfo(packs::name(result), 160, packs::rarityColor(packs::get(thing).rarity));
	addInfo(fmt::format("You have {} {}", owned, packs::name(thing)), 143, { 255, 255, 255 });
	addInfo(fmt::format("Sells for {} Pack Score", packs::text(packs::sellPrice(result))), 126, { 120, 255, 120 });
	addInfo(fmt::format("{} attack in battle", packs::text(packs::damage(result))), 109, { 255, 150, 130 });

	// Fusing can use up the ones that are fighting for you.
	int most = packs::mostFuses(thing);
	bool hasTrained = !dojo::resting(thing).empty();
	auto usesFighter = [&](int times) { return battle::spare(thing, -1) < times * packs::FUSE_COUNT; };
	auto warn = [&](const std::string& words) { addLine(words, { 200, 87 }, 360, { 255, 170, 60 }); };
	if (!hasTrained && usesFighter(1)) warn("This uses a fighter on your team!");
	else if (most >= 5 && usesFighter(5)) warn("Fuse 5 uses a fighter on your team!");
	else if (most >= 10 && usesFighter(10)) warn("Fuse 10 uses a fighter on your team!");
	else if (usesFighter(most)) warn("Fuse Max uses a fighter on your team!");

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	auto addButton = [&](const std::string& name, const std::string& words, float x, auto clicked, bool enough = true) {
		auto sprite = ButtonSprite::create(name.c_str(), "goldFont.fnt", enough ? "GJ_button_01.png" : "GJ_button_04.png", .8f);
		sprite->setScale(std::min(.9f, 82 / sprite->getContentSize().width));
		auto button = CCMenuItemExt::createSpriteExtra(sprite, clicked);
		button->setPosition({ x, 57 });
		menu->addChild(button);
		addLine(words, { x, 30 }, 84, { 255, 255, 255 });
	};
	auto uses = [](int times) { return fmt::format("Uses {}, makes {}", times * packs::FUSE_COUNT, times); };

	// With only 1 fuse left, Fuse Max would be the same as Fuse 1.
	bool showMax = most > 1 || hasTrained;
	float gap = 92;
	float left = 200 - (showMax ? 1.5f : 1.f) * gap;
	if (hasTrained) {
		addButton("Pick 3", "You choose which ones", left, [this, thing](auto) {
			// Closing deletes this popup, so copy what to do next before that.
			auto next = m_fused;
			auto picked = thing;
			this->onClose(nullptr);
			FusePickPopup::create(picked, next)->show();
		});
	}
	else addButton("Fuse 1", uses(1), left, [this, thing](auto) { this->fuse(thing, 1); });
	// These 2 are gray until you have enough.
	float x = left;
	for (int times : { 5, 10 }) {
		x += gap;
		bool enough = most >= times;
		int needed = times * packs::FUSE_COUNT;
		addButton(fmt::format("Fuse {}", times), enough ? uses(times) : fmt::format("Needs {}", needed), x, [this, thing, times, needed, enough](auto) {
			if (enough) this->fuse(thing, times);
			else Notification::create(
				fmt::format("You need {} more {}!", needed - packs::owned(thing), packs::name(thing)), NotificationIcon::Info
			)->show();
		}, enough);
	}
	if (showMax) addButton("Fuse Max", uses(most), x + gap, [this, thing, most](auto) { this->fuse(thing, most); });
	return true;
}

void FuseAskPopup::fuse(packs::Thing thing, int times) {
	auto made = packs::fuse(thing, times);
	if (!made) return;
	FMODAudioEngine::sharedEngine()->playEffect("achievement_01.ogg");
	packs::news(
		fmt::format("You made {} {}!", times, packs::name(*made)), packs::itemIcon(*made, 20), 2.5f
	);
	m_fused();
	this->onClose(nullptr);
}

ChoosePopup* ChoosePopup::create(int slot, std::function<void()> closed) {
	auto popup = new ChoosePopup();
	popup->m_closed = std::move(closed);
	popup->m_slot = slot;
	popup->m_hasTrained = true;
	if (popup->init("Who fights?", "The number is how much attack it has.", packs::KIND_COUNT)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool ChoosePopup::canUse(packs::Thing thing) { return battle::spare(thing, m_slot) > 0; }
std::string ChoosePopup::corner(packs::Thing thing) { return packs::text(packs::damage(thing)); }

void ChoosePopup::picked(packs::Thing thing) {
	if (!this->canUse(thing)) {
		Notification::create(
			packs::owned(thing) > 0 ? "That one is already on your team!" : "You don't have any of these left!", NotificationIcon::Info
		)->show();
		return;
	}
	battle::setFighter(m_slot, thing);
	this->onClose(nullptr);
}

void ChoosePopup::trainedPicked(int id) {
	for (int slot = 0; slot < battle::teamSize(); slot++) {
		if (slot == m_slot || battle::trainedFighter(slot) != id) continue;
		Notification::create("That one is already on your team!", NotificationIcon::Info)->show();
		return;
	}
	battle::setTrainedFighter(m_slot, id);
	this->onClose(nullptr);
}

SellPopup* SellPopup::create(packs::Thing thing, std::function<void()> sold) {
	auto popup = new SellPopup();
	if (popup->init(thing, std::move(sold))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool SellPopup::init(packs::Thing thing, std::function<void()> sold) {
	if (!Popup::init(300, 200)) return false;
	this->setTitle(packs::name(thing));
	m_sold = std::move(sold);

	auto icon = packs::itemIcon(thing, 50);
	icon->setPosition({ 60, 125 });
	m_mainLayer->addChild(icon);

	auto addLine = [&](const std::string& words, float y, ccColor3B color) {
		auto label = CCLabelBMFont::create(words.c_str(), "bigFont.fnt");
		label->setAnchorPoint({ 0, .5f });
		label->limitLabelWidth(180, .4f, .1f);
		label->setPosition({ 105, y });
		label->setColor(color);
		m_mainLayer->addChild(label);
	};
	int owned = packs::owned(thing);
	auto rarity = packs::get(thing).rarity;
	addLine(packs::rarityName(rarity), 150, packs::rarityColor(rarity));
	addLine(fmt::format("You have {}", owned), 133, { 255, 255, 255 });
	addLine(fmt::format("Sells for {} Pack Score", packs::text(packs::sellPrice(thing))), 116, { 120, 255, 120 });
	addLine(fmt::format("{} attack in battle", packs::text(packs::damage(thing))), 99, { 255, 150, 130 });

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);
	std::vector<std::pair<std::string, int>> choices = { { "Sell 1", 1 } };
	if (owned > 2) choices.push_back({ "Keep 1", owned - 1 });
	if (owned > 1) choices.push_back({ "Sell all", owned });

	int count = choices.size();
	for (int i = 0; i < count; i++) {
		auto [name, amount] = choices[i];
		float x = 150 + (i - (count - 1) / 2.f) * 92;
		auto sprite = ButtonSprite::create(name.c_str(), "goldFont.fnt", "GJ_button_01.png", .8f);
		sprite->setScale(std::min(1.f, 84 / sprite->getContentSize().width));
		auto button = CCMenuItemExt::createSpriteExtra(sprite, [this, thing, amount](auto) {
			if (!packs::sell(thing, amount)) return;
			FMODAudioEngine::sharedEngine()->playEffect("gold02.ogg");
			packs::news(
				fmt::format("+{} Pack Score!", packs::text(packs::sellPrice(thing) * amount)), NotificationIcon::Success
			);
			m_sold();
			this->onClose(nullptr);
		});
		button->setPosition({ x, 52 });
		menu->addChild(button);

		auto price = CCLabelBMFont::create(
			fmt::format("+{}", packs::text(packs::sellPrice(thing) * amount)).c_str(), "bigFont.fnt"
		);
		price->limitLabelWidth(84, .4f, .1f);
		price->setPosition({ x, 25 });
		price->setColor({ 120, 255, 120 });
		m_mainLayer->addChild(price);
	}
	return true;
}
