#pragma once
#include "Packs.hpp"

// Fuses things for you. Your first Vanguard unlocks it.
namespace autofuse {
	bool isUnlocked();
	bool isOn();
	void setOn(bool on);

	// It fuses something when you have at least this many. Never below 3.
	int startAt();
	void setStartAt(int amount);

	// Fuses everything it can. Fighters on your team and trained things are safe.
	void run();
}

// Turns it on or off, and picks the number.
class AutoFusePopup : public geode::Popup {
public:
	static AutoFusePopup* create(std::function<void()> closed);

protected:
	std::function<void()> m_closed;

	bool init();
	void onClose(cocos2d::CCObject* sender) override;
};
