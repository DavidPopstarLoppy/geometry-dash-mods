#include "RatedLayer.hpp"
#include <Geode/ui/General.hpp>
#include <ctime>
#include <map>

using namespace geode::prelude;

static constexpr int PER_PAGE = 10;
static constexpr size_t ASK_FOR = 50; // how many levels to ask the server for at once
static constexpr float LIST_WIDTH = 356;

// TRY THIS: change what it says when you click the info button next to "Rated Unrateds"!
static constexpr const char* HOW_I_RATE =
	"Here's how I \"rate\" the levels:\n\n"
	"I rate generously, so a level that RobTop might see as not rate-worthy, I would, so I would rate it.\n\n"
	"Unlike RobTop, I won't make every single level in the whole entire world <cy>featured</c> like he does for some reason, only ones I think deserve to be better than just rated.\n\n"
	"For <co>epics</c>, I just find an amazing level, but it's not quite legendary.\n\n"
	"But for <cp>legendaries</c>, I make sure they are objectively AMAZING levels. Also, no other level is better, but it's not the best level in the world.\n\n"
	"But <cj>mythics</c> are the BEST RATING IN THE WORLD, so those are VERY special, and I will only give a few ever, probably.\n\n"
	"But even if your level doesn't get rated by RobTop or me and it's just a <cg>layout</c>, there's a whole tab for that!";

// What the server said about each level. This stays for a few minutes, so going back is fast.
struct Loaded {
	Ref<GJGameLevel> level; // nothing if the server doesn't have it anymore
	std::time_t when = 0;
};
static std::map<int, Loaded>& loaded() {
	static auto& levels = *new std::map<int, Loaded>(); // never deleted, because the game closes first
	return levels;
}

static bool isFresh(int id) {
	auto found = loaded().find(id);
	return found != loaded().end() && std::time(nullptr) - found->second.when < ratings::UPDATE_SECONDS;
}

// These stay the way you left them until you close the game.
static Filters s_filters;
static int s_tab = 0;
static bool s_layouts = false; // shows only layouts when it's on, and none of them when it's off

RatedLayer* RatedLayer::create() {
	auto layer = new RatedLayer();
	if (layer->init()) {
		layer->autorelease();
		return layer;
	}
	delete layer;
	return nullptr;
}

RatedLayer::~RatedLayer() {
	this->stopAsking();
}

bool RatedLayer::init() {
	if (!CCLayer::init()) return false;
	auto winSize = CCDirector::get()->getWinSize();

	auto background = createLayerBG();
	background->setColor({ 0, 102, 255 });
	this->addChild(background, -2);
	addSideArt(this, SideArt::Bottom);
	addBackButton(this);

	auto title = CCLabelBMFont::create("Rated Unrateds", "goldFont.fnt");
	title->setScale(.75f);
	title->setPosition({ winSize.width / 2, winSize.height - 15 });
	this->addChild(title);

	m_search = TextInput::create(230, "Search a name, creator or ID");
	m_search->setCommonFilter(CommonFilter::Any);
	m_search->setMaxCharCount(30);
	m_search->setScale(.8f);
	m_search->setPosition({ winSize.width / 2 - 45, winSize.height - 42 });
	m_search->setCallback([this](const std::string&) { this->firstPage(); });
	this->addChild(m_search);

	m_totals = CCNode::create();
	this->addChild(m_totals);
	m_content = CCNode::create();
	this->addChild(m_content);

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	this->addChild(menu);
	auto infoPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	auto info = CCMenuItemExt::createSpriteExtra(infoPicture, [](auto) {
		std::string text = "These are <cy>unrated</c> levels that <cg>DavidPopstarLoppy</c> rated!\n"
			"Beat them to get <co>Sparks</c>. Platformers give <cj>Bolts</c>.\n"
			"<cr>Demons</c>: Easy <cg>10</c>, Medium <cg>12</c>, Hard <cg>15</c>, Insane <cg>20</c>, Extreme <cg>25</c>.\n"
			"Levels you <cg>already beat</c> count too.";
		if (ratings::canRate()) text += "\n<cy>Right click</c> the difficulty on an unrated level's page to rate it.";
		FLAlertLayer::create(nullptr, "Rated Unrateds", text, "OK", nullptr, 360)->show();
	});
	info->setPosition({ 24, 24 });
	menu->addChild(info);

	// How the levels get rated, right next to the title. It's long, so you can scroll it.
	auto howPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
	howPicture->setScale(.7f);
	auto how = CCMenuItemExt::createSpriteExtra(howPicture, [](auto) {
		FLAlertLayer::create(nullptr, "How I Rate", HOW_I_RATE, "OK", nullptr, 400, true, 200, 1)->show();
	});
	how->setPosition(title->getPosition() + CCPoint { title->getScaledContentSize().width / 2 + 14, 1 });
	menu->addChild(how);

	auto reload = CCMenuItemExt::createSpriteExtra(CCSprite::createWithSpriteFrameName("GJ_updateBtn_001.png"), [this](auto) {
		if (!m_asking.empty()) return;
		loaded().clear();
		m_failed = false;
		ratings::download();
		this->askForMore();
		Loader::get()->queueInMainThread([self = Ref(this)] { self->refresh(); });
	});
	reload->setPosition({ winSize.width - 28, 28 });
	menu->addChild(reload);

	this->setKeypadEnabled(true);
	this->setKeyboardEnabled(true);
	return true;
}

// Also happens when you come back from a level.
void RatedLayer::onEnter() {
	CCLayer::onEnter();
	ratings::whenUpdated([this] {
		this->askForMore();
		this->refresh();
	});
	m_failed = false;
	this->askForMore();
	this->refresh();
}

void RatedLayer::onExit() {
	ratings::whenUpdated(nullptr);
	this->stopAsking();
	CCLayer::onExit();
}

void RatedLayer::keyBackClicked() {
	CCDirector::get()->popSceneWithTransition(.5f, PopTransition::kPopTransitionFade);
}

// ---------- Getting the levels ----------

void RatedLayer::askForMore() {
	if (!m_asking.empty() || m_failed) return;
	auto& all = ratings::all();
	for (auto rating = all.rbegin(); rating != all.rend() && m_asking.size() < ASK_FOR; ++rating) {
		if (!isFresh(rating->id)) m_asking.push_back(rating->id);
	}
	if (m_asking.empty()) return;
	// This is how the game gets the levels in a level list.
	auto manager = GameLevelManager::get();
	manager->m_levelManagerDelegate = this;
	manager->getOnlineLevels(GJSearchObject::create(SearchType::Type26, fmt::format("{}", fmt::join(m_asking, ","))));
}

void RatedLayer::stopAsking() {
	m_asking.clear();
	auto manager = GameLevelManager::get();
	if (manager->m_levelManagerDelegate == this) manager->m_levelManagerDelegate = nullptr;
}

void RatedLayer::loadLevelsFinished(CCArray* levels, const char*) {
	if (m_asking.empty()) return;
	auto now = std::time(nullptr);
	// Levels that don't come back were deleted, so they stay empty.
	for (int id : m_asking) loaded()[id] = { nullptr, now };
	std::vector<int> rated;
	for (auto level : CCArrayExt<GJGameLevel*>(levels)) {
		loaded()[level->m_levelID.value()] = { level, now };
		if (level->m_stars.value() > 0) rated.push_back(level->m_levelID.value());
	}
	m_asking.clear();
	ratings::takeOff(rated);
	this->refresh();
	// Ask for the rest next frame, so this list can't be mistaken for the next one.
	Loader::get()->queueInMainThread([self = Ref(this)] {
		if (!self->isRunning() || !self->m_asking.empty()) return;
		self->askForMore();
		if (!self->m_asking.empty()) self->refresh();
	});
}

void RatedLayer::loadLevelsFailed(const char*) {
	if (m_asking.empty()) return;
	m_asking.clear();
	m_failed = true;
	this->refresh();
}

void RatedLayer::loadLevelsFinished(CCArray* levels, const char* key, int) { this->loadLevelsFinished(levels, key); }
void RatedLayer::loadLevelsFailed(const char* key, int) { this->loadLevelsFailed(key); }

// ---------- Showing them ----------

// The levels that match the search and the filters, in the right order for the tab.
std::vector<GJGameLevel*> RatedLayer::found() {
	std::vector<GJGameLevel*> levels;
	auto search = m_search->getString();
	auto tab = static_cast<Tab>(s_tab);
	auto& all = ratings::all();
	for (auto rating = all.rbegin(); rating != all.rend(); ++rating) { // the newest first
		if (rating->layout != s_layouts) continue;
		auto known = loaded().find(rating->id);
		if (known == loaded().end() || !known->second.level) continue;
		auto level = known->second.level.data();
		if (matchesSearch(level, search) && s_filters.matches(*rating, level)) levels.push_back(level);
	}
	if (tab == Tab::Likes) std::ranges::stable_sort(levels, std::greater {}, &GJGameLevel::m_likes);
	if (tab == Tab::Downloads) std::ranges::stable_sort(levels, std::greater {}, &GJGameLevel::m_downloads);
	return levels;
}

void RatedLayer::firstPage() {
	m_page = 0;
	// Next frame, because this deletes the button that was just clicked.
	Loader::get()->queueInMainThread([self = Ref(this)] { self->refresh(); });
}

void RatedLayer::refresh() {
	m_content->removeAllChildren();
	m_totals->removeAllChildren();
	auto winSize = CCDirector::get()->getWinSize();
	float middle = winSize.width / 2;

	// Your Sparks and Bolts, in the top right.
	for (bool bolts : { false, true }) {
		auto total = ratings::count(ratings::total(bolts), bolts, 16);
		total->setPosition({ winSize.width - 40, winSize.height - (bolts ? 40.f : 18.f) });
		m_totals->addChild(total);
	}

	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_content->addChild(menu, 2);

	const char* tabs[] = { "Recent", "Likes", "Downloads", "Layouts" };
	for (int i = 0; i < 4; i++) {
		// Layouts turns on and off, and works together with the other three.
		bool isLayouts = i == 3;
		const char* color = isLayouts ? (s_layouts ? "GJ_button_02.png" : "GJ_button_05.png")
			: i == s_tab ? "GJ_button_01.png" : "GJ_button_05.png";
		auto picture = ButtonSprite::create(tabs[i], 90, true, "bigFont.fnt", color, 26, .5f);
		picture->setScale(.85f);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, i, isLayouts](auto) {
			if (isLayouts) s_layouts = !s_layouts;
			else s_tab = i;
			this->firstPage();
		});
		button->setPosition({ middle + (i - 1.5f) * 90, winSize.height - 69 });
		menu->addChild(button);
		if (!isLayouts) continue;
		// Right next to the Layouts button.
		auto infoPicture = CCSprite::createWithSpriteFrameName("GJ_infoIcon_001.png");
		infoPicture->setScale(.65f);
		auto info = CCMenuItemExt::createSpriteExtra(infoPicture, [](auto) {
			FLAlertLayer::create("Layouts", "Feature based on how good the Gameplay is", "OK")->show();
		});
		info->setPosition(button->getPosition() + CCPoint { button->getScaledContentSize().width / 2 + 12, 0 });
		menu->addChild(info);
	}

	auto filterPicture = ButtonSprite::create("Filters", "goldFont.fnt", s_filters.any() ? "GJ_button_02.png" : "GJ_button_04.png", .8f);
	filterPicture->setScale(.7f);
	auto filter = CCMenuItemExt::createSpriteExtra(filterPicture, [this](auto) {
		FiltersPopup::create(s_filters, [self = Ref(this)] { self->firstPage(); })->show();
	});
	filter->setPosition({ middle + 95, winSize.height - 42 });
	menu->addChild(filter);

	// The list.
	float bottom = 34;
	float height = winSize.height - 94 - bottom;
	auto levels = this->found();
	int pages = std::max<int>((levels.size() + PER_PAGE - 1) / PER_PAGE, 1);
	m_page = std::clamp(m_page, 0, pages - 1);

	auto box = CCLayerColor::create({ 194, 114, 62, 255 }, LIST_WIDTH, height);
	box->setPosition({ middle - LIST_WIDTH / 2, bottom });
	m_content->addChild(box);

	auto shown = CCArray::create();
	for (int i = m_page * PER_PAGE; i < std::min<int>(levels.size(), (m_page + 1) * PER_PAGE); i++) shown->addObject(levels[i]);
	bool loading = !m_asking.empty();
	if (shown->count() > 0) {
		auto list = CustomListView::create(shown, BoomListType::Level, height, LIST_WIDTH);
		box->addChild(list);
	}
	else {
		const char* message = loading ? "Loading..."
			: m_failed ? "Couldn't get the levels. Check your internet!"
			: ratings::all().empty() ? "There are no Rated Unrateds yet!"
			: s_layouts && std::ranges::none_of(ratings::all(), &ratings::Rating::layout) ? "There are no layouts yet!"
			: "No levels match that.";
		auto label = CCLabelBMFont::create(message, "bigFont.fnt");
		label->limitLabelWidth(LIST_WIDTH - 40, .55f, .1f);
		label->setPosition({ LIST_WIDTH / 2, height / 2 });
		box->addChild(label);
	}

	auto borders = ListBorders::create();
	borders->setContentSize({ LIST_WIDTH, height });
	borders->setPosition({ middle, bottom + height / 2 });
	m_content->addChild(borders, 1);

	auto status = CCLabelBMFont::create(fmt::format(
		"{} {}  Page {} of {}{}", levels.size(), levels.size() == 1 ? "level" : "levels", m_page + 1, pages,
		loading ? "  (loading more...)" : m_failed && !levels.empty() ? "  (some didn't load)" : ""
	).c_str(), "bigFont.fnt");
	status->limitLabelWidth(LIST_WIDTH, .35f, .1f);
	status->setPosition({ middle, 13 });
	m_content->addChild(status);

	for (int direction : { -1, 1 }) {
		if (m_page + direction < 0 || m_page + direction >= pages) continue;
		auto picture = CCSprite::createWithSpriteFrameName("GJ_arrow_03_001.png");
		picture->setFlipX(direction == 1);
		auto button = CCMenuItemExt::createSpriteExtra(picture, [this, direction](auto) {
			m_page += direction;
			Loader::get()->queueInMainThread([self = Ref(this)] { self->refresh(); });
		});
		button->setPosition({ middle + direction * (LIST_WIDTH / 2 + 32), bottom + height / 2 });
		menu->addChild(button);
	}
}
