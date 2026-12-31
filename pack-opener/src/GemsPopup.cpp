#include "GemsPopup.hpp"

using namespace geode::prelude;
using rules::Gem;

ccColor3B gemColor(Gem gem) {
	switch (gem) {
		case Gem::Red: return { 235, 50, 60 };
		case Gem::Blue: return { 50, 130, 255 };
		case Gem::Green: return { 50, 210, 90 };
		default: return { 255, 205, 40 };
	}
}

// Draws a shape. The corners go from -0.5 to 0.5.
static void addShape(CCDrawNode* node, std::vector<CCPoint> corners, float size, ccColor4F color) {
	for (auto& corner : corners) corner = CCPoint { corner.x * size, corner.y * size } + node->getContentSize() / 2;
	node->drawPolygon(corners.data(), corners.size(), color, 0, color);
}

static CCDrawNode* shapeNode(float size) {
	auto node = CCDrawNode::create();
	node->setContentSize({ size, size });
	node->setAnchorPoint({ .5f, .5f });
	return node;
}

CCNode* gemPicture(Gem gem, float size) {
	auto node = shapeNode(size);
	auto base = ccc4FFromccc3B(gemColor(gem));
	// Lighter if it's above 0, and darker if it's below 0.
	auto shade = [&](float amount) {
		auto mix = [&](float part) { return amount > 0 ? part + (1 - part) * amount : part * (1 + amount); };
		return ccColor4F { mix(base.r), mix(base.g), mix(base.b), 1 };
	};
	std::vector<CCPoint> outline = { { -.5f, .13f }, { 0, -.5f }, { .5f, .13f }, { .29f, .42f }, { -.29f, .42f } };
	addShape(node, outline, size * 1.16f, { 0, 0, 0, 1 });
	addShape(node, { { -.5f, .13f }, { -.2f, .13f }, { -.29f, .42f } }, size, shade(.25f));
	addShape(node, { { -.2f, .13f }, { .2f, .13f }, { .29f, .42f }, { -.29f, .42f } }, size, shade(.55f));
	addShape(node, { { .2f, .13f }, { .5f, .13f }, { .29f, .42f } }, size, shade(.1f));
	addShape(node, { { -.5f, .13f }, { 0, -.5f }, { -.2f, .13f } }, size, shade(0));
	addShape(node, { { -.2f, .13f }, { 0, -.5f }, { .2f, .13f } }, size, shade(.2f));
	addShape(node, { { .2f, .13f }, { 0, -.5f }, { .5f, .13f } }, size, shade(-.3f));
	return node;
}

CCNode* shieldPicture(float size) {
	auto node = shapeNode(size);
	std::vector<CCPoint> outline = {
		{ -.4f, .36f }, { -.4f, -.05f }, { -.25f, -.32f }, { 0, -.5f }, { .25f, -.32f }, { .4f, -.05f }, { .4f, .36f }, { 0, .5f }
	};
	addShape(node, outline, size * 1.2f, { 0, 0, 0, 1 });
	addShape(node, outline, size, { .85f, .93f, 1, 1 });
	addShape(node, outline, size * .74f, { .2f, .5f, .95f, 1 });
	return node;
}

CCNode* weakPicture(float size) {
	auto node = shapeNode(size);
	auto addArrow = [&](float big, ccColor4F color) {
		addShape(node, { { -.2f, -.02f }, { .2f, -.02f }, { .2f, .45f }, { -.2f, .45f } }, size * big, color);
		addShape(node, { { -.45f, 0 }, { 0, -.5f }, { .45f, 0 } }, size * big, color);
	};
	addArrow(1.25f, { 0, 0, 0, 1 });
	addArrow(1, { .8f, .35f, 1, 1 });
	return node;
}

GemsPopup* GemsPopup::create(std::function<void()> closed) {
	auto popup = new GemsPopup();
	popup->m_closed = std::move(closed);
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool GemsPopup::init() {
	if (!Popup::init(380, 280)) return false;
	this->setTitle("Gems");
	auto help = CCLabelBMFont::create(
		fmt::format("You can equip {}. You get one after level {}, then every {} levels!", rules::GEM_SPOTS, rules::FIRST_GEM, rules::LEVELS_PER_GEM).c_str(),
		"bigFont.fnt"
	);
	help->limitLabelWidth(340, .4f, .1f);
	help->setPosition({ 190, 238 });
	m_mainLayer->addChild(help);
	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	this->showPage();
	return true;
}

void GemsPopup::onClose(CCObject* sender) {
	// Closing deletes this popup, so get everything ready first.
	if (m_closed) Loader::get()->queueInMainThread([closed = m_closed] { closed(); });
	Popup::onClose(sender);
}

void GemsPopup::showPage() {
	m_page->removeAllChildren();
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_page->addChild(menu, 2);
	auto& now = battle::current();

	float y = 200;
	for (auto gem : rules::GEMS) {
		bool owned = now.owns(gem);
		bool equipped = now.has(gem);
		auto back = CCScale9Sprite::create("square02b_001.png");
		back->setContentSize({ 344, 46 });
		back->setPosition({ 190, y });
		back->setColor(equipped ? gemColor(gem) : ccColor3B { 0, 0, 0 });
		back->setOpacity(equipped ? 150 : 90);
		m_page->addChild(back);

		auto picture = gemPicture(gem, 28);
		picture->setPosition({ 42, y });
		m_page->addChild(picture, 1);

		auto addLine = [&](std::string words, const char* font, float lineY, float scale) {
			std::ranges::replace(words, '\n', ' ');
			auto label = CCLabelBMFont::create(words.c_str(), font);
			label->setAnchorPoint({ 0, .5f });
			label->limitLabelWidth(190, scale, .1f);
			label->setPosition({ 66, lineY });
			if (!owned) label->setOpacity(130);
			m_page->addChild(label, 1);
		};
		addLine(battle::gemName(gem), "goldFont.fnt", y + 10, .55f);
		addLine(battle::gemAbout(gem), "bigFont.fnt", y - 9, .35f);

		if (owned) {
			auto button = ButtonSprite::create(
				equipped ? "Take off" : "Equip", "goldFont.fnt", equipped ? "GJ_button_06.png" : "GJ_button_01.png", .8f
			);
			button->setScale(std::min(.7f, 76 / button->getContentSize().width));
			auto item = CCMenuItemExt::createSpriteExtra(button, [this, gem](auto) { this->clicked(gem); });
			item->setPosition({ 312, y });
			menu->addChild(item);
		}
		else {
			auto label = CCLabelBMFont::create("Not yet!", "bigFont.fnt");
			label->setScale(.35f);
			label->setOpacity(130);
			label->setPosition({ 312, y });
			m_page->addChild(label, 1);
		}
		y -= 51;
	}
}

void GemsPopup::clicked(Gem gem) {
	auto& now = battle::current();
	if (now.has(gem)) rules::unequip(now, gem);
	else if (!rules::equip(now, gem)) {
		Notification::create(
			fmt::format("You can only equip {}! Take one off first.", rules::GEM_SPOTS), NotificationIcon::Info
		)->show();
		return;
	}
	battle::save();
	// Next frame, because this redraws the button that was just clicked.
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (self->getParent()) self->showPage();
	});
}
