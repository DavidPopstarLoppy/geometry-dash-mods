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

	// A button for each mod with more faces. If you don't have either one, there are no buttons.
	std::vector<std::pair<faces::Set, const char*>> sets;
	if (faces::isInstalled(faces::Set::More)) sets.push_back({ faces::Set::More, "More Difficulties" });
	if (faces::isInstalled(faces::Set::Between)) sets.push_back({ faces::Set::Between, "Demons In Between" });
	if (!sets.empty()) sets.insert(sets.begin(), { faces::Set::Normal, "Normal" });
	float width = 0;
	for (auto& [set, name] : sets) {
		auto picture = ButtonSprite::create(name, "bigFont.fnt", "GJ_button_05.png", .8f);
		picture->setScale(.45f);
		m_tabs.push_back({ set, picture });
		width += picture->getScaledContentSize().width + 8;
	}
	float x = 190 - (width - 8) / 2;
	for (auto& [set, picture] : m_tabs) {
		float half = picture->getScaledContentSize().width / 2;
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, set](auto) { this->showSet(set); });
		button->setPosition({ x + half, 258 });
		menu->addChild(button);
		x += half * 2 + 8;
	}

	m_page = CCMenu::create();
	m_page->setPosition({ 0, 0 });
	m_mainLayer->addChild(m_page);

	m_name = CCLabelBMFont::create("", "goldFont.fnt");
	m_name->setPosition({ 190, 142 });
	m_mainLayer->addChild(m_name);

	auto addArrow = [&](float x, bool right) {
		auto picture = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		picture->setScale(.6f);
		picture->setFlipX(right);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, right](auto) {
			m_sparks = std::clamp(m_sparks + (right ? 1 : -1), 1, faces::mostSparks(m_look));
			this->refresh();
		});
		button->setPosition({ x, 115 });
		menu->addChild(button);
		return button;
	};
	m_less = addArrow(130, false);
	m_more = addArrow(250, true);

	// This is green when the level is a layout.
	m_layout = ButtonSprite::create("Layout", "bigFont.fnt", "GJ_button_05.png", .8f);
	m_layout->setScale(.55f);
	auto layout = CCMenuItemExt::createSpriteExtra(m_layout, [this](auto) {
		m_look.layout = !m_look.layout;
		this->refresh();
	});
	layout->setPosition({ 312, 115 });
	menu->addChild(layout);
	auto infoPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	infoPicture->setScale(.6f);
	auto info = CCMenuItemExt::createSpriteExtra(infoPicture, [](auto) {
		FLAlertLayer::create("Layouts", "Feature based on how good the Gameplay is", "OK")->show();
	});
	info->setPosition({ 357, 115 });
	menu->addChild(info);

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
			m_look.glow = i;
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
		m_look = *old;
		m_sparks = old->sparks;
	}
	auto set = old ? faces::setOf(m_look) : faces::Set::Normal;
	this->showSet(faces::isInstalled(set) ? set : faces::Set::Normal);
	return true;
}

static bool isSame(const ratings::Look& one, const ratings::Look& other) {
	return one.difficulty == other.difficulty && one.more == other.more && one.between == other.between;
}

// Shows one mod's faces. What you chose stays chosen.
void RatePopup::showSet(faces::Set set) {
	m_page->removeAllChildren();
	m_faces.clear();
	for (auto& [tab, picture] : m_tabs) {
		picture->updateBGImage(tab == set ? "GJ_button_01.png" : "GJ_button_05.png");
	}

	auto looks = faces::all(set);
	for (int i = 0; i < static_cast<int>(looks.size()); i++) {
		// The normal ones have the demons on their own row, and there are 3 rows of 10 in between demons.
		CCPoint spot;
		float scale = 1;
		if (set == faces::Set::Normal) {
			bool demon = i >= ratings::FIRST_DEMON;
			spot = demon ? CCPoint { 190 + (i - ratings::FIRST_DEMON - 2) * 54.f, 175 } : CCPoint { 190 + (i - 2.5f) * 54, 223 };
		}
		else if (set == faces::Set::More) {
			spot = CCPoint { 190 + (i - 1) * 80.f, 199 };
			scale = 1.2f;
		}
		else {
			spot = CCPoint { 190 + (i % 10 - 4.5f) * 35, 231 - i / 10 * 32.f };
			scale = .68f;
		}

		auto sprite = GJDifficultySprite::create(ratings::DIFFICULTIES[looks[i].difficulty].face, GJDifficultyName::Short);
		auto box = CCNode::create();
		box->setContentSize(sprite->getContentSize());
		box->setAnchorPoint({ .5f, .5f });
		box->setScale(scale);
		sprite->setPosition(box->getContentSize() / 2);
		box->addChild(sprite);
		auto button = CCMenuItemExt::createSpriteExtra(box, [this, look = looks[i]](auto) { this->choose(look); });
		button->setPosition(spot);
		m_page->addChild(button);
		m_faces.push_back({ looks[i], box, sprite });
	}
	this->refresh();
}

void RatePopup::choose(const ratings::Look& look) {
	if (!isSame(m_look, look)) m_sparks = faces::sparks(look);
	auto before = m_look;
	m_look = look;
	m_look.glow = before.glow;
	m_look.layout = before.layout;
	this->refresh();
}

void RatePopup::refresh() {
	for (auto& face : m_faces) {
		// The one you picked is bright and shows its glow.
		bool picked = isSame(face.look, m_look);
		auto look = face.look;
		look.glow = picked ? m_look.glow : 0;
		faces::dress(face.box, face.sprite, look, GJDifficultyName::Short);
		auto color = picked ? ccColor3B { 255, 255, 255 } : ccColor3B { 110, 110, 110 };
		face.sprite->setColor(color);
		if (auto extra = faces::extra(face.box)) extra->setColor(color);
	}
	for (int i = 0; i < static_cast<int>(m_glows.size()); i++) {
		m_glows[i]->setColor(i == m_look.glow ? ccColor3B { 255, 255, 255 } : ccColor3B { 110, 110, 110 });
	}
	m_layout->updateBGImage(m_look.layout ? "GJ_button_01.png" : "GJ_button_05.png");
	if (m_count) m_count->removeFromParent();
	m_count = nullptr;

	bool chosen = m_look.difficulty >= 0;
	bool canChange = chosen && faces::canChangeSparks(m_look);
	m_name->setString(chosen ? faces::name(m_look).c_str() : "Pick a difficulty!");
	m_name->limitLabelWidth(200, .7f, .1f);
	m_less->setVisible(canChange && m_sparks > 1);
	m_more->setVisible(canChange && m_sparks < faces::mostSparks(m_look));
	if (!chosen) return;
	m_count = ratings::count(m_sparks, m_level->isPlatformer(), 24);
	m_count->setPosition({ 190, 115 });
	m_mainLayer->addChild(m_count);
}

void RatePopup::finish(bool rate) {
	if (rate && m_look.difficulty < 0) {
		Notification::create("Pick a difficulty first!", NotificationIcon::Warning)->show();
		return;
	}
	if (rate) {
		ratings::rate(m_level, m_look, m_sparks);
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
