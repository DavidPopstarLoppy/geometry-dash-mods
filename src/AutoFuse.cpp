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

int autofuse::keep() {
	return std::clamp(Mod::get()->getSavedValue<int>("auto-fuse-keep"), 0, MOST);
}

void autofuse::setKeep(int amount) {
	Mod::get()->setSavedValue("auto-fuse-keep", std::clamp(amount, 0, MOST));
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
				int times = rules::autoFuses(packs::owned(thing), battle::spare(thing, -1), startAt(), keep(), packs::FUSE_COUNT);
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
	if (!Popup::init(330, 240)) return false;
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

	addText("On", { 45, 175 }, 60, .55f);
	auto box = CCMenuItemExt::createTogglerWithStandardSprites(.8f, [](auto) { autofuse::setOn(!autofuse::isOn()); });
	box->toggle(autofuse::isOn());
	box->setPosition({ 45, 142 });
	menu->addChild(box);

	// A number you can type, with an arrow on each side.
	auto addNumber = [&](const char* name, float y, int (*get)(), void (*set)(int)) {
		addText(name, { 138, y }, 110, .45f);
		auto input = TextInput::create(60, "0");
		input->setCommonFilter(CommonFilter::Uint);
		input->setMaxCharCount(5);
		input->setString(fmt::to_string(get()));
		input->setPosition({ 253, y });
		// If the number you type is too low, it uses the lowest one it can.
		input->setCallback([set](const std::string& words) { set(numFromString<int>(words).unwrapOr(0)); });
		m_mainLayer->addChild(input);
		for (int change : { -1, 1 }) {
			auto arrow = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
			arrow->setScale(.5f);
			arrow->setFlipX(change == 1);
			auto button = CCMenuItemExt::createSpriteExtra(arrow, [input, change, get, set](auto) {
				set(get() + change);
				input->setString(fmt::to_string(get()));
			});
			button->setPosition({ 253.f + change * 48, y });
			menu->addChild(button);
		}
	};
	addNumber("Fuse when I have", 172, autofuse::startAt, autofuse::setStartAt);
	addNumber("How many to keep", 130, autofuse::keep, autofuse::setKeep);

	addText(
		"When you have enough of something (at least 3),\nit fuses as many as it can.\n"
		"Keep 1 so you don't lose any Collection bonus!\nYour team and trained things are safe.",
		{ 165, 62 }, 300, .35f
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
