#include "PacksLayer.hpp"
#include "AutoFuse.hpp"
#include "BattleLayer.hpp"
#include "Bonus.hpp"
#include "DojoPopup.hpp"
#include "Popups.hpp"
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

// TRY THIS: change how many packs the buy button can buy! 0 means as many as you can.
static constexpr int BUY_CHOICES[] = { 1, 5, 10, 50, 100, 0 };

PacksLayer* PacksLayer::create() {
	auto layer = new PacksLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

bool PacksLayer::init() {
	if (!CCLayer::init()) return false;
	bonus::countExtras();
	auto winSize = CCDirector::get()->getWinSize();

	auto background = createLayerBG();
	background->setColor({ 95, 60, 170 });
	this->addChild(background, -2);
	addSideArt(this, SideArt::Bottom);
	addBackButton(this);

	auto title = CCLabelBMFont::create("Packs", "goldFont.fnt");
	title->setPosition({ winSize.width / 2, winSize.height - 20 });
	this->addChild(title);

	m_content = CCNode::create();
	this->addChild(m_content);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	this->addChild(menu);
	auto addButton = [&](const char* name, const char* color, auto clicked) {
		auto button = CCMenuItemExt::createSpriteExtra(ButtonSprite::create(name, "goldFont.fnt", color, .8f), clicked);
		button->setPosition({ winSize.width / 2, 27 });
		menu->addChild(button);
		return button;
	};
	auto redraw = [this] { this->refresh(); };
	auto collection = addButton("Collection", "GJ_button_01.png", [redraw](auto) { CollectionPopup::create(redraw)->show(); });
	auto fuse = addButton("Fuse", "GJ_button_02.png", [redraw](auto) { FusePopup::create(redraw)->show(); });
	auto battle = addButton("Battle", "GJ_button_06.png", [](auto) { switchToScene(BattleLayer::create()); });
	auto dojo = addButton("Dojo", "GJ_button_03.png", [redraw](auto) { DojoPopup::create(redraw)->show(); });

	// Put them in a row in the middle, and shrink the row if it's too wide.
	CCMenuItemSpriteExtra* row[] = { fuse, collection, dojo, battle };
	float total = 30; // 3 gaps of 10
	for (auto button : row) total += button->getContentSize().width;
	float scale = std::min(1.f, (winSize.width - 110) / total);
	float x = (winSize.width - total * scale) / 2;
	for (auto button : row) {
		float width = button->getContentSize().width * scale;
		button->setScale(scale);
		button->m_baseScale = scale;
		button->setPositionX(x + width / 2);
		x += width + 10 * scale;
	}

	// The gear, in the bottom left.
	auto gearPicture = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
	gearPicture->setScale(36 / gearPicture->getContentSize().width);
	auto gear = CCMenuItemExt::createSpriteExtra(gearPicture, [](auto) { SettingsPopup::create()->show(); });
	gear->setPosition({ 28, 27 });
	menu->addChild(gear);

	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	return true;
}

// Also happens when you come back from a battle.
void PacksLayer::onEnter() {
	CCLayer::onEnter();
	this->refresh();
}

void PacksLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void PacksLayer::refresh() {
	// This runs after you open packs or close a menu, so it's a good time to auto-fuse.
	autofuse::run();
	m_content->removeAllChildren();
	auto winSize = CCDirector::get()->getWinSize();
	bool canOpen = packs::canOpen();

	auto score = CCLabelBMFont::create(
		fmt::format("Pack Score: {}/{}", packs::text(packs::score()), packs::text(packs::PACK_PRICE)).c_str(), "bigFont.fnt"
	);
	score->limitLabelWidth(260, .55f, .1f);
	score->setPosition({ winSize.width / 2, winSize.height - 48 });
	if (canOpen) score->setColor({ 120, 255, 120 });
	m_content->addChild(score);

	auto question = CCLabelBMFont::create(
		canOpen ? "Which pack do you want to open?" : "Beat levels to get more Pack Score!", "bigFont.fnt"
	);
	question->setScale(.4f);
	question->setPosition({ winSize.width / 2, winSize.height - 70 });
	m_content->addChild(question);

	// How much your collection helps, in the top right.
	auto times = CCLabelBMFont::create(fmt::format("Bonus: x{}", packs::text(bonus::times())).c_str(), "bigFont.fnt");
	times->setAnchorPoint({ 1, .5f });
	times->limitLabelWidth(110, .45f, .1f);
	times->setPosition({ winSize.width - 10, winSize.height - 18 });
	times->setColor({ 255, 230, 110 });
	m_content->addChild(times);
	auto why = CCLabelBMFont::create(
		battle::current().scoreTimes() > 1 ? fmt::format("{}", fmt::join(bonus::timesReasons(), ", ")).c_str() : "from your Collection", "bigFont.fnt"
	);
	why->setAnchorPoint({ 1, .5f });
	why->limitLabelWidth(110, .3f, .1f);
	why->setPosition({ winSize.width - 10, winSize.height - 32 });
	m_content->addChild(why);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_content->addChild(menu);

	// The info button, just to the right of the number.
	auto info = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	info->setScale(.8f);
	auto infoButton = CCMenuItemExt::createSpriteExtra(info, [](auto) { InfoPopup::create()->show(); });
	infoButton->setPosition(score->getPosition() + CCPoint { score->getScaledContentSize().width / 2 + 16, 0 });
	menu->addChild(infoButton);

	for (int pack = 0; pack < static_cast<int>(packs::all().size()); pack++) {
		float x = winSize.width / 2 + (pack - 1) * 140;
		auto picture = CCNode::create();
		picture->setContentSize({ 105, 144 });
		picture->setAnchorPoint({ .5f, .5f });
		auto art = packs::packPicture(pack, 144);
		art->setPosition({ 52.5f, 72 });
		if (!canOpen) static_cast<CCSprite*>(art)->setColor({ 110, 110, 110 });
		picture->addChild(art);

		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, pack](auto) { this->clickPack(pack); });
		button->setPosition({ x, winSize.height / 2 + 6 });
		menu->addChild(button);

		auto name = CCLabelBMFont::create(packs::all()[pack].name, "goldFont.fnt");
		name->limitLabelWidth(130, .6f, .1f);
		name->setPosition({ x, winSize.height / 2 - 79 });
		m_content->addChild(name);

		// How many to buy when you click the pack. Clicking this changes it.
		int amount = BUY_CHOICES[m_buy[pack]];
		auto words = amount == 0 ? std::string("Buy max") : fmt::format("Buy {}", amount);
		bool enough = packs::canOpen(std::max(amount, 1));
		auto buyPicture = ButtonSprite::create(words.c_str(), "goldFont.fnt", enough ? "GJ_button_01.png" : "GJ_button_04.png", .8f);
		buyPicture->setScale(.6f);
		auto buy = CCMenuItemExt::createSpriteExtra(buyPicture, [this, pack](auto) {
			m_buy[pack] = (m_buy[pack] + 1) % std::size(BUY_CHOICES);
			// Next frame, because this redraws the button that was just clicked.
			Loader::get()->queueInMainThread([self = Ref(this)] { self->refresh(); });
		});
		buy->setPosition({ x, winSize.height / 2 - 101 });
		menu->addChild(buy);
	}
}

// Buys as many as the button under the pack says.
void PacksLayer::clickPack(int pack) {
	int amount = BUY_CHOICES[m_buy[pack]];
	if (amount == 1 || !packs::canOpen()) this->choose(pack); // this also says if you can't pay for one
	else if (amount == 0) this->openMany(pack, INT_MAX);
	else if (packs::canOpen(amount)) this->openMany(pack, amount);
	else {
		Notification::create(fmt::format(
			"You need {} more Pack Score to buy {}!", packs::text(packs::PACK_PRICE * amount - packs::score()), amount
		), NotificationIcon::Info)->show();
	}
}

void PacksLayer::choose(int pack) {
	auto opened = packs::open(pack);
	if (!opened) {
		Notification::create(
			fmt::format("You need {} more Pack Score!", packs::text(packs::PACK_PRICE - packs::score())), NotificationIcon::Info
		)->show();
		return;
	}
	// Next frame, because this redraws the button that was just clicked.
	Loader::get()->queueInMainThread([self = Ref(this), pack, opened] {
		self->refresh();
		OpenPopup::create(
			{ pack, opened->item }, opened->isNew, [self, pack] { self->choose(pack); }, [self, pack] { self->openMany(pack, INT_MAX); }
		)->show();
	});
}

void PacksLayer::openMany(int pack, int most) {
	std::vector<MaxPopup::Got> got(packs::all()[pack].items.size());
	int count = 0;
	while (count < most) {
		auto opened = packs::open(pack);
		if (!opened) break;
		got[opened->item].amount++;
		if (opened->isNew) got[opened->item].isNew = true;
		count++;
	}
	if (count == 0) return;
	Loader::get()->queueInMainThread([self = Ref(this), pack, got, count] {
		self->refresh();
		MaxPopup::create(pack, got, count)->show();
	});
}