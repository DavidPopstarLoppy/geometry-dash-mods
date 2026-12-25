#include "PacksLayer.hpp"
#include "Bonus.hpp"
#include "Popups.hpp"
#include <Geode/ui/General.hpp>

using namespace geode::prelude;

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
	auto collection = CCMenuItemExt::createSpriteExtra(ButtonSprite::create("Collection"), [](auto) {
		CollectionPopup::create()->show();
	});
	collection->setPosition({ winSize.width / 2, 27 });
	menu->addChild(collection);

	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	this->refresh();
	return true;
}

void PacksLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

void PacksLayer::refresh() {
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

		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, pack](auto) { this->choose(pack); });
		button->setPosition({ x, winSize.height / 2 - 2 });
		menu->addChild(button);

		auto name = CCLabelBMFont::create(packs::all()[pack].name, "goldFont.fnt");
		name->limitLabelWidth(130, .6f, .1f);
		name->setPosition({ x, winSize.height / 2 - 88 });
		m_content->addChild(name);
	}
}

void PacksLayer::choose(int pack) {
	int item = packs::open(pack);
	if (item == -1) {
		Notification::create(
			fmt::format("You need {} more Pack Score!", packs::text(packs::PACK_PRICE - packs::score())), NotificationIcon::Info
		)->show();
		return;
	}
	OpenPopup::create(pack, item)->show();
	// Next frame, because this redraws the button that was just clicked.
	Loader::get()->queueInMainThread([self = Ref(this)] { self->refresh(); });
}