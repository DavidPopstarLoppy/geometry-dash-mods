#pragma once
#include <Geode/Geode.hpp>
#include <array>
#include <optional>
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

	// Fusing 3 of the same thing makes the next kind.
	enum Kind { Normal, Shiny, Diamond, Master, Overlord, Celestial, Vanguard };
	constexpr int BEST_KIND = Vanguard; // this one can't be fused
	constexpr int KIND_COUNT = BEST_KIND + 1;
	const char* kindName(int kind); // for buttons
	std::string kindPrefix(int kind); // goes before a name, like "Shiny "

	// Something you can collect.
	struct Thing {
		int pack = 0;
		int item = 0;
		int kind = Normal;
		bool operator==(const Thing&) const = default;
	};
	constexpr int FUSE_COUNT = 3;
	constexpr double FUSE_TIMES = 2.5; // each fuse makes it sell for this much more, and hit this much harder

	constexpr double MASTER_PRICE = 2; // Masters and everything after them sell for this much more on top of that

	// Things are saved as one number, and 0 means nothing.
	int toCode(Thing thing);
	std::optional<Thing> fromCode(int code);

	const Item& get(Thing thing);
	std::string name(Thing thing);

	const char* rarityName(Rarity rarity);
	cocos2d::ccColor3B rarityColor(Rarity rarity);

	double score();
	void addScore(double amount);

	// The gear in the Packs menu turns these messages on and off.
	bool newsOn();
	void setNews(bool on);

	// Tells you what you got, like "+10 Pack Score". Messages about why you can't do
	// something don't use this, so buttons never look broken.
	template <class Icon>
	void news(const std::string& words, Icon icon, float time = 1.f) {
		if (newsOn()) geode::Notification::create(words, icon, time)->show();
	}
	bool canOpen(int count = 1);

	// Pays for a pack and gives you something from it. Gives back nothing if you can't.
	struct Opened {
		int item;
		bool isNew;
	};
	std::optional<Opened> open(int pack);

	int owned(Thing thing);
	bool found(Thing thing); // true if you've ever had one, even if you sold it
	void give(Thing thing, int amount); // or takes some away, if it's below 0
	double sellPrice(Thing thing);
	double damage(Thing thing);
	bool sell(Thing thing, int amount);
	int mostFuses(Thing thing); // how many times you can fuse it
	std::optional<Thing> fuse(Thing thing, int times = 1); // gives back what you made

	// How many Deserved Stars a level you've beaten is worth.
	double worth(int levelID);

	// Like "12" or "10.5".
	std::string text(double amount);

	cocos2d::CCNode* itemIcon(Thing thing, float size);
	cocos2d::CCNode* packPicture(int pack, float height);
}