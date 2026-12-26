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

// The tools, in the bottom right corner.
static CCPoint shovelPosition() {
	return { CCDirector::get()->getWinSize().width - 32, 36 };
}

static CCPoint canPosition() {
	return { CCDirector::get()->getWinSize().width - 88, 40 };
}

static void playSound(const char* file) {
	FMODAudioEngine::sharedEngine()->playEffect(file);
}

// Explains how to get Farm Points. It uses the real numbers, so it's always right.
static void showPointsInfo() {
	FLAlertLayer::create(nullptr, "Farm Points", fmt::format(
		"You get <cg>1 Farm Point</c> for every <cy>{} Deserved Stars</c>.\n"
		"Get Deserved Stars by beating <cy>rated levels</c>. Harder levels give more, and "
		"getting part of the way counts too!\n"
		"<cr>Autos</c> and beating a level again don't give any.\n"
		"Next Farm Point: <cg>{:.2f}</c> more Deserved Stars.",
		farm::STARS_PER_POINT, farm::starsToNextPoint()
	), "OK", nullptr, 360)->show();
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

	// The info button. refresh() moves it next to the number.
	auto info = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	info->setScale(.65f);
	m_infoButton = CCMenuItemExt::createSpriteExtra(info, [](auto) { showPointsInfo(); });
	menu->addChild(m_infoButton);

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
		return x + label->getScaledContentSize().width; // where the words end
	};
	auto points = farm::picture("farm-point", 26);
	points->setPosition({ 60, winSize.height - 20 });
	m_stats->addChild(points);
	float end = addStat(fmt::to_string(farm::points()).c_str(), 76, winSize.height - 20);
	m_infoButton->setPosition({ end + 14, winSize.height - 20 });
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

	auto shovel = farm::picture("shovel", 46);
	shovel->setPosition(shovelPosition());
	m_packets->addChild(shovel);

	// The watering can: how many you have, and how close you are to the next one.
	auto can = farm::picture("watering-can", 44);
	can->setPosition(canPosition());
	if (farm::waters() < 1) can->setColor({ 110, 110, 110 });
	m_packets->addChild(can);

	auto waters = CCLabelBMFont::create(fmt::format("x{}", farm::waters()).c_str(), "bigFont.fnt");
	waters->limitLabelWidth(30, .4f, .1f);
	waters->setPosition(canPosition() + CCPoint { 16, -14 });
	m_packets->addChild(waters, 1);

	auto next = CCLabelBMFont::create(
		fmt::format("{}/{} levels", farm::waterProgress(), farm::LEVELS_PER_WATER).c_str(), "goldFont.fnt"
	);
	next->limitLabelWidth(52, .4f, .1f);
	next->setPosition(canPosition() - CCPoint { 0, 29 });
	m_packets->addChild(next, 1);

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
		m_dragCrop = crop;
		this->hold(Tool::Seeds, farm::CROPS[crop].seeds, position);
		return true;
	}

	// Pick up a tool.
	if (ccpDistance(position, shovelPosition()) < 27) {
		this->hold(Tool::Shovel, "shovel", position);
		return true;
	}
	if (ccpDistance(position, canPosition()) < 27) {
		if (farm::waters() < 1) {
			Notification::create(
				fmt::format("Beat {} levels to fill the watering can!", farm::LEVELS_PER_WATER), NotificationIcon::Info
			)->show();
			return false;
		}
		this->hold(Tool::Water, "watering-can", position);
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
	switch (m_tool) {
		case Tool::Seeds: this->dropSeeds(index); break;
		case Tool::Shovel: this->dropShovel(index); break;
		case Tool::Water: this->dropWater(index); break;
	}
}

void FarmLayer::dropSeeds(int index) {
	if (farm::plant(index, m_dragCrop)) {
		playSound("playSound_01.ogg");
		this->refresh();
	}
	else Notification::create("Something is already growing there!", NotificationIcon::Info)->show();
}

void FarmLayer::dropShovel(int index) {
	auto& plot = farm::plot(index);
	if (!plot.planted) {
		Notification::create("Nothing is planted there!", NotificationIcon::Info)->show();
		return;
	}
	createQuickPopup("Dig it up?", fmt::format(
		"Do you want to delete this <cy>{}</c>? You <cr>don't</c> get the seeds back.",
		utils::string::toLower(farm::CROPS[plot.crop].name)
	), "Cancel", "Delete", [self = Ref(this), index](auto, bool yes) {
		if (!yes || !farm::dig(index)) return;
		playSound("playSound_01.ogg");
		self->refresh();
	});
}

void FarmLayer::dropWater(int index) {
	auto& plot = farm::plot(index);
	if (farm::water(index)) {
		playSound("gold02.ogg");
		Notification::create(
			plot.isReady() ? "Ready to harvest!" : "Your plant grew!", farm::picture("watering-can", 20)
		)->show();
		this->refresh();
	}
	else Notification::create(
		plot.planted ? "That plant is already ready to harvest!" : "Nothing is planted there!", NotificationIcon::Info
	)->show();
}

void FarmLayer::ccTouchCancelled(CCTouch*, CCEvent*) {
	this->letGo();
}

// Makes a picture that follows your mouse.
void FarmLayer::hold(Tool tool, const char* picture, CCPoint position) {
	this->letGo();
	m_tool = tool;
	m_dragging = farm::picture(picture, 42);
	m_dragging->setPosition(position);
	m_dragging->setRotation(-12);
	this->addChild(m_dragging, 10);
}

void FarmLayer::letGo() {
	if (m_dragging) m_dragging->removeFromParent();
	m_dragging = nullptr;
}