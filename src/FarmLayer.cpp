#include "FarmLayer.hpp"
#include "ShopPopup.hpp"
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

// The farmland gets a bit smaller when you have 6, so they all fit.
static bool isBigFarm() {
	return farm::plotCount() > farm::START_PLOTS;
}

static CCSize plotSize() {
	return isBigFarm() ? CCSize { 108, 70 } : CCSize { 124, 80 };
}

// Two rows, with 2 or 3 in each.
static CCPoint plotPosition(int index) {
	auto winSize = CCDirector::get()->getWinSize();
	int columns = farm::plotCount() / 2;
	float gap = isBigFarm() ? 114 : 140;
	float column = index % columns - (columns - 1) / 2.f;
	return {
		winSize.width / 2 - 20 + column * gap,
		winSize.height / 2 + (index < columns ? 44.f : -62.f)
	};
}

// The seed packets, on the right.
static CCPoint packetPosition(int crop) {
	auto winSize = CCDirector::get()->getWinSize();
	return {
		winSize.width - (crop % 2 == 0 ? 88.f : 34.f),
		winSize.height / 2 + (crop < 2 ? 22.f : -46.f)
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
	m_packets = CCNode::create();
	this->addChild(m_packets);

	auto help = CCLabelBMFont::create("Hold and drag\nto plant", "bigFont.fnt", 200, kCCTextAlignmentCenter);
	help->setScale(.28f);
	help->setPosition({ winSize.width - 61, winSize.height / 2 + 62 });
	this->addChild(help);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	this->addChild(menu, 2);

	// The shop, in the bottom left.
	auto shop = farm::picture("farm-shop", 62);
	auto shopButton = CCMenuItemExt::createSpriteExtra(shop, [this](auto) {
		ShopPopup::create([this] { this->refresh(); })->show();
	});
	shopButton->setPosition({ 44, 48 });
	menu->addChild(shopButton);
	auto shopText = CCLabelBMFont::create("Farming Shop", "bigFont.fnt");
	shopText->limitLabelWidth(76, .3f, .1f);
	shopText->setPosition({ 44, 13 });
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

	// Farm Points and money, in the top left.
	m_stats->removeAllChildren();
	auto addStat = [&](const char* text, float x, float y) {
		auto label = CCLabelBMFont::create(text, "bigFont.fnt");
		label->setAnchorPoint({ 0, .5f });
		label->limitLabelWidth(70, .5f, .1f);
		label->setPosition({ x, y });
		m_stats->addChild(label);
	};
	auto points = farm::picture("farm-point", 26);
	points->setPosition({ 60, winSize.height - 20 });
	m_stats->addChild(points);
	addStat(fmt::to_string(farm::points()).c_str(), 76, winSize.height - 20);
	addStat(farm::dollars(farm::money()).c_str(), 48, winSize.height - 44);

	// The seeds you have. Ones you've run out of are dark.
	m_packets->removeAllChildren();
	for (int crop = 0; crop < farm::CROP_COUNT; crop++) {
		auto position = packetPosition(crop);
		auto packet = farm::picture(farm::CROPS[crop].seeds, 42);
		packet->setPosition(position);
		if (farm::seeds(crop) < 1) packet->setColor({ 110, 110, 110 });
		m_packets->addChild(packet);

		auto count = CCLabelBMFont::create(fmt::format("x{}", farm::seeds(crop)).c_str(), "bigFont.fnt");
		count->limitLabelWidth(30, .4f, .1f);
		count->setPosition(position + CCPoint { 14, -20 });
		m_packets->addChild(count, 1);
	}

	m_plots->removeAllChildren();
	for (int i = 0; i < farm::plotCount(); i++) this->drawPlot(i);
}

void FarmLayer::drawPlot(int index) {
	auto position = plotPosition(index);
	auto size = plotSize();
	auto& plot = farm::plot(index);

	auto land = farm::picture("farmland", size.width);
	land->setPosition(position);
	m_plots->addChild(land);
	if (!plot.planted) return;

	auto& crop = farm::CROPS[plot.crop];
	int beaten = plot.levels.size();

	// A little sprout, then half grown, then ready.
	auto look = plot.isReady() ? crop.ripe : beaten * 3 >= crop.levels ? crop.growing : "crop-1";
	auto plant = farm::picture(look, size.width);
	plant->setPosition(position + CCPoint { 0, 8 });
	m_plots->addChild(plant, 1);

	auto text = CCLabelBMFont::create(plot.isReady()
		? "Click to harvest!"
		: fmt::format("requires: {} rated non auto levels beaten", crop.levels).c_str(), "bigFont.fnt");
	text->limitLabelWidth(size.width + 4, .4f, .1f);
	text->setPosition(position - CCPoint { 0, size.height / 2 + 5 });
	if (plot.isReady()) text->setColor({ 120, 255, 120 });
	m_plots->addChild(text, 2);

	if (!plot.isReady()) {
		auto progress = CCLabelBMFont::create(
			fmt::format("{} {}/{}", crop.name, beaten, crop.levels).c_str(), "goldFont.fnt"
		);
		progress->setScale(.4f);
		progress->setPosition(position - CCPoint { 0, size.height / 2 - 8 });
		m_plots->addChild(progress, 2);
	}
}

int FarmLayer::plotAt(CCPoint position) {
	auto size = plotSize();
	for (int i = 0; i < farm::plotCount(); i++) {
		auto middle = plotPosition(i);
		CCRect area(middle.x - size.width / 2, middle.y - size.height / 2, size.width, size.height + 10);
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
	for (int crop = 0; crop < farm::CROP_COUNT; crop++) {
		if (ccpDistance(position, packetPosition(crop)) > 27) continue;
		if (farm::seeds(crop) < 1) {
			Notification::create(
				fmt::format("Buy {} seeds in the Farming Shop first!", utils::string::toLower(farm::CROPS[crop].name)),
				NotificationIcon::Info
			)->show();
			return false;
		}
		this->letGo();
		m_dragCrop = crop;
		m_dragging = farm::picture(farm::CROPS[crop].seeds, 40);
		m_dragging->setPosition(position);
		m_dragging->setRotation(-12);
		this->addChild(m_dragging, 10);
		return true;
	}

	// Harvest a plant that's ready.
	int index = this->plotAt(position);
	if (index == -1) return false;
	auto& crop = farm::CROPS[farm::plot(index).crop];
	if (farm::harvest(index)) {
		playSound("gold02.ogg");
		Notification::create(
			fmt::format("+1 {}!", utils::string::toLower(crop.name)), farm::picture(crop.item, 18)
		)->show();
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

	int index = this->plotAt(touch->getLocation());
	if (index == -1) return;
	if (farm::plant(index, m_dragCrop)) {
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