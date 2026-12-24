#include "CreatePackPopup.hpp"
#include "Packs.hpp"
#include <arcticwoof.currency-reward-api/API.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/MapPackCell.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Our packs use negative IDs in the game's list, so they can't mix with the real ones.
static GJMapPack* listItem(const packs::Pack& pack) {
	auto item = GJMapPack::create();
	item->m_packID = -pack.id;
	item->m_packName = pack.name;
	return item;
}

// Beating a level counts for your packs, even if you've beaten it before.
class $modify(MPPlayLayer, PlayLayer) {
	void levelComplete() {
		PlayLayer::levelComplete();

		// Practice mode and start positions don't count, and neither do the main levels or your own copies.
		if (m_isPracticeMode || m_isTestMode) return;
		if (m_level->m_levelType == GJLevelType::Main || m_level->m_levelType == GJLevelType::Editor) return;

		for (auto& pack : packs::levelBeaten(m_level->m_levelID.value())) {
			if (packs::isClaimed(pack)) continue;
			Notification::create(
				fmt::format("{}: {}/3 beaten!", pack.name, packs::beaten(pack)), NotificationIcon::Success, 2.5f
			)->show();
		}
	}
};

// The Map Packs menu: our packs, the plus button and the Map Coin counter.
class $modify(MPBrowserLayer, LevelBrowserLayer) {
	struct Fields {
		bool opened = false;
		CCLabelBMFont* coins = nullptr;
	};

	bool init(GJSearchObject* search) {
		if (!LevelBrowserLayer::init(search)) return false;
		if (search->m_searchType != SearchType::MapPack) return true;
		auto winSize = CCDirector::get()->getWinSize();

		auto menu = CCMenu::create();
		menu->setID("new-pack-menu"_spr);
		menu->setPosition({ winSize.width - 32, 85 });
		this->addChild(menu, 10);

		auto plus = CCMenuItemSpriteExtra::create(
			CCSprite::createWithSpriteFrameName("GJ_newBtn_001.png"), this, menu_selector(MPBrowserLayer::onNewPack)
		);
		plus->setID("new-pack-button"_spr);
		menu->addChild(plus);

		auto coin = packs::coin(24);
		coin->setPosition({ 24, winSize.height - 68 });
		this->addChild(coin, 10);

		m_fields->coins = CCLabelBMFont::create("0", "bigFont.fnt");
		m_fields->coins->setAnchorPoint({ 0, .5f });
		m_fields->coins->setPosition({ 40, winSize.height - 68 });
		this->addChild(m_fields->coins, 10);
		this->updateCoins();
		return true;
	}

	void updateCoins() {
		if (!m_fields->coins) return;
		m_fields->coins->setString(fmt::to_string(packs::totalCoins()).c_str());
		m_fields->coins->limitLabelWidth(40, .5f, .1f);
	}

	// Puts our packs at the top of the first page.
	void setupLevelBrowser(CCArray* items) {
		if (!items || !m_searchObject || m_searchObject->m_searchType != SearchType::MapPack
			|| m_searchObject->m_page != 0 || packs::all().empty()) {
			LevelBrowserLayer::setupLevelBrowser(items);
			return;
		}
		auto together = CCArray::create();
		for (auto& pack : packs::all()) together->addObject(listItem(pack));
		together->addObjectsFromArray(items);
		LevelBrowserLayer::setupLevelBrowser(together);
	}

	// Coming back from a level: check again how many you've beaten.
	void onEnter() {
		LevelBrowserLayer::onEnter();
		if (m_searchObject && m_searchObject->m_searchType == SearchType::MapPack && m_fields->opened
			&& m_searchObject->m_page == 0 && !packs::all().empty() && !CreatePackPopup::getOpen()) {
			this->loadPage(m_searchObject);
		}
		m_fields->opened = true;
	}

	void onNewPack(CCObject*) {
		CreatePackPopup::create([self = Ref(this)] { self->loadPage(self->m_searchObject); })->show();
	}
};

// Choosing a level in the normal search: View adds it to the pack.
class $modify(MPLevelCell, LevelCell) {
	void onClick(CCObject* sender) {
		auto popup = CreatePackPopup::getPicking();
		if (popup && m_level) popup->pick(m_level);
		else LevelCell::onClick(sender);
	}
};

// Going back from the search returns to the map pack you were making.
class $modify(MPSearchLayer, LevelSearchLayer) {
	void onBack(CCObject* sender) {
		if (auto popup = CreatePackPopup::getPicking()) popup->returnFromSearch();
		else LevelSearchLayer::onBack(sender);
	}

	void keyBackClicked() {
		if (auto popup = CreatePackPopup::getPicking()) popup->returnFromSearch();
		else LevelSearchLayer::keyBackClicked();
	}
};

// Finds the Map Packs menu that a cell is in.
static MPBrowserLayer* browserOf(CCNode* node) {
	for (; node; node = node->getParent()) {
		if (auto browser = typeinfo_cast<LevelBrowserLayer*>(node)) return static_cast<MPBrowserLayer*>(browser);
	}
	return nullptr;
}

// One map pack in the list. The game draws its own, and we draw ours.
class $modify(MPCell, MapPackCell) {
	void loadFromMapPack(GJMapPack* item) {
		if (!item || item->m_packID >= 0) {
			MapPackCell::loadFromMapPack(item);
			return;
		}
		m_mapPack = item;
		m_mainLayer->setVisible(true);
		m_backgroundLayer->setOpacity(255);
		this->drawPack();
	}

	void drawPack() {
		m_mainLayer->removeChildByID("my-pack"_spr);
		auto pack = packs::find(-m_mapPack->m_packID);
		if (!pack) return;

		auto box = CCNode::create();
		box->setID("my-pack"_spr);
		m_mainLayer->addChild(box);
		float middle = m_height / 2;

		auto face = GJDifficultySprite::create(pack->face, GJDifficultyName::Short);
		face->setPosition({ 28, middle });
		box->addChild(face);

		auto name = CCLabelBMFont::create(pack->name.c_str(), "bigFont.fnt");
		name->setAnchorPoint({ 0, .5f });
		name->limitLabelWidth(m_width - 210, .6f, .1f);
		name->setPosition({ 54, middle + 11 });
		box->addChild(name);

		bool claimed = packs::isClaimed(*pack);
		int beaten = claimed ? packs::LEVELS_PER_PACK : packs::beaten(*pack);

		auto progress = CCLabelBMFont::create(fmt::format("{}/3", beaten).c_str(), "goldFont.fnt");
		progress->setAnchorPoint({ 0, .5f });
		progress->setScale(.6f);
		progress->setPosition({ 54, middle - 12 });
		box->addChild(progress);

		// The coins are dark until you collect them.
		int coins = packs::coinsFor(pack->levels);
		if (coins == 0) {
			auto none = CCLabelBMFont::create("No coins (auto)", "bigFont.fnt");
			none->setAnchorPoint({ 0, .5f });
			none->setScale(.3f);
			none->setColor({ 170, 170, 170 });
			none->setPosition({ 100, middle - 12 });
			box->addChild(none);
		}
		for (int i = 0; i < coins; i++) {
			auto coin = packs::coin(18);
			coin->setPosition({ 108.f + i * 20, middle - 12 });
			if (!claimed) coin->setColor({ 120, 120, 120 });
			box->addChild(coin);
		}

		auto menu = CCMenu::create();
		menu->setPosition({ 0, 0 });
		box->addChild(menu);

		auto view = ButtonSprite::create("View");
		view->setScale(.7f);
		auto viewButton = CCMenuItemSpriteExtra::create(view, this, menu_selector(MPCell::onViewPack));
		viewButton->setPosition({ m_width - 66, middle });
		menu->addChild(viewButton);

		auto trash = CCSprite::createWithSpriteFrameName("GJ_trashBtn_001.png");
		trash->setScale(.55f);
		auto trashButton = CCMenuItemSpriteExtra::create(trash, this, menu_selector(MPCell::onDeletePack));
		trashButton->setPosition({ m_width - 20, middle });
		menu->addChild(trashButton);

		if (claimed || (coins == 0 && beaten == packs::LEVELS_PER_PACK)) {
			auto tick = CCSprite::createWithSpriteFrameName("GJ_completesIcon_001.png");
			tick->setPosition({ m_width - 124, middle });
			box->addChild(tick);
		}
		else if (beaten == packs::LEVELS_PER_PACK) {
			auto claim = ButtonSprite::create("Claim", "goldFont.fnt", "GJ_button_02.png");
			claim->setScale(.7f);
			auto claimButton = CCMenuItemSpriteExtra::create(claim, this, menu_selector(MPCell::onClaimPack));
			claimButton->setPosition({ m_width - 126, middle });
			menu->addChild(claimButton);
		}
	}

	void onViewPack(CCObject*) {
		auto pack = packs::find(-m_mapPack->m_packID);
		if (!pack) return;
		std::vector<int> ids;
		for (auto& level : pack->levels) ids.push_back(level.id);
		auto search = GJSearchObject::create(SearchType::MapPackOnClick, fmt::format("{}", fmt::join(ids, ",")));
		CCDirector::get()->pushScene(CCTransitionFade::create(.5f, LevelBrowserLayer::scene(search)));
	}

	void onDeletePack(CCObject*) {
		auto pack = packs::find(-m_mapPack->m_packID);
		if (!pack) return;
		createQuickPopup("Delete map pack?", fmt::format(
			"Do you want to delete <cy>{}</c>? You keep any Map Coins you got from it.", pack->name
		), "Cancel", "Delete", [id = pack->id, browser = Ref<LevelBrowserLayer>(browserOf(this))](auto, bool yes) {
			if (!yes) return;
			packs::remove(id);
			if (browser) browser->loadPage(browser->m_searchObject);
		});
	}

	void onClaimPack(CCObject* sender) {
		auto pack = packs::find(-m_mapPack->m_packID);
		if (!pack) return;
		int before = packs::totalCoins();
		int coins = packs::claim(*pack);
		if (coins <= 0) return;

		// The coins fly into a counter, like normal rewards.
		if (auto reward = arcticwoof::CurrencyQueue::createWithSprite(packs::coin(30), "map-coins"_spr, true)) {
			reward->setValue(before);
			reward->setCount(coins);
			reward->setColor({ 255, 90, 90 });
			auto button = static_cast<CCNode*>(sender);
			arcticwoof::CurrencyQueue::createEmptyLayer(button->getParent()->convertToWorldSpace(button->getPosition()));
		}
		if (auto browser = browserOf(this)) browser->updateCoins();

		// Redraw next frame, because this removes the button that was just clicked.
		Loader::get()->queueInMainThread([self = Ref(this)] { self->drawPack(); });
	}
};