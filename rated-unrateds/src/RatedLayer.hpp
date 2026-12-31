#pragma once
#include "Filters.hpp"
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>

// The screen that shows every Rated Unrated.
class RatedLayer : public cocos2d::CCLayer, public LevelManagerDelegate {
public:
	static RatedLayer* create();

protected:
	enum class Tab { Recent, Likes, Downloads, Layouts };

	cocos2d::CCNode* m_content = nullptr;
	cocos2d::CCNode* m_totals = nullptr;
	geode::TextInput* m_search = nullptr;
	std::vector<int> m_asking; // the levels we're waiting for
	bool m_failed = false;
	int m_page = 0;

	~RatedLayer() override;
	bool init() override;
	void onEnter() override;
	void onExit() override;
	void keyBackClicked() override;

	void loadLevelsFinished(cocos2d::CCArray* levels, const char* key) override;
	void loadLevelsFailed(const char* key) override;
	void loadLevelsFinished(cocos2d::CCArray* levels, const char* key, int type) override;
	void loadLevelsFailed(const char* key, int type) override;

	void askForMore();
	void stopAsking();
	void refresh();
	void firstPage();
	std::vector<GJGameLevel*> found();
};
