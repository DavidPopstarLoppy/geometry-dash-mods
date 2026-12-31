#include "AutoFuse.hpp"
#include "Battle.hpp"
#include <Geode/ui/TextInput.hpp>

using namespace geode::prelude;

constexpr int MOST = 99999; // the biggest number you can pick

bool autofuse::isUnlocked() {
	for (int pack = 0; pack < static_cast<int>(packs::all().size()); pack++) {
		for (int item = 0; item < static_cast<int>(packs::all()[pack].items.size()); item++) {
			if (packs::found({ pack, item, packs::BEST_KIND })) return true;
		}
	}
	return false;
}

bool autofuse::isOn() {
	return Mod::get()->getSavedValue<bool>("auto-fuse");
}

void autofuse::setOn(bool on) {
	Mod::get()->setSavedValue("auto-fuse", on);
}

int autofuse::startAt() {
	return std::clamp(Mod::get()->getSavedValue<int>("auto-fuse-at", packs::FUSE_COUNT), packs::FUSE_COUNT, MOST);
}

void autofuse::setStartAt(int amount) {
	Mod::get()->setSavedValue("auto-fuse-at", std::clamp(amount, packs::FUSE_COUNT, MOST));
}

void autofuse::run() {
	if (!isOn() || !isUnlocked()) return;
	int total = 0;
	std::optional<packs::Thing> best;
	// It goes from weakest to strongest, so new Shiny ones can turn into Diamond ones right away.
	for (int kind = 0; kind < packs::BEST_KIND; kind++) {
		for (int pack = 0; pack < static_cast<int>(packs::all().size()); pack++) {
			for (int item = 0; item < static_cast<int>(packs::all()[pack].items.size()); item++) {
				packs::Thing thing { pack, item, kind };
				// Only the ones that aren't on your team.
				int times = rules::autoFuses(battle::spare(thing, -1), startAt(), packs::FUSE_COUNT);
				if (times < 1) continue;
				auto made = packs::fuse(thing, times);
				if (!made) continue;
				total += times;
				best = made;
			}
		}
	}
	if (!best) return;
	log::info("Auto-Fuse fused {} times", total);
	packs::news(
		fmt::format("Auto-Fuse: fused {} time{}! Best: {}", total, total == 1 ? "" : "s", packs::name(*best)), packs::itemIcon(*best, 20), 2.f
	);
}

AutoFusePopup* AutoFusePopup::create(std::function<void()> closed) {
	auto popup = new AutoFusePopup();
	popup->m_closed = std::move(closed);
	if (popup->init()) {
		popup->autorelease();
		return popup;
	}
	delete popup;
	return nullptr;
}

bool AutoFusePopup::init() {
	if (!Popup::init(320, 200)) return false;
	this->setTitle("Auto-Fuse");

	auto addText = [&](const char* words, CCPoint position, float width, float scale) {
		auto label = CCLabelBMFont::create(words, "bigFont.fnt", 500, kCCTextAlignmentCenter);
		label->limitLabelWidth(width, scale, .1f);
		label->setPosition(position);
		m_mainLayer->addChild(label);
		return label;
	};
	auto menu = CCMenu::create();
	menu->setPosition({ 0, 0 });
	m_mainLayer->addChild(menu);

	addText("On", { 60, 135 }, 90, .55f);
	auto box = CCMenuItemExt::createTogglerWithStandardSprites(.8f, [](auto) { autofuse::setOn(!autofuse::isOn()); });
	box->toggle(autofuse::isOn());
	box->setPosition({ 60, 100 });
	menu->addChild(box);

	addText("Fuse when I have", { 205, 135 }, 170, .55f);
	auto input = TextInput::create(76, "3");
	input->setCommonFilter(CommonFilter::Uint);
	input->setMaxCharCount(5);
	input->setString(fmt::to_string(autofuse::startAt()));
	input->setPosition({ 205, 100 });
	// If you type a number below 3, it uses 3.
	input->setCallback([](const std::string& words) { autofuse::setStartAt(numFromString<int>(words).unwrapOr(0)); });
	m_mainLayer->addChild(input);
	for (int change : { -1, 1 }) {
		auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
		arrow->setScale(.55f);
		arrow->setFlipX(change == 1);
		auto button = CCMenuItemExt::createSpriteExtra(arrow, [input, change](auto) {
			autofuse::setStartAt(autofuse::startAt() + change);
			input->setString(fmt::to_string(autofuse::startAt()));
		});
		button->setPosition({ 205.f + change * 60, 100 });
		menu->addChild(button);
	}

	addText(
		"When you have this many of something (at least 3),\nit fuses as many as it can.\nYour team and trained things are safe!",
		{ 160, 45 }, 290, .35f
	);
	return true;
}

void AutoFusePopup::onClose(CCObject* sender) {
	// Closing deletes this popup, so get everything ready first.
	Loader::get()->queueInMainThread([closed = m_closed] {
		autofuse::run();
		if (closed) closed();
	});
	Popup::onClose(sender);
}
