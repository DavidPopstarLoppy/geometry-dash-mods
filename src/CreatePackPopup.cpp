#include "CreatePackPopup.hpp"

using namespace geode::prelude;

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
	this->setTitle("New Map Pack");

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu, 1);

	m_name = TextInput::create(240, "Map pack name");
	m_name->setMaxCharCount(24);
	m_name->setPosition({ 210, 234 });
	m_mainLayer->addChild(m_name);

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

	auto average = packs::average(levels);
	m_worthLabel->setString(fmt::format("Average {:.1f} =", average).c_str());
	m_worthLabel->setScale(.45f);

	float x = m_worthLabel->getPositionX() + m_worthLabel->getScaledContentSize().width + 16;
	for (int i = 0; i < packs::coinsFor(average); i++) {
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

	std::string name = level->m_levelName;
	int id = level->m_levelID.value();
	if (level->m_stars.value() <= 0) {
		this->say(slot, name + " isn't rated!", RED);
		return;
	}
	for (auto& other : m_slots) {
		if (other.level.id == id) {
			this->say(slot, "You already added " + name, RED);
			return;
		}
	}

	m_slots[slot].level = { id, name, packs::score(level) };
	this->say(slot, fmt::format("{} by {}", name, std::string(level->m_creatorName)), GREEN);
	this->updateWorth();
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