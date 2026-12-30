#include "RatePopup.hpp"
#include "Ratings.hpp"

using namespace geode::prelude;

RatePopup* RatePopup::create(GJGameLevel* level, std::function<void()> changed) {
	auto popup = new RatePopup();
	if (popup->init(level, std::move(changed))) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool RatePopup::init(GJGameLevel* level, std::function<void()> changed) {
	if (!Popup::init(380, 300)) return false;
	m_level = level;
	m_changed = std::move(changed);
	auto old = ratings::find(level->m_levelID.value());
	this->setTitle(old ? "Change this rating" : "Rate this level");

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);

	// The normal difficulties, with the demons under them.
	for (int i = 0; i < static_cast<int>(ratings::DIFFICULTIES.size()); i++) {
		bool demon = i >= ratings::FIRST_DEMON;
		int spot = demon ? i - ratings::FIRST_DEMON : i;
		int across = demon ? 5 : 6;
		auto face = GJDifficultySprite::create(ratings::DIFFICULTIES[i].face, GJDifficultyName::Short);
		auto button = CCMenuItemExt::createSpriteExtra(face, [this, i](auto) { this->choose(i); });
		button->setPosition({ 190 + (spot - (across - 1) / 2.f) * 54, demon ? 184.f : 239.f });
		menu->addChild(button);
		m_faces[i] = face;
	}

	m_name = CCLabelBMFont::create("", "goldFont.fnt");
	m_name->setPosition({ 190, 143 });
	m_mainLayer->addChild(m_name);

	auto addArrow = [&](float x, bool right) {
		auto picture = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		picture->setScale(.6f);
		picture->setFlipX(right);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, right](auto) {
			m_sparks = std::clamp(m_sparks + (right ? 1 : -1), 1, ratings::MOST_SPARKS);
			this->refresh();
		});
		button->setPosition({ x, 115 });
		menu->addChild(button);
		return button;
	};
	m_less = addArrow(130, false);
	m_more = addArrow(250, true);

	// Just rated, Featured, Epic, Legendary or Mythic, in a row with even gaps.
	float total = 0;
	for (int i = 0; i < static_cast<int>(m_glows.size()); i++) {
		m_glows[i] = CCLabelBMFont::create(ratings::GLOWS[i], "bigFont.fnt");
		m_glows[i]->setScale(.42f);
		total += m_glows[i]->getScaledContentSize().width;
	}
	float gap = (340 - total) / (m_glows.size() - 1);
	float left = 20;
	for (int i = 0; i < static_cast<int>(m_glows.size()); i++) {
		float width = m_glows[i]->getScaledContentSize().width;
		auto button = CCMenuItemExt::createSpriteExtra(m_glows[i], [this, i](auto) {
			m_glow = i;
			this->refresh();
		});
		button->setPosition({ left + width / 2, 78 });
		menu->addChild(button);
		left += width + gap;
	}

	auto addButton = [&](const char* name, const char* color, float x, bool rate) {
		auto picture = ButtonSprite::create(name, "goldFont.fnt", color, .8f);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, rate](auto) { this->finish(rate); });
		button->setPosition({ x, 33 });
		menu->addChild(button);
	};
	addButton(old ? "Save" : "Rate", "GJ_button_01.png", old ? 125 : 190, true);
	if (old) addButton("Unrate", "GJ_button_06.png", 255, false);

	if (old) {
		m_difficulty = old->difficulty;
		m_sparks = old->sparks;
		m_glow = old->glow;
	}
	this->refresh();
	return true;
}

void RatePopup::choose(int difficulty) {
	if (m_difficulty != difficulty) m_sparks = ratings::DIFFICULTIES[difficulty].sparks;
	m_difficulty = difficulty;
	this->refresh();
}

void RatePopup::refresh() {
	for (int i = 0; i < static_cast<int>(m_faces.size()); i++) {
		m_faces[i]->setColor(i == m_difficulty ? ccColor3B { 255, 255, 255 } : ccColor3B { 110, 110, 110 });
		// The one you picked shows its glow.
		m_faces[i]->updateFeatureState(static_cast<GJFeatureState>(i == m_difficulty ? m_glow : 0));
	}
	for (int i = 0; i < static_cast<int>(m_glows.size()); i++) {
		m_glows[i]->setColor(i == m_glow ? ccColor3B { 255, 255, 255 } : ccColor3B { 110, 110, 110 });
	}
	if (m_count) m_count->removeFromParent();
	m_count = nullptr;

	bool chosen = m_difficulty >= 0;
	bool demon = m_difficulty >= ratings::FIRST_DEMON;
	m_name->setString(chosen ? ratings::DIFFICULTIES[m_difficulty].name : "Pick a difficulty!");
	m_name->limitLabelWidth(200, .7f, .1f);
	m_less->setVisible(chosen && !demon && m_sparks > 1);
	m_more->setVisible(chosen && !demon && m_sparks < ratings::MOST_SPARKS);
	if (!chosen) return;
	m_count = ratings::count(m_sparks, m_level->isPlatformer(), 24);
	m_count->setPosition({ 190, 115 });
	m_mainLayer->addChild(m_count);
}

void RatePopup::finish(bool rate) {
	if (rate && m_difficulty < 0) {
		Notification::create("Pick a difficulty first!", NotificationIcon::Warning)->show();
		return;
	}
	if (rate) {
		ratings::rate(m_level, m_difficulty, m_sparks, m_glow);
		Notification::create("It's a Rated Unrated!", ratings::icon(m_level->isPlatformer(), 20))->show();
	}
	else {
		ratings::unrate(m_level->m_levelID.value());
		Notification::create("Not a Rated Unrated anymore", NotificationIcon::Success)->show();
	}
	// Closing deletes this popup, so take what's still needed first.
	auto changed = m_changed;
	this->onClose(nullptr);
	if (changed) changed();
}
