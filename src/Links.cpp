#include "Links.hpp"
#include <algorithm>
#include <unordered_set>

using namespace links;

PlanLevel* links::find(const Levels& all, int id) {
	auto found = std::ranges::find(all, id, &PlanLevel::id);
	return found == all.end() ? nullptr : *found;
}

bool links::isAfter(const PlanLevel& level, int id) {
	return std::ranges::find(level.after, id) != level.after.end();
}

// Looks back through the levels before this one, but only through ones that allow it.
// Gives back true if it gets to a level that matches.
static bool lookBack(
	const Levels& all, const PlanLevel& level,
	const std::function<bool(const PlanLevel&)>& canPass, const std::function<bool(const PlanLevel&)>& matches
) {
	std::vector<const PlanLevel*> todo = { &level };
	std::unordered_set<int> seen = { level.id };
	while (!todo.empty()) {
		auto current = todo.back();
		todo.pop_back();
		if (matches(*current)) return true;
		for (int id : current->after) {
			auto before = links::find(all, id);
			if (before && canPass(*before) && seen.insert(id).second) todo.push_back(before);
		}
	}
	return false;
}

bool links::isOpen(const Levels& all, const PlanLevel& level, const std::function<bool(const PlanLevel&)>& isDone) {
	return lookBack(all, level, isDone, [](auto& current) { return current.after.empty(); });
}

PlanLevel* links::connect(const Levels& all, PlanLevel& first, PlanLevel& second) {
	if (isAfter(first, second.id) || isAfter(second, first.id)) {
		std::erase(first.after, second.id);
		std::erase(second.after, first.id);
		return nullptr;
	}

	auto isAlone = [&](const PlanLevel& level) {
		return level.after.empty() && std::ranges::none_of(all, [&](auto other) { return isAfter(*other, level.id); });
	};
	auto comesBefore = [&](const PlanLevel& early, const PlanLevel& late) {
		return lookBack(all, late, [](auto&) { return true; }, [&](auto& current) { return current.id == early.id; });
	};

	// The first one you click comes first, except:
	// a new level that isn't joined to anything goes after the one that is,
	// and levels can't go in a circle, or you could never unlock them.
	bool swap = (isAlone(first) && !isAlone(second)) || comesBefore(second, first);
	auto& early = swap ? second : first;
	auto& late = swap ? first : second;
	late.after.push_back(early.id);
	return &late;
}

void links::skipOver(const Levels& all, const PlanLevel& level) {
	for (auto other : all) {
		if (std::erase(other->after, level.id) == 0) continue;
		for (int id : level.after) {
			if (!isAfter(*other, id)) other->after.push_back(id);
		}
	}
}