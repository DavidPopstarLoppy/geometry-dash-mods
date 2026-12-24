#pragma once
#include "Packs.hpp"
#include <Geode/binding/LevelManagerDelegate.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <array>

// The window for making a new map pack.
class CreatePackPopup : public geode::Popup, public LevelManagerDelegate {
public:
	static CreatePackPopup* create(geode::Function<void()> onCreated);
	~CreatePackPopup() override;

	// The window that's open, if there is one.
	static CreatePackPopup* getOpen();
	// Same, but only while you're choosing a level in the normal search.
	static CreatePackPopup* getPicking();

	void pick(GJGameLevel* level);
	void returnFromSearch();

protected:
	struct Slot {
		geode::TextInput* input = nullptr;
		cocos2d::CCLabelBMFont* label = nullptr;
		packs::PackLevel level; // the ID is 0 until a level is found
	};

	std::array<Slot, packs::LEVELS_PER_PACK> m_slots;
	std::vector<GJDifficultySprite*> m_faces;
	geode::TextInput* m_name = nullptr;
	cocos2d::CCLabelBMFont* m_faceLabel = nullptr;
	cocos2d::CCLabelBMFont* m_worthLabel = nullptr;
	cocos2d::CCNode* m_worthCoins = nullptr;
	geode::Function<void()> m_onCreated;
	int m_face = 0;

	// Choosing a level in the normal search.
	bool m_picking = false;
	int m_sceneLevel = 0;

	// The search that's happening right now.
	int m_searching = -1;
	std::string m_searchKey;
	LevelManagerDelegate* m_oldDelegate = nullptr;

	bool init(geode::Function<void()> onCreated);
	void onClose(cocos2d::CCObject* sender) override;

	void chooseFace(int face);
	void updateWorth();
	void say(int slot, const std::string& text, cocos2d::ccColor3B color);

	void search(int slot);
	void stopSearching();
	void found(cocos2d::CCArray* levels);
	void loadLevelsFinished(cocos2d::CCArray* levels, char const* key, int type) override;
	void loadLevelsFailed(char const* key, int type) override;

	std::string problemWith(GJGameLevel* level);
	void fillSlot(int slot, GJGameLevel* level);
	int emptySlot();
	void openSearch();

	void makePack();
};