#include "Dojo.hpp"
#include "Battle.hpp"

using namespace geode::prelude;
using dojo::Trained;
using packs::Thing;

static std::vector<Trained>& all() {
	static auto loaded = [] {
		std::vector<Trained> found;
		auto saved = Mod::get()->getSavedValue<matjson::Value>("trained");
		if (!saved.isArray()) return found;
		for (auto& one : saved) {
			auto thing = packs::fromCode(one["thing"].asInt().unwrapOr(0));
			if (!thing) continue;
			found.push_back({
				static_cast<int>(one["id"].asInt().unwrapOr(0)), *thing,
				std::clamp(one["times"].asDouble().unwrapOr(1), 1., rules::DOJO_MAX),
				static_cast<int>(one["spot"].asInt().unwrapOr(-1))
			});
		}
		return found;
	}();
	return loaded;
}

static void save() {
	auto list = matjson::Value::array();
	for (auto& one : all()) {
		list.push(matjson::makeObject({
			{ "id", one.id }, { "thing", packs::toCode(one.thing) }, { "times", one.times }, { "spot", one.spot }
		}));
	}
	Mod::get()->setSavedValue("trained", list);
}

std::optional<Trained> dojo::inSpot(int spot) {
	for (auto& one : all()) if (one.spot == spot) return one;
	return std::nullopt;
}

bool dojo::has(Thing thing) {
	return std::ranges::any_of(all(), [&](auto& one) { return one.thing == thing; });
}

std::optional<Trained> dojo::find(int id) {
	for (auto& one : all()) if (one.id == id) return one;
	return std::nullopt;
}

std::vector<Trained> dojo::resting(Thing thing) {
	std::vector<Trained> list;
	for (auto& one : all()) {
		if (one.spot == -1 && one.thing == thing) list.push_back(one);
	}
	std::ranges::stable_sort(list, [](auto& a, auto& b) { return damage(a) > damage(b); });
	return list;
}

static int newID() {
	int id = Mod::get()->getSavedValue<int>("trained-count") + 1;
	Mod::get()->setSavedValue("trained-count", id);
	return id;
}

std::optional<Trained> dojo::fuse(Thing thing, const std::vector<int>& ids) {
	int normal = packs::FUSE_COUNT - static_cast<int>(ids.size());
	if (thing.kind >= packs::Master || normal < 0 || packs::owned(thing) < normal) return std::nullopt;

	// Check everything before taking anything away.
	std::vector<double> times(normal, 1);
	for (size_t i = 0; i < ids.size(); i++) {
		auto one = find(ids[i]);
		if (!one || one->spot != -1 || one->thing != thing) return std::nullopt;
		if (std::find(ids.begin(), ids.begin() + i, ids[i]) != ids.begin() + i) return std::nullopt;
		times.push_back(one->times);
	}

	Trained result { 0, { thing.pack, thing.item, thing.kind + 1 }, rules::average(times), -1 };
	if (normal > 0) packs::give(thing, -normal);
	std::erase_if(all(), [&](auto& one) { return std::ranges::find(ids, one.id) != ids.end(); });
	if (result.times > 1) {
		packs::give(result.thing, 0); // so your Collection knows you've found it
		result.id = newID();
		all().push_back(result);
	}
	else packs::give(result.thing, 1);
	save();
	return result;
}

bool dojo::put(int spot, Thing thing) {
	if (inSpot(spot) || packs::owned(thing) < 1) return false;
	int id = newID();
	// If this one is on your team, its place is saved for when it comes back.
	battle::startTraining(thing, id);
	packs::give(thing, -1);
	all().push_back({ id, thing, 1, spot });
	save();
	return true;
}

bool dojo::putBack(int spot, int id) {
	if (inSpot(spot)) return false;
	for (auto& one : all()) {
		if (one.id != id || one.spot != -1) continue;
		one.spot = spot;
		save();
		return true;
	}
	return false;
}

void dojo::takeOut(int spot) {
	auto& list = all();
	for (auto one = list.begin(); one != list.end(); ++one) {
		if (one->spot != spot) continue;
		one->spot = -1;
		// If it didn't get any stronger, it's just a normal one again.
		if (one->times <= 1) {
			packs::give(one->thing, 1);
			battle::stopTraining(one->thing, one->id);
			list.erase(one);
		}
		save();
		return;
	}
}

bool dojo::sell(int id) {
	auto& list = all();
	for (auto one = list.begin(); one != list.end(); ++one) {
		if (one->id != id || one->spot != -1) continue;
		packs::addScore(packs::sellPrice(one->thing));
		list.erase(one);
		save();
		return true;
	}
	return false;
}

double dojo::damage(const Trained& trained) {
	return packs::damage(trained.thing) * trained.times;
}

bool dojo::isTraining() {
	return std::ranges::any_of(all(), [](auto& one) { return one.spot != -1 && one.times < rules::DOJO_MAX; });
}

void dojo::train(int levels, int demons) {
	std::vector<std::string> news;
	for (auto& one : all()) {
		if (one.spot == -1 || one.times >= rules::DOJO_MAX) continue;
		for (int i = 0; i < levels + demons; i++) one.times = rules::train(one.times, i < demons);
		news.push_back(fmt::format(
			"{} x{}{}", packs::name(one.thing), packs::text(one.times), one.times >= rules::DOJO_MAX ? " MAX!" : ""
		));
	}
	if (news.empty()) return;
	save();
	Notification::create(fmt::format("Dojo: {}", fmt::join(news, ", ")), NotificationIcon::Success, 2.5f)->show();
}
