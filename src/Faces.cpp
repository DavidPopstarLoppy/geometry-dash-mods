#include "Faces.hpp"

using namespace geode::prelude;
using ratings::Look;

static constexpr auto MORE_MOD = "uproxide.more_difficulties";
static constexpr auto BETWEEN_MOD = "hiimjustin000.demons_in_between";

struct More {
	int stars; // the number in its picture's name
	const char* name;
	int difficulty; // the closest normal one, for people without the mod
	int sparks;
};
static constexpr std::array<More, 3> MORE = {{
	{ 4, "Casual", 3, 4 },
	{ 7, "Tough", 4, 7 },
	{ 9, "Cruel", 5, 9 }
}};

struct Between {
	const char* name;
	int sparks;
};
// TRY THIS: change how many Sparks each demon starts on! The order is from easiest to hardest.
static constexpr std::array<Between, 30> BETWEEN = {{
	{ "Free", 10 }, { "Peaceful", 10 }, { "Simple", 10 }, { "Easy", 10 }, { "Casual", 11 },
	{ "Mild", 11 }, { "Medium", 12 }, { "Normal", 13 }, { "Moderate", 13 }, { "Tricky", 14 },
	{ "Hard", 15 }, { "Harder", 16 }, { "Tough", 17 }, { "Wild", 18 }, { "Insane", 20 },
	{ "Cruel", 21 }, { "Crazy", 22 }, { "Bizarre", 23 }, { "Brutal", 24 }, { "Extreme", 25 },
	{ "Radical", 26 }, { "Supreme", 27 }, { "Ultimate", 28 }, { "Horrendous", 29 }, { "Inhumane", 30 },
	{ "Slaughter", 32 }, { "Apocalyptic", 34 }, { "Divine", 36 }, { "Silent", 38 }, { "Infinite", 40 }
}};
static constexpr int MOST_DEMON_SPARKS = 50;

// The closest normal demon.
static int normalDemon(int between) {
	int demon = between <= 5 ? 0 : between <= 9 ? 1 : between <= 13 ? 2 : between <= 17 ? 3 : 4;
	return ratings::FIRST_DEMON + demon;
}

static const More* findMore(const Look& look) {
	for (auto& more : MORE) if (more.stars == look.more) return &more;
	return nullptr;
}

static const Between* findBetween(const Look& look) {
	return look.between >= 1 && look.between <= static_cast<int>(BETWEEN.size()) ? &BETWEEN[look.between - 1] : nullptr;
}

bool faces::isInstalled(Set set) {
	if (set == Set::Normal) return true;
	return Loader::get()->getLoadedMod(set == Set::More ? MORE_MOD : BETWEEN_MOD) != nullptr;
}

std::vector<Look> faces::all(Set set) {
	std::vector<Look> looks;
	if (set == Set::Normal) {
		for (int i = 0; i < static_cast<int>(ratings::DIFFICULTIES.size()); i++) looks.push_back({ .difficulty = i });
	}
	else if (set == Set::More) {
		for (auto& more : MORE) looks.push_back({ .difficulty = more.difficulty, .more = more.stars });
	}
	else {
		for (int i = 1; i <= static_cast<int>(BETWEEN.size()); i++) {
			looks.push_back({ .difficulty = normalDemon(i), .between = i });
		}
	}
	return looks;
}

faces::Set faces::setOf(const Look& look) {
	return findBetween(look) ? Set::Between : findMore(look) ? Set::More : Set::Normal;
}

std::string faces::name(const Look& look) {
	if (auto between = findBetween(look)) return fmt::format("{} Demon", between->name);
	if (auto more = findMore(look)) return more->name;
	return ratings::DIFFICULTIES[look.difficulty].name;
}

int faces::sparks(const Look& look) {
	if (auto between = findBetween(look)) return between->sparks;
	if (auto more = findMore(look)) return more->sparks;
	return ratings::DIFFICULTIES[look.difficulty].sparks;
}

int faces::mostSparks(const Look& look) {
	return findBetween(look) ? MOST_DEMON_SPARKS : ratings::MOST_SPARKS;
}

bool faces::canChangeSparks(const Look& look) {
	if (auto between = findBetween(look)) {
		std::string_view name = between->name;
		return name != "Easy" && name != "Medium" && name != "Hard" && name != "Insane" && name != "Extreme";
	}
	return look.difficulty < ratings::FIRST_DEMON;
}

static CCSprite* pictureNamed(const std::string& name) {
	auto frame = CCSpriteFrameCache::get()->spriteFrameByName(name.c_str());
	return frame ? CCSprite::createWithSpriteFrame(frame) : nullptr;
}

// Follows the More Difficulties mod's settings.
static CCSprite* morePicture(const Look& look) {
	auto mod = Loader::get()->getLoadedMod(MORE_MOD);
	if (!mod) return nullptr;
	std::string ending;
	bool legacy = mod->getSettingValue<bool>("legacy-difficulties");
	bool godlike = mod->getSettingValue<bool>("godlike-faces");
	if (legacy && !godlike) ending = "_Legacy";
	else if (godlike && !legacy && look.glow == 3) ending = "_Legendary";
	else if (godlike && !legacy && look.glow == 4) ending = "_Mythic";
	auto picture = pictureNamed(fmt::format("{}/MD_Difficulty0{}{}.png", MORE_MOD, look.more, ending));
	return picture ? picture : pictureNamed(fmt::format("{}/MD_Difficulty0{}.png", MORE_MOD, look.more));
}

static CCSprite* betweenPicture(const Look& look, GJDifficultyName words) {
	if (!Loader::get()->getLoadedMod(BETWEEN_MOD)) return nullptr;
	auto size = words == GJDifficultyName::Long ? "2" : "";
	auto glow = look.glow == 3 ? "_4" : look.glow == 4 ? "_5" : "";
	auto picture = pictureNamed(fmt::format("{}/DIB_{:02d}{}_btn{}_001.png", BETWEEN_MOD, look.between, glow, size));
	return picture ? picture : pictureNamed(fmt::format("{}/DIB_{:02d}_btn{}_001.png", BETWEEN_MOD, look.between, size));
}

// How far to move a Demons In Between face so it lines up with the normal one. These are close to
// the numbers that mod uses.
static CCPoint betweenOffset(int between, GJDifficultyName words) {
	if (words == GJDifficultyName::Long) return { 0, between <= 7 ? -5.f : between <= 15 ? -4.1f : -3.5f };
	return { 0, between <= 7 ? -.25f : between <= 15 ? .5f : 1.2f };
}

CCSprite* faces::extra(CCNode* parent) {
	return typeinfo_cast<CCSprite*>(parent->getChildByID("extra-face"_spr));
}

void faces::hideOthers(CCNode* parent, CCSprite* face) {
	if (auto other = parent->getChildByID("uproxide.more_difficulties/more-difficulties-spr")) other->setVisible(false);
	// The normal face is invisible when there's an extra one on top, but its glow still shows.
	face->setOpacity(extra(parent) ? 0 : 255);
}

void faces::dress(CCNode* parent, GJDifficultySprite* face, const Look& look, GJDifficultyName words) {
	parent->removeChildByID("extra-face"_spr);
	face->updateDifficultyFrame(ratings::DIFFICULTIES[look.difficulty].face, words);
	face->updateFeatureState(static_cast<GJFeatureState>(look.glow));

	CCSprite* picture = nullptr;
	CCPoint offset;
	if (findBetween(look)) {
		picture = betweenPicture(look, words);
		offset = betweenOffset(look.between, words);
	}
	else if (findMore(look)) picture = morePicture(look);
	if (picture) {
		picture->setID("extra-face"_spr);
		picture->setScale(face->getScale());
		picture->setPosition(face->getPosition() + offset * face->getScale());
		parent->addChild(picture, face->getZOrder());
	}
	hideOthers(parent, face);
}

void faces::undress(CCNode* parent, GJDifficultySprite* face) {
	parent->removeChildByID("extra-face"_spr);
	face->updateFeatureState(GJFeatureState::None);
	auto other = parent->getChildByID("uproxide.more_difficulties/more-difficulties-spr");
	if (other) other->setVisible(true);
	face->setOpacity(other ? 0 : 255);
}
