#pragma once
#include "Ratings.hpp"
#include <Geode/ui/Popup.hpp>
#include <set>

// The same kinds of filters as the game's level search.
struct Filters {
	std::set<int> difficulties; // places in ratings::DIFFICULTIES. Nothing chosen means all of them.
	std::set<int> lengths;      // 0 is Tiny, and 5 is platformer
	std::set<int> glows;        // places in ratings::GLOWS
	bool uncompleted = false;
	bool completed = false;
	bool original = false;
	bool twoPlayer = false;
	bool coins = false;
	int song = 0; // a custom song's ID

	bool any() const;
	bool matches(const ratings::Rating& rating, GJGameLevel* level) const;
};

// Looks for the words in the name and creator, or for the exact ID.
bool matchesSearch(GJGameLevel* level, const std::string& search);

class FiltersPopup : public geode::Popup {
public:
	static FiltersPopup* create(Filters& filters, std::function<void()> changed);

protected:
	Filters* m_filters = nullptr;
	std::function<void()> m_changed;
	cocos2d::CCNode* m_page = nullptr;

	bool init(Filters& filters, std::function<void()> changed);
	void showPage();
};
