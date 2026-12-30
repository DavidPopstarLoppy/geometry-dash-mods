#include "Filters.hpp"
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

static constexpr std::array LENGTHS = { "Tiny", "Short", "Medium", "Long", "XL", "Plat." };

bool Filters::any() const {
	return !difficulties.empty() || !lengths.empty() || !glows.empty() || uncompleted || completed || original || twoPlayer || coins || song > 0;
}

bool Filters::matches(const ratings::Rating& rating, GJGameLevel* level) const {
	if (!difficulties.empty() && !difficulties.contains(rating.difficulty)) return false;
	if (!lengths.empty() && !lengths.contains(level->m_levelLength)) return false;
	if (!glows.empty() && !glows.contains(rating.glow)) return false;
	if (uncompleted && ratings::isBeaten(rating.id)) return false;
	if (completed && !ratings::isBeaten(rating.id)) return false;
	if (original && level->m_originalLevel.value() != 0) return false;
	if (twoPlayer && !level->m_twoPlayerMode) return false;
	if (coins && level->m_coins <= 0) return false;
	if (song > 0 && level->m_songID != song) return false;
	return true;
}

bool matchesSearch(GJGameLevel* level, const std::string& search) {
	auto words = utils::string::toLower(utils::string::trim(search));
	if (words.empty() || words == fmt::to_string(level->m_levelID.value())) return true;
	return utils::string::toLower(std::string(level->m_levelName)).find(words) != std::string::npos
		|| utils::string::toLower(std::string(level->m_creatorName)).find(words) != std::string::npos;
}

FiltersPopup* FiltersPopup::create(Filters& filters, std::function<void()> changed) {
	auto popup = new FiltersPopup();
	if (popup->init(filters, std::move(changed))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool FiltersPopup::init(Filters& filters, std::function<void()> changed) {
	if (!Popup::init(400, 300)) return false;
	m_filters = &filters;
	m_changed = std::move(changed);
	this->setTitle("Filters");
	m_page = CCNode::create();
	m_mainLayer->addChild(m_page);
	this->showPage();
	return true;
}

// A choice is bright when it's on and grey when it's off.
template <class Sprite>
static CCMenuItemSpriteExtra* choice(Sprite* picture, bool on, std::function<bool()> press) {
	auto paint = [picture](bool lit) {
		picture->setColor(lit ? ccColor3B { 255, 255, 255 } : ccColor3B { 110, 110, 110 });
	};
	paint(on);
	return CCMenuItemExt::createSpriteExtra(picture, [paint, press = std::move(press)](auto) { paint(press()); });
}

// Adds something to the choices, or takes it away.
static bool flip(std::set<int>& choices, int one) {
	if (choices.erase(one)) return false;
	choices.insert(one);
	return true;
}

void FiltersPopup::showPage() {
	m_page->removeAllChildren();
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_page->addChild(menu);

	for (int i = 0; i < static_cast<int>(ratings::DIFFICULTIES.size()); i++) {
		bool demon = i >= ratings::FIRST_DEMON;
		int spot = demon ? i - ratings::FIRST_DEMON : i;
		int across = demon ? 5 : 6;
		auto face = GJDifficultySprite::create(ratings::DIFFICULTIES[i].face, GJDifficultyName::Short);
		face->setScale(.9f);
		auto button = choice(face, m_filters->difficulties.contains(i), [this, i] {
			bool on = flip(m_filters->difficulties, i);
			m_changed();
			return on;
		});
		button->setPosition({ 200 + (spot - (across - 1) / 2.f) * 52, demon ? 194.f : 242.f });
		menu->addChild(button);
	}

	for (int i = 0; i < static_cast<int>(LENGTHS.size()); i++) {
		auto label = CCLabelBMFont::create(LENGTHS[i], "bigFont.fnt");
		label->setScale(.5f);
		auto button = choice(label, m_filters->lengths.contains(i), [this, i] {
			bool on = flip(m_filters->lengths, i);
			m_changed();
			return on;
		});
		button->setPosition({ 200 + (i - 2.5f) * 60, 154 });
		menu->addChild(button);
	}

	auto addSwitch = [&](const char* name, bool Filters::* which, bool Filters::* opposite, float x, float y) {
		auto label = CCLabelBMFont::create(name, "bigFont.fnt");
		label->setScale(.45f);
		auto button = choice(label, m_filters->*which, [this, which, opposite] {
			m_filters->*which = !(m_filters->*which);
			// You can't look for only completed and only uncompleted levels together.
			if (opposite && m_filters->*which && m_filters->*opposite) {
				m_filters->*opposite = false;
				Loader::get()->queueInMainThread([self = Ref(this)] { self->showPage(); });
			}
			m_changed();
			return m_filters->*which;
		});
		button->setPosition({ x, y });
		menu->addChild(button);
	};
	addSwitch("Uncompleted", &Filters::uncompleted, &Filters::completed, 85, 127);
	addSwitch("Completed", &Filters::completed, &Filters::uncompleted, 205, 127);
	addSwitch("Original", &Filters::original, nullptr, 320, 127);
	addSwitch("2-Player", &Filters::twoPlayer, nullptr, 85, 101);
	addSwitch("Coins", &Filters::coins, nullptr, 180, 101);

	for (int i = 1; i < static_cast<int>(ratings::GLOWS.size()); i++) {
		auto label = CCLabelBMFont::create(ratings::GLOWS[i], "bigFont.fnt");
		label->setScale(.45f);
		auto button = choice(label, m_filters->glows.contains(i), [this, i] {
			bool on = flip(m_filters->glows, i);
			m_changed();
			return on;
		});
		button->setPosition({ 200 + (i - 2.5f) * 92, 72 });
		menu->addChild(button);
	}

	auto song = TextInput::create(130, "Custom song ID");
	song->setCommonFilter(CommonFilter::Uint);
	song->setMaxCharCount(9);
	song->setScale(.8f);
	song->setPosition({ 305, 100 });
	if (m_filters->song > 0) song->setString(fmt::to_string(m_filters->song));
	song->setCallback([this](const std::string& text) {
		m_filters->song = numFromString<int>(text).unwrapOr(0);
		m_changed();
	});
	m_page->addChild(song);

	auto addButton = [&](const char* name, const char* color, float x, auto clicked) {
		auto button = CCMenuItemExt::createSpriteExtra(ButtonSprite::create(name, "goldFont.fnt", color, .8f), clicked);
		button->setPosition({ x, 30 });
		menu->addChild(button);
	};
	addButton("Clear", "GJ_button_06.png", 145, [this](auto) {
		*m_filters = {};
		m_changed();
		// Next frame, because this deletes the button that was just clicked.
		Loader::get()->queueInMainThread([self = Ref(this)] { self->showPage(); });
	});
	addButton("OK", "GJ_button_01.png", 255, [this](auto) { this->onClose(nullptr); });
}
