#include "DojoPopup.hpp"
#include "Battle.hpp"

using namespace geode::prelude;

static CCLabelBMFont* addText(
	CCNode* parent, const std::string& words, const char* font, CCPoint position, float width, float scale
) {
	auto label = CCLabelBMFont::create(words.c_str(), font);
	label->limitLabelWidth(width, scale, .1f);
	label->setPosition(position);
	parent->addChild(label, 1);
	return label;
}

static void addBack(CCNode* parent, CCSize size, ccColor3B color, GLubyte opacity) {
	auto back = CCScale9Sprite::create("square02b_001.png");
	back->setContentSize(size);
	back->setPosition(parent->getContentSize() / 2);
	back->setColor(color);
	back->setOpacity(opacity);
	parent->addChild(back);
}

DojoPopup* DojoPopup::create(std::function<void()> closed) {
	auto popup = new DojoPopup();
	popup->m_closed = std::move(closed);
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool DojoPopup::init() {
	if (!Popup::init(360, 270)) return false;
	this->setTitle("Dojo");
	addText(m_mainLayer, fmt::format(
		"Each rated level gives +{}, and demons give +{}! The max is x{}.",
		packs::text(rules::DOJO_LEVEL), packs::text(rules::DOJO_DEMON), packs::text(rules::DOJO_MAX)
	), "bigFont.fnt", { 180, 227 }, 330, .38f);
	addText(m_mainLayer, "They can't fight until you take them out.", "bigFont.fnt", { 180, 20 }, 330, .35f);
	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	this->refresh();
	return true;
}

void DojoPopup::onClose(CCObject* sender) {
	// Closing deletes this popup, so get everything ready first.
	if (m_closed) Loader::get()->queueInMainThread([closed = m_closed] { closed(); });
	Popup::onClose(sender);
}

// Next frame, because this redraws the button that was just clicked.
void DojoPopup::refreshSoon() {
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (self->getParent()) self->refresh();
	});
}

void DojoPopup::refresh() {
	m_page->removeAllChildren();
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_page->addChild(menu);
	for (int spot = 0; spot < rules::DOJO_SPOTS; spot++) this->addSpot(spot, menu);
}

void DojoPopup::addSpot(int spot, CCMenu* menu) {
	auto trained = dojo::inSpot(spot);
	CCPoint position(180 + (spot - (rules::DOJO_SPOTS - 1) / 2.f) * 160, 124);
	auto card = CCNode::create();
	card->setContentSize({ 146, 172 });
	card->setAnchorPoint({ .5f, .5f });

	if (!trained) {
		addBack(card, { 146, 172 }, { 0, 0, 0 }, 130);
		addText(card, "+", "bigFont.fnt", { 73, 98 }, 100, 1.4f);
		addText(card, "Pick who trains", "bigFont.fnt", { 73, 52 }, 126, .4f);
		auto button = CCMenuItemExt::createSpriteExtra(card, [this, spot](auto) {
			DojoPickPopup::create(spot, [self = Ref(this)] { self->refreshSoon(); })->show();
		});
		button->setPosition(position);
		menu->addChild(button);
		return;
	}

	auto color = packs::rarityColor(packs::get(trained->thing).rarity);
	addBack(card, { 146, 172 }, color, 150);
	card->setPosition(position);
	m_page->addChild(card, -1);

	auto icon = packs::itemIcon(trained->thing, 48);
	icon->setPosition({ 73, 138 });
	card->addChild(icon, 1);
	addText(card, packs::name(trained->thing), "bigFont.fnt", { 73, 102 }, 132, .45f);

	bool max = trained->times >= rules::DOJO_MAX;
	auto times = addText(
		card, fmt::format("x{}{}", packs::text(trained->times), max ? " MAX!" : ""), "goldFont.fnt", { 73, 82 }, 130, .7f
	);
	if (max) times->setColor({ 120, 255, 120 });
	addText(card, fmt::format("{} Attack", battle::bigText(dojo::damage(*trained))), "bigFont.fnt", { 73, 63 }, 130, .4f);

	// The bar fills up on the way to the max.
	float part = (trained->times - 1) / (rules::DOJO_MAX - 1);
	auto barBack = CCLayerColor::create({ 0, 0, 0, 150 }, 120, 8);
	barBack->setPosition({ 13, 45 });
	card->addChild(barBack, 1);
	auto bar = CCLayerColor::create({ 255, 200, 40, 255 }, 120 * std::clamp(part, 0.f, 1.f), 8);
	bar->setPosition({ 13, 45 });
	card->addChild(bar, 2);

	auto picture = ButtonSprite::create("Take out", "goldFont.fnt", "GJ_button_01.png", .8f);
	picture->setScale(.65f);
	auto button = CCMenuItemExt::createSpriteExtra(picture, [this, spot](auto) {
		dojo::takeOut(spot);
		this->refreshSoon();
	});
	button->setPosition(position + CCPoint { 0, -63 });
	menu->addChild(button);
}

DojoPickPopup* DojoPickPopup::create(int spot, std::function<void()> closed) {
	auto popup = new DojoPickPopup();
	popup->m_closed = std::move(closed);
	popup->m_spot = spot;
	popup->m_hasTrained = true;
	if (popup->init("Who trains?", "The number is how much attack it has.", packs::KIND_COUNT)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool DojoPickPopup::canUse(packs::Thing thing) { return packs::owned(thing) > 0; }
std::string DojoPickPopup::corner(packs::Thing thing) { return packs::text(packs::damage(thing)); }

void DojoPickPopup::picked(packs::Thing thing) {
	if (!dojo::put(m_spot, thing)) {
		Notification::create("You don't have any of these left!", NotificationIcon::Info)->show();
		return;
	}
	this->onClose(nullptr);
}

void DojoPickPopup::trainedPicked(int id) {
	auto trained = dojo::find(id);
	if (trained && trained->times >= rules::DOJO_MAX) {
		Notification::create("That one is as strong as it can get!", NotificationIcon::Info)->show();
		return;
	}
	if (dojo::putBack(m_spot, id)) this->onClose(nullptr);
}

TrainedPopup* TrainedPopup::create(int pack, int item, std::function<void(int id)> picked) {
	auto popup = new TrainedPopup();
	popup->m_picked = std::move(picked);
	if (popup->init(pack, item)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool TrainedPopup::init(int pack, int item) {
	if (!Popup::init(400, 250)) return false;
	m_pack = pack;
	m_item = item;
	this->setTitle("Which one?");
	addText(m_mainLayer, fmt::format("You trained more than one {}!", packs::get({ pack, item }).name),
		"bigFont.fnt", { 200, 207 }, 350, .4f);
	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	this->showPage();
	return true;
}

void TrainedPopup::turnPage(int direction) {
	m_number += direction;
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (self->getParent()) self->showPage();
	});
}

void TrainedPopup::showPage() {
	m_page->removeAllChildren();
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_page->addChild(menu);

	constexpr int PER_PAGE = 10;
	auto list = dojo::resting(m_pack, m_item);
	int count = list.size();
	int pages = std::max((count + PER_PAGE - 1) / PER_PAGE, 1);
	m_number = (m_number + pages) % pages;

	int onPage = std::min(count - m_number * PER_PAGE, PER_PAGE);
	for (int i = m_number * PER_PAGE; i < std::min(count, (m_number + 1) * PER_PAGE); i++) {
		auto& trained = list[i];
		int place = i % PER_PAGE;
		auto color = packs::rarityColor(packs::get(trained.thing).rarity);
		int inRow = std::min(onPage - place / 5 * 5, 5);
		float y = onPage > 5 ? 160.f - place / 5 * 88 : 122.f;
		CCPoint position(200 + (place % 5 - (inRow - 1) / 2.f) * 62, y);

		auto box = CCNode::create();
		box->setContentSize({ 50, 50 });
		box->setAnchorPoint({ .5f, .5f });
		addBack(box, { 50, 50 }, color, 150);
		auto icon = packs::itemIcon(trained.thing, 36);
		icon->setPosition({ 25, 25 });
		box->addChild(icon, 1);
		auto times = addText(box, fmt::format("x{}", packs::text(trained.times)), "goldFont.fnt", { 51, 5 }, 46, .5f);
		times->setAnchorPoint({ 1, .5f });
		times->setZOrder(2);

		auto button = CCMenuItemExt::createSpriteExtra(box, [this, id = trained.id](auto) {
			// Closing deletes this popup, so copy what to do next before that.
			auto picked = m_picked;
			int chosen = id;
			this->onClose(nullptr);
			picked(chosen);
		});
		button->setPosition(position);
		menu->addChild(button);

		auto name = addText(m_page, packs::name(trained.thing), "bigFont.fnt", position - CCPoint { 0, 33 }, 56, .3f);
		name->setColor(color);
		addText(m_page, fmt::format("{} Attack", battle::bigText(dojo::damage(trained))), "bigFont.fnt",
			position - CCPoint { 0, 43 }, 56, .28f);
	}

	if (pages < 2) return;
	for (int direction : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.8f);
		arrow->setFlipX(direction == 1);
		auto button = CCMenuItemExt::createSpriteExtra(arrow, [this, direction](auto) { this->turnPage(direction); });
		button->setPosition({ direction == 1 ? 378.f : 22.f, 116 });
		menu->addChild(button);
	}
}

FusePickPopup* FusePickPopup::create(packs::Thing thing, std::function<void()> fused) {
	auto popup = new FusePickPopup();
	popup->m_fused = std::move(fused);
	if (popup->init(thing)) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool FusePickPopup::init(packs::Thing thing) {
	if (!Popup::init(400, 270)) return false;
	m_thing = thing;
	this->setTitle(fmt::format("Pick {} to fuse!", packs::FUSE_COUNT));
	addText(m_mainLayer, "Their Dojo training gets averaged, and rounded up.", "bigFont.fnt", { 200, 228 }, 350, .35f);

	for (auto& trained : dojo::resting(thing)) m_choices.push_back({ trained.id, trained.times });
	for (int i = 0; i < std::min(packs::owned(thing), packs::FUSE_COUNT); i++) m_choices.push_back({});
	// If there are only 3, you need them all.
	if (static_cast<int>(m_choices.size()) == packs::FUSE_COUNT) {
		for (auto& choice : m_choices) choice.chosen = true;
	}

	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	this->showPage();
	return true;
}

int FusePickPopup::chosenCount() {
	return std::ranges::count_if(m_choices, [](auto& choice) { return choice.chosen; });
}

// Next frame, because this redraws the button that was just clicked.
void FusePickPopup::showPageSoon() {
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (self->getParent()) self->showPage();
	});
}

void FusePickPopup::showPage() {
	m_page->removeAllChildren();
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_page->addChild(menu);

	constexpr int PER_PAGE = 10;
	int count = m_choices.size();
	int pages = std::max((count + PER_PAGE - 1) / PER_PAGE, 1);
	m_number = (m_number + pages) % pages;
	int first = m_number * PER_PAGE;
	int onPage = std::min(count - first, PER_PAGE);
	auto color = packs::rarityColor(packs::get(m_thing).rarity);
	auto dark = color;
	for (GLubyte* part : { &dark.r, &dark.g, &dark.b }) *part /= 2;

	for (int place = 0; place < onPage; place++) {
		int index = first + place;
		auto& choice = m_choices[index];
		int inRow = std::min(onPage - place / 5 * 5, 5);
		float y = onPage > 5 ? 184.f - place / 5 * 68 : 150.f;
		CCPoint position(200 + (place % 5 - (inRow - 1) / 2.f) * 62, y);

		auto box = CCNode::create();
		box->setContentSize({ 50, 50 });
		box->setAnchorPoint({ .5f, .5f });
		// The ones you picked get a bright edge.
		if (choice.chosen) addBack(box, { 58, 58 }, { 255, 255, 100 }, 255);
		addBack(box, { 50, 50 }, choice.chosen ? color : dark, 255);
		auto icon = packs::itemIcon(m_thing, 36);
		icon->setPosition({ 25, 25 });
		box->addChild(icon, 1);
		auto times = addText(box, fmt::format("x{}", packs::text(choice.times)), "goldFont.fnt", { 51, 5 }, 46, .5f);
		times->setAnchorPoint({ 1, .5f });
		times->setZOrder(2);
		// So you don't fuse a trained fighter by accident.
		for (int slot = 0; slot < rules::TEAM_SIZE; slot++) {
			if (choice.id == 0 || battle::trainedFighter(slot) != choice.id) continue;
			addText(box, "On team", "bigFont.fnt", { 25, 45 }, 46, .3f)->setZOrder(2);
		}

		auto button = CCMenuItemExt::createSpriteExtra(box, [this, index](auto) { this->choose(index); });
		button->setPosition(position);
		menu->addChild(button);
	}

	bool ready = this->chosenCount() == packs::FUSE_COUNT;
	if (ready) {
		std::vector<double> all;
		for (auto& choice : m_choices) if (choice.chosen) all.push_back(choice.times);
		dojo::Trained result { 0, { m_thing.pack, m_thing.item, m_thing.kind + 1 }, rules::average(all) };
		auto words = addText(m_page, fmt::format(
			"You get: {} x{} ({} Attack)",
			packs::name(result.thing), packs::text(result.times), battle::bigText(dojo::damage(result))
		), "bigFont.fnt", { 200, 66 }, 360, .42f);
		words->setColor({ 120, 255, 120 });
	}
	else addText(m_page, fmt::format("Picked {}/{}", this->chosenCount(), packs::FUSE_COUNT), "bigFont.fnt", { 200, 66 }, 360, .42f);

	auto picture = ButtonSprite::create("Fuse", "goldFont.fnt", ready ? "GJ_button_01.png" : "GJ_button_04.png", .8f);
	auto button = CCMenuItemExt::createSpriteExtra(picture, [this](auto) { this->fuse(); });
	button->setPosition({ 200, 32 });
	menu->addChild(button);

	if (pages < 2) return;
	for (int direction : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.8f);
		arrow->setFlipX(direction == 1);
		auto turn = CCMenuItemExt::createSpriteExtra(arrow, [this, direction](auto) {
			m_number += direction;
			this->showPageSoon();
		});
		turn->setPosition({ direction == 1 ? 378.f : 22.f, 150 });
		menu->addChild(turn);
	}
}

void FusePickPopup::choose(int index) {
	auto& choice = m_choices[index];
	if (!choice.chosen && this->chosenCount() >= packs::FUSE_COUNT) {
		Notification::create(
			fmt::format("You already picked {}! Click one to put it back.", packs::FUSE_COUNT), NotificationIcon::Info
		)->show();
		return;
	}
	choice.chosen = !choice.chosen;
	this->showPageSoon();
}

void FusePickPopup::fuse() {
	int left = packs::FUSE_COUNT - this->chosenCount();
	if (left > 0) {
		Notification::create(fmt::format("Pick {} more!", left), NotificationIcon::Info)->show();
		return;
	}
	std::vector<int> ids;
	for (auto& choice : m_choices) if (choice.chosen && choice.id != 0) ids.push_back(choice.id);
	auto made = dojo::fuse(m_thing, ids);
	if (!made) return;
	FMODAudioEngine::sharedEngine()->playEffect("achievement_01.ogg");
	Notification::create(
		fmt::format("You made 1 {} x{}!", packs::name(made->thing), packs::text(made->times)), packs::itemIcon(made->thing, 20), 2.5f
	)->show();
	// Closing deletes this popup, so copy what to do next before that.
	auto fused = m_fused;
	this->onClose(nullptr);
	fused();
}
