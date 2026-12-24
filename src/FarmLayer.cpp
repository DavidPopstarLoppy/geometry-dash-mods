#include "FarmLayer.hpp"
#include "ShopPopup.hpp"
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

static constexpr float PLOT_WIDTH = 124;
static constexpr float PLOT_HEIGHT = 80;

// Two rows of two, in the middle of the screen.
static CCPoint plotPosition(int index) {
	auto winSize = CCDirector::get()->getWinSize();
	return {
		winSize.width / 2 + (index % 2 == 0 ? -70.f : 70.f),
		winSize.height / 2 + (index < 2 ? 50.f : -60.f)
	};
}

static void playSound(const char* file) {
	FMODAudioEngine::sharedEngine()->playEffect(file);
}

FarmLayer* FarmLayer::create() {
	auto layer = new FarmLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

bool FarmLayer::init() {
	if (!CCLayer::init()) return false;
	auto winSize = CCDirector::get()->getWinSize();

	auto background = createLayerBG();
	background->setColor({ 70, 150, 50 });
	this->addChild(background, -2);

	auto title = CCLabelBMFont::create("Level FARMing", "goldFont.fnt");
	title->setPosition({ winSize.width / 2, winSize.height - 20 });
	title->setScale(.85f);
	this->addChild(title);

	addBackButton(this);

	m_stats = CCNode::create();
	this->addChild(m_stats);
	m_plots = CCNode::create();
	this->addChild(m_plots);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	this->addChild(menu, 2);

	// The seeds, on the right.
	float right = winSize.width - 58;
	float middle = winSize.height / 2;

	auto help = CCLabelBMFont::create("Hold and drag\nto plant", "bigFont.fnt", 200, kCCTextAlignmentCenter);
	help->setScale(.28f);
	help->setPosition({ right, middle + 66 });
	this->addChild(help);

	m_packet = farm::picture("wheat-seeds", 48);
	m_packet->setPosition({ right, middle + 24 });
	this->addChild(m_packet);

	m_seedCount = CCLabelBMFont::create("", "bigFont.fnt");
	m_seedCount->setScale(.5f);
	m_seedCount->setPosition({ right + 26, middle + 4 });
	this->addChild(m_seedCount, 1);

	auto buy = CCNode::create();
	buy->setContentSize({ 84, 30 });
	buy->setAnchorPoint({ .5f, .5f });
	auto buyBack = CCScale9Sprite::create("GJ_button_01.png");
	buyBack->setContentSize({ 84, 30 });
	buyBack->setPosition({ 42, 15 });
	buy->addChild(buyBack);
	auto buyText = CCLabelBMFont::create(fmt::format("Buy: {}", farm::SEED_PRICE).c_str(), "bigFont.fnt");
	buyText->setScale(.42f);
	buyText->setPosition({ 34, 16 });
	buy->addChild(buyText);
	auto buyPoint = farm::picture("farm-point", 18);
	buyPoint->setPosition({ 69, 15 });
	buy->addChild(buyPoint);
	auto buyButton = CCMenuItemExt::createSpriteExtra(buy, [this](auto) { this->buySeed(); });
	buyButton->setPosition({ right, middle - 32 });
	menu->addChild(buyButton);

	// The shop, in the bottom left.
	auto shop = farm::picture("farm-shop", 62);
	auto shopButton = CCMenuItemExt::createSpriteExtra(shop, [this](auto) {
		ShopPopup::create([this] { this->refresh(); })->show();
	});
	shopButton->setPosition({ 48, 50 });
	menu->addChild(shopButton);
	auto shopText = CCLabelBMFont::create("Farming Shop", "bigFont.fnt");
	shopText->setScale(.3f);
	shopText->setPosition({ 48, 14 });
	this->addChild(shopText);

	this->setTouchEnabled(true);
	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	return true;
}

void FarmLayer::onEnter() {
	CCLayer::onEnter();
	this->refresh();
}

void FarmLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void FarmLayer::refresh() {
	auto winSize = CCDirector::get()->getWinSize();

	// Farm Points, money and wheat, in the top left.
	m_stats->removeAllChildren();
	auto addStat = [&](CCNode* icon, int amount, float y) {
		icon->setPosition({ 60, y });
		m_stats->addChild(icon);
		auto label = CCLabelBMFont::create(fmt::to_string(amount).c_str(), "bigFont.fnt");
		label->setAnchorPoint({ 0, .5f });
		label->limitLabelWidth(60, .5f, .1f);
		label->setPosition({ 76, y });
		m_stats->addChild(label);
	};
	addStat(farm::picture("farm-point", 26), farm::points(), winSize.height - 22);
	auto dollar = CCLabelBMFont::create("$", "goldFont.fnt");
	dollar->setScale(.8f);
	addStat(dollar, farm::money(), winSize.height - 50);
	addStat(farm::picture("wheat", 22), farm::wheat(), winSize.height - 78);

	m_seedCount->setString(fmt::format("x{}", farm::seeds()).c_str());
	auto shade = farm::seeds() > 0 ? ccColor3B { 255, 255, 255 } : ccColor3B { 110, 110, 110 };
	m_packet->setColor(shade);

	m_plots->removeAllChildren();
	for (int i = 0; i < farm::PLOTS; i++) this->drawPlot(i);
}

void FarmLayer::drawPlot(int index) {
	auto position = plotPosition(index);
	auto& plot = farm::plot(index);

	auto land = farm::picture("farmland", PLOT_WIDTH);
	land->setPosition(position);
	m_plots->addChild(land);
	if (!plot.planted) return;

	int beaten = plot.levels.size();
	auto crop = farm::picture(plot.isReady() ? "crop-3" : beaten > 0 ? "crop-2" : "crop-1", PLOT_WIDTH);
	crop->setPosition(position + CCPoint { 0, 8 });
	m_plots->addChild(crop, 1);

	auto text = CCLabelBMFont::create(plot.isReady()
		? "Click to harvest!"
		: fmt::format("requires: {} non auto levels beaten", farm::LEVELS_TO_GROW).c_str(), "bigFont.fnt");
	text->limitLabelWidth(PLOT_WIDTH + 6, .4f, .1f);
	text->setPosition(position - CCPoint { 0, PLOT_HEIGHT / 2 + 5 });
	if (plot.isReady()) text->setColor({ 120, 255, 120 });
	m_plots->addChild(text, 2);

	if (!plot.isReady()) {
		auto progress = CCLabelBMFont::create(fmt::format("{}/{}", beaten, farm::LEVELS_TO_GROW).c_str(), "goldFont.fnt");
		progress->setScale(.45f);
		progress->setPosition(position - CCPoint { 0, PLOT_HEIGHT / 2 - 9 });
		m_plots->addChild(progress, 2);
	}
}

void FarmLayer::buySeed() {
	if (farm::buySeed()) {
		playSound("buyItem01.ogg");
		this->refresh();
		return;
	}
	Notification::create(
		fmt::format("You need {} Farm Points! Get more Deserved Stars.", farm::SEED_PRICE), NotificationIcon::Error
	)->show();
}

int FarmLayer::plotAt(CCPoint position) {
	for (int i = 0; i < farm::PLOTS; i++) {
		auto middle = plotPosition(i);
		CCRect area(middle.x - PLOT_WIDTH / 2, middle.y - PLOT_HEIGHT / 2, PLOT_WIDTH, PLOT_HEIGHT + 10);
		if (area.containsPoint(position)) return i;
	}
	return -1;
}

void FarmLayer::registerWithTouchDispatcher() {
	CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

bool FarmLayer::ccTouchBegan(CCTouch* touch, CCEvent*) {
	auto position = touch->getLocation();

	// Pick up some seeds.
	if (ccpDistance(position, m_packet->getPosition()) < 34) {
		if (farm::seeds() < 1) {
			Notification::create("Buy some wheat seeds first!", NotificationIcon::Info)->show();
			return false;
		}
		this->letGo();
		m_dragging = farm::picture("wheat-seeds", 40);
		m_dragging->setPosition(position);
		m_dragging->setRotation(-12);
		this->addChild(m_dragging, 10);
		return true;
	}

	// Harvest wheat that's ready.
	int plot = this->plotAt(position);
	if (plot != -1 && farm::harvest(plot)) {
		playSound("gold02.ogg");
		Notification::create("+1 wheat!", farm::picture("wheat", 18))->show();
		this->refresh();
	}
	return false;
}

void FarmLayer::ccTouchMoved(CCTouch* touch, CCEvent*) {
	if (m_dragging) m_dragging->setPosition(touch->getLocation());
}

void FarmLayer::ccTouchEnded(CCTouch* touch, CCEvent*) {
	if (!m_dragging) return;
	this->letGo();

	int plot = this->plotAt(touch->getLocation());
	if (plot == -1) return;
	if (farm::plant(plot)) {
		playSound("playSound_01.ogg");
		this->refresh();
	}
	else Notification::create("Something is already growing there!", NotificationIcon::Info)->show();
}

void FarmLayer::ccTouchCancelled(CCTouch*, CCEvent*) {
	this->letGo();
}

void FarmLayer::letGo() {
	if (m_dragging) m_dragging->removeFromParent();
	m_dragging = nullptr;
}