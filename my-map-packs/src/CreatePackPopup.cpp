#include "CreatePackPopup.hpp"

using namespace geode::prelude;

static CreatePackPopup* s_open = nullptr;

static constexpr std::array FACES = { "N/A", "Easy", "Normal", "Hard", "Harder", "Insane", "Hard Demon" };

static constexpr ccColor3B GREY = { 170, 170, 170 };
static constexpr ccColor3B GREEN = { 120, 255, 120 };
static constexpr ccColor3B RED = { 255, 110, 110 };

CreatePackPopup* CreatePackPopup::create(Function<void()> onCreated) {
	auto popup = new CreatePackPopup();
	if (popup->init(std::move(onCreated))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool CreatePackPopup::init(Function<void()> onCreated) {
	if (!Popup::init(420, 285)) return false;
	m_onCreated = std::move(onCreated);
	s_open = this;
	this->setTitle("New Map Pack");

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu, 1);

	m_name = TextInput::create(240, "Map pack name");
	m_name->setMaxCharCount(24);
	m_name->setPosition({ 210, 234 });
	m_mainLayer->addChild(m_name);

	// The blue button that opens the normal search.
	auto blue = ButtonSprite::create("Search", "bigFont.fnt", "GJ_button_02.png");
	blue->setScale(.6f);
	auto searchButton = CCMenuItemExt::createSpriteExtra(blue, [this](auto) { this->openSearch(); });
	searchButton->setPosition({ 372, 234 });
	menu->addChild(searchButton);

	// One row for each level: a box to type in, a search button, and what it found.
	for (int slot = 0; slot < packs::LEVELS_PER_PACK; slot++) {
		float y = 198.f - slot * 34;

		auto input = TextInput::create(150, "Level name or ID");
		input->setFilter("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ");
		input->setMaxCharCount(20);
		input->setPosition({ 95, y });
		input->setCallback([this, slot](auto&) {
			// You're typing something new, so forget the old level.
			if (m_searching == slot) this->stopSearching();
			m_slots[slot].level = {};
			this->say(slot, "Press search", GREY);
			this->updateWorth();
		});
		input->setEnterCallback([this, slot](auto&) { this->search(slot); });
		m_mainLayer->addChild(input);

		auto picture = CCSprite::createWithSpriteFrameName("gj_findBtn_001.png");
		picture->setScale(.75f);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, slot](auto) { this->search(slot); });
		button->setPosition({ 190, y });
		menu->addChild(button);

		auto label = CCLabelBMFont::create("", "bigFont.fnt");
		label->setAnchorPoint({ 0, .5f });
		label->setPosition({ 212, y });
		m_mainLayer->addChild(label);

		m_slots[slot].input = input;
		m_slots[slot].label = label;
		this->say(slot, fmt::format("Choose level {}", slot + 1), GREY);
	}

	// The difficulty faces.
	for (int face = 0; face < static_cast<int>(FACES.size()); face++) {
		auto sprite = GJDifficultySprite::create(face, GJDifficultyName::Short);
		sprite->setScale(.85f);
		m_faces.push_back(sprite);
		auto button = CCMenuItemExt::createSpriteExtra(sprite, [this, face](auto) { this->chooseFace(face); });
		button->setPosition({ 210.f + (face - 3) * 50, 92 });
		menu->addChild(button);
	}
	m_faceLabel = CCLabelBMFont::create("", "goldFont.fnt");
	m_faceLabel->setScale(.55f);
	m_faceLabel->setPosition({ 210, 60 });
	m_mainLayer->addChild(m_faceLabel);

	// What the pack is worth.
	m_worthLabel = CCLabelBMFont::create("", "bigFont.fnt");
	m_worthLabel->setAnchorPoint({ 0, .5f });
	m_worthLabel->setPosition({ 20, 28 });
	m_mainLayer->addChild(m_worthLabel);
	m_worthCoins = CCNode::create();
	m_mainLayer->addChild(m_worthCoins);

	auto create = ButtonSprite::create("Create");
	create->setScale(.85f);
	auto createButton = CCMenuItemExt::createSpriteExtra(create, [this](auto) { this->makePack(); });
	createButton->setPosition({ 350, 28 });
	menu->addChild(createButton);

	this->chooseFace(0);
	this->updateWorth();
	return true;
}

void CreatePackPopup::onClose(CCObject* sender) {
	this->stopSearching();
	if (s_open == this) s_open = nullptr;
	Popup::onClose(sender);
}

void CreatePackPopup::chooseFace(int face) {
	m_face = face;
	for (int i = 0; i < static_cast<int>(m_faces.size()); i++) {
		m_faces[i]->setColor(i == face ? ccColor3B { 255, 255, 255 } : ccColor3B { 90, 90, 90 });
	}
	m_faceLabel->setString(FACES[face]);
}

void CreatePackPopup::updateWorth() {
	m_worthCoins->removeAllChildren();

	std::vector<packs::PackLevel> levels;
	for (auto& slot : m_slots) {
		if (slot.level.id != 0) levels.push_back(slot.level);
	}
	if (levels.size() < packs::LEVELS_PER_PACK) {
		m_worthLabel->setString(fmt::format("{}/3 levels chosen", levels.size()).c_str());
		m_worthLabel->setScale(.45f);
		return;
	}

	int coins = packs::coinsFor(levels);
	if (coins == 0) {
		m_worthLabel->setString("Has an auto: no coins");
		m_worthLabel->setScale(.45f);
		return;
	}

	auto average = packs::average(levels);
	m_worthLabel->setString(fmt::format("Average {:.1f} =", average).c_str());
	m_worthLabel->setScale(.45f);

	float x = m_worthLabel->getPositionX() + m_worthLabel->getScaledContentSize().width + 16;
	for (int i = 0; i < coins; i++) {
		auto coin = packs::coin(22);
		coin->setPosition({ x + i * 24, 28 });
		m_worthCoins->addChild(coin);
	}
}

void CreatePackPopup::say(int slot, const std::string& text, ccColor3B color) {
	auto label = m_slots[slot].label;
	label->setString(text.c_str());
	label->limitLabelWidth(190, .45f, .1f);
	label->setColor(color);
}

void CreatePackPopup::search(int slot) {
	if (m_searching != -1) {
		if (m_searching != slot) this->say(slot, "Wait for the other search", GREY);
		return;
	}

	auto text = std::string(m_slots[slot].input->getString());
	utils::string::trimIP(text);
	if (text.empty()) {
		this->say(slot, "Type a level name or ID", RED);
		return;
	}
	m_slots[slot].level = {};
	this->updateWorth();

	// Names only look for rated levels. IDs find that exact level, and get checked after.
	bool isID = text.find_first_not_of("0123456789") == std::string::npos;
	auto search = GJSearchObject::create(
		SearchType::Search, text, "-", "-", 0, !isID,
		false, false, 0,
		false, false, false, false, false, false, false, false, false, false,
		0, 0, 0
	);

	m_searching = slot;
	m_searchKey = search->getKey();
	this->say(slot, "Searching...", GREY);

	auto manager = GameLevelManager::get();
	if (auto stored = manager->getStoredOnlineLevels(m_searchKey.c_str()); stored && stored->count() > 0) {
		this->found(stored);
		return;
	}
	m_oldDelegate = manager->m_levelManagerDelegate;
	manager->m_levelManagerDelegate = this;
	manager->getOnlineLevels(search);
}

// Gives the game's level loader back to whoever had it before us.
void CreatePackPopup::stopSearching() {
	m_searching = -1;
	auto manager = GameLevelManager::get();
	if (manager->m_levelManagerDelegate == this) manager->m_levelManagerDelegate = m_oldDelegate;
	m_oldDelegate = nullptr;
}

void CreatePackPopup::loadLevelsFinished(CCArray* levels, char const* key, int) {
	if (m_searching != -1 && m_searchKey == key) this->found(levels);
}

void CreatePackPopup::loadLevelsFailed(char const* key, int) {
	if (m_searching == -1 || m_searchKey != key) return;
	int slot = m_searching;
	this->stopSearching();
	this->say(slot, "Couldn't find that level", RED);
}

void CreatePackPopup::found(CCArray* levels) {
	int slot = m_searching;
	this->stopSearching();

	auto level = levels && levels->count() > 0 ? typeinfo_cast<GJGameLevel*>(levels->objectAtIndex(0)) : nullptr;
	if (!level) {
		this->say(slot, "Couldn't find that level", RED);
		return;
	}

	auto problem = this->problemWith(level);
	if (problem.empty()) this->fillSlot(slot, level);
	else this->say(slot, problem, RED);
}

// Why a level can't go in the pack, or nothing if it can.
std::string CreatePackPopup::problemWith(GJGameLevel* level) {
	std::string name = level->m_levelName;
	if (level->m_stars.value() <= 0) return name + " isn't rated!";
	for (auto& slot : m_slots) {
		if (slot.level.id == level->m_levelID.value()) return "You already added " + name;
	}
	return "";
}

void CreatePackPopup::fillSlot(int slot, GJGameLevel* level) {
	std::string name = level->m_levelName;
	m_slots[slot].level = { level->m_levelID.value(), name, packs::score(level) };
	this->say(slot, fmt::format("{} by {}", name, std::string(level->m_creatorName)), GREEN);
	this->updateWorth();
}

// The first row without a level, or -1 if they're all full.
int CreatePackPopup::emptySlot() {
	for (int slot = 0; slot < packs::LEVELS_PER_PACK; slot++) {
		if (m_slots[slot].level.id == 0) return slot;
	}
	return -1;
}

// Opens the game's normal search. This window waits underneath until you pick a level.
void CreatePackPopup::openSearch() {
	if (this->emptySlot() == -1) {
		Notification::create("You already have 3 levels! Type in a box to change one.", NotificationIcon::Info)->show();
		return;
	}
	if (m_searching != -1) {
		int slot = m_searching;
		this->stopSearching();
		this->say(slot, "Press search", GREY);
	}

	m_picking = true;
	m_sceneLevel = CCDirector::get()->sceneCount();
	CCDirector::get()->pushScene(CCTransitionFade::create(.5f, LevelSearchLayer::scene(0)));
	Notification::create("Press View on a level to add it!", NotificationIcon::Info)->show();
}

void CreatePackPopup::pick(GJGameLevel* level) {
	int slot = this->emptySlot();
	auto problem = this->problemWith(level);
	if (!problem.empty() || slot == -1) {
		Notification::create(problem, NotificationIcon::Error)->show();
		return;
	}
	m_slots[slot].input->setString(std::string(level->m_levelName));
	this->fillSlot(slot, level);
	Notification::create(fmt::format("Added {}!", std::string(level->m_levelName)), NotificationIcon::Success)->show();
	this->returnFromSearch();
}

void CreatePackPopup::returnFromSearch() {
	if (!m_picking) return;
	m_picking = false;
	// Wait a frame, because this closes the screen whose button was just clicked.
	Loader::get()->queueInMainThread([level = m_sceneLevel] {
		if (CCDirector::get()->sceneCount() > level) CCDirector::get()->popToSceneStackLevel(level);
	});
}

CreatePackPopup* CreatePackPopup::getOpen() {
	return s_open;
}

CreatePackPopup* CreatePackPopup::getPicking() {
	return s_open && s_open->m_picking ? s_open : nullptr;
}

CreatePackPopup::~CreatePackPopup() {
	if (s_open == this) s_open = nullptr;
}

void CreatePackPopup::makePack() {
	auto name = std::string(m_name->getString());
	utils::string::trimIP(name);
	if (name.empty()) {
		Notification::create("Give your map pack a name!", NotificationIcon::Error)->show();
		return;
	}

	std::vector<packs::PackLevel> levels;
	for (auto& slot : m_slots) {
		if (slot.level.id == 0) {
			Notification::create("Choose 3 rated levels first!", NotificationIcon::Error)->show();
			return;
		}
		levels.push_back(slot.level);
	}

	packs::add(name, m_face, levels);
	Notification::create("Map pack created!", NotificationIcon::Success)->show();
	m_onCreated();
	this->onClose(nullptr);
}