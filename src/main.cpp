#include "Faces.hpp"
#include "RatePopup.hpp"
#include "RatedLayer.hpp"
#include "Ratings.hpp"
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/GJGameLevel.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelCell.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/utils/Keyboard.hpp>
#include <capeling.garage-stats-menu/stats_api.hpp>
#include <hiimjasmine00.user_data_api/Events.hpp>
#define USER_DATA_API_EVENTS
#include <hiimjasmine00.user_data_api/UserDataAPI.hpp>

using namespace geode::prelude;

// This level's rating, unless it isn't one or the game really rated it.
static const ratings::Rating* ratingOf(GJGameLevel* level) {
	if (!level || level->m_levelType == GJLevelType::Editor || level->m_levelType == GJLevelType::Main) return nullptr;
	if (level->m_stars.value() > 0) return nullptr;
	return ratings::find(level->m_levelID.value());
}

// Where the number goes under a difficulty face.
static CCPoint underFace(CCNode* face) {
	return face->getPosition() - CCPoint { 0, face->getContentSize().height * face->getScaleY() / 2 + 7 };
}

// ---------- The create menu ----------

// Where something is on the screen, measured from inside another node.
static CCRect rectInside(CCNode* space, CCNode* node) {
	auto box = node->boundingBox();
	auto low = space->convertToNodeSpace(node->getParent()->convertToWorldSpace(box.origin));
	auto high = space->convertToNodeSpace(node->getParent()->convertToWorldSpace({ box.getMaxX(), box.getMaxY() }));
	return { low.x, low.y, high.x - low.x, high.y - low.y };
}

class $modify(RUCreatorLayer, CreatorLayer) {
	bool init() {
		if (!CreatorLayer::init()) return false;

		// A green square like the other buttons, with a Spark, a Bolt and the name on it.
		auto top = CCNode::create();
		top->setContentSize({ 80, 80 });
		top->setAnchorPoint({ .5f, .5f });
		auto spark = ratings::icon(false, 43);
		spark->setPosition({ 28, 57 });
		top->addChild(spark);
		auto bolt = ratings::icon(true, 41);
		bolt->setPosition({ 57, 57 });
		top->addChild(bolt);
		float y = 27;
		for (auto word : { "Rated", "Unrateds" }) {
			auto label = CCLabelBMFont::create(word, "bigFont.fnt");
			label->limitLabelWidth(72, .46f, .1f);
			label->setPosition({ 40, y });
			top->addChild(label);
			y -= 14;
		}

		auto menu = CCMenu::create();
		menu->setID("rated-unrateds-menu"_spr);
		menu->setPosition({ 40, 100 });
		this->addChild(menu, 2);
		auto button = CCMenuItemSpriteExtra::create(CategoryButtonSprite::create(top), this, menu_selector(RUCreatorLayer::onRatedUnrateds));
		button->setID("rated-unrateds-button"_spr);
		menu->addChild(button);

		// Wait 2 frames, because other mods move the big buttons after 1.
		menu->setVisible(false);
		Loader::get()->queueInMainThread([self = Ref(this)] {
			Loader::get()->queueInMainThread([self] { self->placeButton(); });
		});
		return true;
	}

	// Goes to the left of Featured, the same size and just as far away as the others.
	// That makes the row longer, so the whole row moves over to stay in the middle.
	void placeButton() {
		auto menu = this->getChildByID("rated-unrateds-menu"_spr);
		if (!menu) return;
		menu->setVisible(true);
		auto button = static_cast<CCMenuItemSpriteExtra*>(menu->getChildByID("rated-unrateds-button"_spr));
		auto featured = this->getChildByIDRecursive("featured-button");
		auto lists = this->getChildByIDRecursive("lists-button");
		if (!button || !featured || !lists) return;

		auto first = rectInside(this, featured);
		auto second = rectInside(this, lists);
		float scale = first.size.width / button->getContentSize().width;
		button->setScale(scale);
		button->m_baseScale = scale;
		float half = (lists->getPositionX() - featured->getPositionX()) / 2;
		float row = featured->getPositionY();
		for (auto other : CCArrayExt<CCNode*>(featured->getParent()->getChildren())) {
			if (std::abs(other->getPositionY() - row) < 5) other->setPositionX(other->getPositionX() + half);
		}
		float x = first.getMidX() - (second.getMidX() - first.getMidX()) / 2;
		menu->setPosition({ x, first.getMidY() });
	}

	void onRatedUnrateds(CCObject*) {
		switchToScene(RatedLayer::create());
	}
};

// ---------- Level pages ----------

class $modify(RULevelInfoLayer, LevelInfoLayer) {
	struct Fields {
		Ref<CCSpriteFrame> normalFace;
	};

	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("LevelInfoLayer::init", "uproxide.more_difficulties");
	}

	bool init(GJGameLevel* level, bool challenge) {
		if (!LevelInfoLayer::init(level, challenge)) return false;
		this->showRating();

		if (ratings::canRate()) {
			this->addEventListener(MouseInputEvent(), [this](MouseInputData& data) {
				if (data.button != MouseInputData::Button::Right || data.action != MouseInputData::Action::Press) return false;
				return this->rightClicked();
			});
		}
		return true;
	}

	void setupLevelInfo() {
		LevelInfoLayer::setupLevelInfo();
		this->showRating();
	}

	void updateLabelValues() {
		LevelInfoLayer::updateLabelValues();
		this->showRating();
	}

	void levelDownloadFinished(GJGameLevel* level) {
		LevelInfoLayer::levelDownloadFinished(level);
		this->showRating();
	}

	void showRating() {
		if (!m_difficultySprite) return;
		this->removeChildByID("rating"_spr);
		this->removeChildByID("layout"_spr);
		if (!m_fields->normalFace) m_fields->normalFace = m_difficultySprite->displayFrame();

		if (m_level->m_stars.value() > 0) ratings::takeOff({ m_level->m_levelID.value() });
		auto rating = ratingOf(m_level);
		if (!rating) return;
		faces::dress(this, m_difficultySprite, *rating, GJDifficultyName::Long);
		auto count = ratings::count(rating->sparks, rating->platformer, 13);
		count->setID("rating"_spr);
		auto spot = underFace(m_difficultySprite);
		count->setPosition(spot);
		this->addChild(count, 5);
		if (rating->layout) {
			auto label = CCLabelBMFont::create("Layout", "goldFont.fnt");
			label->setID("layout"_spr);
			label->setScale(.45f);
			float top = m_difficultySprite->getContentSize().height * m_difficultySprite->getScaleY() / 2;
			label->setPosition(m_difficultySprite->getPosition() + CCPoint { 0, top + 8 });
			this->addChild(label, 5);
		}
		int all = ratings::goldWorth(*rating);
		if (all > 0) {
			// How much of the gold you have, under the number.
			auto label = CCLabelBMFont::create(fmt::format("{}/{}", ratings::goldFrom(*rating), all).c_str(), "bigFont.fnt");
			label->setScale(.3f);
			auto icon = ratings::goldIcon(12);
			float width = label->getScaledContentSize().width;
			label->setPosition({ -7, -12 });
			icon->setPosition({ -7 + width / 2 + 8, -12 });
			count->addChild(label);
			count->addChild(icon);
		}
		// The coins go under the numbers.
		float lowest = spot.y - (all > 0 ? 27 : 15);
		for (auto coin : CCArrayExt<CCNode*>(m_coins)) coin->setPositionY(std::min(coin->getPositionY(), lowest));
	}

	// The owner right clicks the difficulty to rate the level.
	bool rightClicked() {
		auto scene = CCDirector::get()->getRunningScene();
		if (!m_difficultySprite || this->getParent() != scene || scene->getChildByType<FLAlertLayer>(0)) return false;
		auto mouse = m_difficultySprite->convertToNodeSpace(getMousePos());
		auto size = m_difficultySprite->getContentSize();
		if (!CCRect(-5, -5, size.width + 10, size.height + 10).containsPoint(mouse)) return false;

		if (m_level->m_stars.value() > 0) {
			Notification::create("This level is already rated!", NotificationIcon::Info)->show();
			return true;
		}
		RatePopup::create(m_level, [self = Ref(this)] {
			if (!ratingOf(self->m_level) && self->m_fields->normalFace) {
				self->m_difficultySprite->setDisplayFrame(self->m_fields->normalFace);
				faces::undress(self, self->m_difficultySprite);
			}
			self->showRating();
		})->show();
		return true;
	}
};

// ---------- Levels in lists ----------

class $modify(RULevelCell, LevelCell) {
	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("LevelCell::loadCustomLevelCell", "geode.node-ids");
		(void)self.setHookPriorityAfterPost("LevelCell::loadFromLevel", "uproxide.more_difficulties");
	}

	void loadFromLevel(GJGameLevel* level) {
		LevelCell::loadFromLevel(level);
		auto box = ratingOf(level) ? m_mainLayer->getChildByID("difficulty-container") : nullptr;
		auto face = box ? typeinfo_cast<CCSprite*>(box->getChildByID("difficulty-sprite")) : nullptr;
		if (face) faces::hideOthers(box, face);
	}

	void loadCustomLevelCell() {
		LevelCell::loadCustomLevelCell();
		auto rating = ratingOf(m_level);
		auto box = rating ? m_mainLayer->getChildByID("difficulty-container") : nullptr;
		auto face = box ? typeinfo_cast<GJDifficultySprite*>(box->getChildByID("difficulty-sprite")) : nullptr;
		if (!face) return;

		face->setPositionY(face->getPositionY() + 6);
		faces::dress(box, face, *rating, GJDifficultyName::Short);
		auto count = ratings::count(rating->sparks, rating->platformer, 12);
		auto spot = underFace(face);
		count->setPosition(spot);
		box->addChild(count, 5);
		for (int i = 1; i <= 3; i++) {
			auto coin = box->getChildByID(fmt::format("coin-icon-{}", i));
			if (coin) coin->setPositionY(std::min(coin->getPositionY(), spot.y - 13));
		}
	}
};

// ---------- Beating levels ----------

static void showNewGold(GJGameLevel* level) {
	auto rating = ratingOf(level);
	if (!rating) return;
	int gold = ratings::collectGold(*rating);
	if (gold <= 0) return;
	Notification::create(fmt::format("+{} Gold!", gold), ratings::goldIcon(20), 2.f)->show();
}

// The game saves your percent when you crash or finish.
class $modify(RUGameLevel, GJGameLevel) {
	void savePercentage(int percent, bool isPracticeMode, int clicks, int attempts, bool isChkValid) {
		GJGameLevel::savePercentage(percent, isPracticeMode, clicks, attempts, isChkValid);
		showNewGold(this);
	}
};

class $modify(RUPlayLayer, PlayLayer) {
	void levelComplete() {
		// Check first, because beating the level changes this.
		auto rating = ratingOf(m_level);
		bool isNew = rating && !ratings::isBeaten(rating->id);
		PlayLayer::levelComplete();
		showNewGold(m_level);
		if (isNew) ratings::tellOthers();

		// Practice mode and start positions don't count.
		if (!isNew || m_isPracticeMode || m_isTestMode) return;
		rating = ratingOf(m_level);
		if (!rating) return;
		Notification::create(
			fmt::format("+{}!", ratings::text(rating->sparks, rating->platformer)), ratings::icon(rating->platformer, 20), 3.f
		)->show();
	}
};

// ---------- The garage and profiles ----------

// The garage's stats list can shorten big numbers (like 1.05K), so this swaps in the whole number.
static void showWholeNumber(CCNode* icon, int number) {
	auto row = icon->getParent();
	if (!row) return;
	for (auto child : CCArrayExt<CCNode*>(row->getChildren())) {
		if (auto label = typeinfo_cast<Label*>(child)) {
			label->setString(fmt::to_string(number).c_str());
			row->updateLayout();
			return;
		}
	}
}

// Garage: adds your totals to the list of stats in the top right.
class $modify(RUGarageLayer, GJGarageLayer) {
	bool init() {
		for (bool bolts : { false, true }) {
			int total = ratings::total(bolts);
			stats_api::registerStatItem(bolts ? "bolts"_spr : "sparks"_spr, [bolts, total]() -> CCNode* {
				auto icon = ratings::icon(bolts, 15);
				Loader::get()->queueInMainThread([icon = Ref<CCNode>(icon), total] { showWholeNumber(icon, total); });
				return icon;
			}, total, .375f);
		}
		int gold = ratings::totalGold();
		stats_api::registerStatItem("gold"_spr, [gold]() -> CCNode* {
			auto icon = ratings::goldIcon(15);
			Loader::get()->queueInMainThread([icon = Ref<CCNode>(icon), gold] { showWholeNumber(icon, gold); });
			return icon;
		}, gold, .375f);
		return GJGarageLayer::init();
	}
};

// Everyone's profile shows their totals. Other people's come from the User Data API mod,
// so both of you need to have it.
class $modify(RUProfilePage, ProfilePage) {
	static void onModify(auto& self) {
		(void)self.setHookPriorityAfterPost("ProfilePage::loadPageFromUserInfo", "geode.node-ids");
	}

	void loadPageFromUserInfo(GJUserScore* score) {
		ProfilePage::loadPageFromUserInfo(score);
		if (m_ownProfile) return this->showTotals(ratings::total(false), ratings::total(true));

		this->showTotals(0, 0);
		auto show = [this](GJUserScore* score) {
			auto data = user_data::get(score);
			if (data.isErr()) return;
			auto totals = data.unwrap();
			if (!totals.isObject()) return;
			this->showTotals(totals["sparks"].asInt().unwrapOr(0), totals["bolts"].asInt().unwrapOr(0));
		};
		// If they're still downloading, wait for them. This stops by itself when you close the profile.
		if (user_data::downloading(score)) this->addEventListener("totals"_spr, user_data::ProfileEvent(score->m_accountID), show);
		else show(score);
	}

	void showTotals(int64_t sparks, int64_t boltCount) {
		auto menu = m_mainLayer->getChildByID("stats-menu");
		if (!menu) return;

		for (bool bolts : { false, true }) {
			std::string labelID = bolts ? "bolts-label"_spr : "sparks-label"_spr;
			std::string iconID = bolts ? "bolts-icon"_spr : "sparks-icon"_spr;
			// The page can load twice, so clear out the old ones first.
			menu->removeChildByID(labelID);
			menu->removeChildByID(iconID);
			auto total = std::min<int64_t>(bolts ? boltCount : sparks, 9'999'999);
			if (total <= 0) continue;
			auto label = CCLabelBMFont::create(fmt::to_string(total).c_str(), "bigFont.fnt");
			label->setScale(.6f);
			label->setID(labelID);
			menu->addChild(label);
			auto icon = ratings::icon(bolts, 20);
			icon->setID(iconID);
			menu->addChild(icon);
		}
		menu->updateLayout();
	}
};

// ---------- New ratings every 5 minutes ----------

class UpdateTimer : public CCObject {
public:
	void tick(float) {
		ratings::download();
		ratings::checkForRated();
	}
};

class $modify(RUMenuLayer, MenuLayer) {
	bool init() {
		// Before the menu opens, because Pack Opener and Deserved Stars look at these when it does.
		ratings::tellOthers();
		if (!MenuLayer::init()) return false;
		ratings::checkForRated();
		static UpdateTimer* timer = nullptr;
		if (!timer) {
			timer = new UpdateTimer(); // stays until the game closes, on every screen
			CCDirector::get()->getScheduler()->scheduleSelector(
				schedule_selector(UpdateTimer::tick), timer, ratings::UPDATE_SECONDS, false
			);
		}
		return true;
	}
};
