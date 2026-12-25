#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <span>
#include <string>

// What's inside each pack, and what you've collected.
namespace packs {
	// TRY THIS: change how much Pack Score a pack costs!
	constexpr double PACK_PRICE = 50;

	enum class Rarity { Common, Rare, Epic, Legendary, Mythic, Secret };

	struct Item {
		const char* name;
		int chance; // out of 10000, so 2000 is 20% and 35 is 0.35%
		Rarity rarity;
		const char* picture = nullptr;       // one of the game's pictures
		const char* middle = nullptr;        // some orbs have a separate middle
		IconType gamemode = IconType::Cube;  // used when there's no picture
	};

	struct Pack {
		const char* name;
		const char* picture;
		std::span<const Item> items;
		int cover; // the item shown on the front
	};

	const std::array<Pack, 3>& all();

	const char* rarityName(Rarity rarity);
	cocos2d::ccColor3B rarityColor(Rarity rarity);

	double score();
	void addScore(double amount);
	bool canOpen();

	// Pays for a pack and gives you something from it. Gives back which item, or -1 if you can't.
	int open(int pack);
	int owned(int pack, int item);

	// How many Deserved Stars a level you've beaten is worth.
	double worth(int levelID);

	// Like "12" or "10.5".
	std::string text(double amount);

	cocos2d::CCNode* itemIcon(int pack, int item, float size);
	cocos2d::CCNode* packPicture(int pack, float height);
}