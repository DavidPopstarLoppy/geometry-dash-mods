#include "GdMapData.hpp"
#include <algorithm>
#include <charconv>
#include <cmath>

using gdmap::Map;
using gdmap::State;

static constexpr float SQUARE = 400;

static int squareOf(float number) {
	return static_cast<int>(std::floor(number / SQUARE));
}

static int64_t key(int x, int y) {
	return (static_cast<int64_t>(x) << 32) ^ static_cast<uint32_t>(y);
}

void Map::prepare() {
	levelSquares.clear();
	lineSquares.clear();
	for (auto& level : levels) level.joined.clear();
	for (int i = 0; i < static_cast<int>(levels.size()); i++) {
		levelSquares[key(squareOf(levels[i].x), squareOf(levels[i].y))].push_back(i);
	}
	for (int i = 0; i < static_cast<int>(lines.size()); i++) {
		auto [a, b] = lines[i];
		levels[a].joined.push_back(b);
		levels[b].joined.push_back(a);

		// Walk along the line, and put it in every square it goes through.
		float dx = levels[b].x - levels[a].x, dy = levels[b].y - levels[a].y;
		int steps = static_cast<int>(std::hypot(dx, dy) / (SQUARE / 4)) + 1;
		for (int step = 0; step <= steps; step++) {
			float part = static_cast<float>(step) / steps;
			auto& square = lineSquares[key(squareOf(levels[a].x + dx * part), squareOf(levels[a].y + dy * part))];
			if (square.empty() || square.back() != i) square.push_back(i);
		}
	}
}

static std::vector<int> collect(const std::unordered_map<int64_t, std::vector<int>>& squares, const gdmap::Box& box) {
	std::vector<int> found;
	for (int x = squareOf(box.left); x <= squareOf(box.right); x++) {
		for (int y = squareOf(box.bottom); y <= squareOf(box.top); y++) {
			auto square = squares.find(key(x, y));
			if (square != squares.end()) found.insert(found.end(), square->second.begin(), square->second.end());
		}
	}
	return found;
}

std::vector<int> Map::levelsIn(const Box& box) const {
	auto found = collect(levelSquares, box);
	std::erase_if(found, [&](int i) {
		auto& level = levels[i];
		return level.x < box.left || level.x > box.right || level.y < box.bottom || level.y > box.top;
	});
	return found;
}

std::vector<int> Map::linesIn(const Box& box) const {
	auto found = collect(lineSquares, box);
	std::ranges::sort(found);
	auto extra = std::ranges::unique(found);
	found.erase(extra.begin(), extra.end());
	return found;
}

std::vector<State> gdmap::unlock(const Map& map, const std::vector<bool>& beaten, const std::vector<bool>& skipped) {
	std::vector<State> states(map.levels.size(), State::Locked);
	if (map.levels.empty()) return states;
	std::vector<int> waiting = { map.start };
	states[map.start] = State::Open;
	while (!waiting.empty()) {
		int now = waiting.back();
		waiting.pop_back();
		if (!beaten[now] && !skipped[now]) continue;
		states[now] = beaten[now] ? State::Beaten : State::Skipped;
		for (int next : map.levels[now].joined) {
			if (states[next] != State::Locked) continue;
			states[next] = State::Open;
			waiting.push_back(next);
		}
	}
	return states;
}

static constexpr std::string_view FIRST_LINE = "gdmap 1";

std::string gdmap::pack(const Map& map) {
	std::string text(FIRST_LINE);
	auto add = [&](auto number, char after) {
		text += std::to_string(number);
		text += after;
	};
	text += '\n';
	add(map.levels.size(), ' ');
	add(map.lines.size(), ' ');
	add(map.start, '\n');
	for (auto& level : map.levels) {
		add(level.id, ' ');
		add(static_cast<int>(std::lround(level.x * 10)), ' ');
		add(static_cast<int>(std::lround(level.y * 10)), ' ');
		add(level.face, ' ');
		add(level.glow, ' ');
		add(level.stars, ' ');
		add(level.moons ? 1 : 0, '\t');
		text += level.name + '\t' + level.creator + '\n';
	}
	for (auto [a, b] : map.lines) {
		add(a, ' ');
		add(b, '\n');
	}
	return text;
}

std::optional<Map> gdmap::unpack(std::string_view text) {
	if (!text.starts_with(FIRST_LINE)) return std::nullopt;
	text.remove_prefix(FIRST_LINE.size() + 1);
	bool good = true;
	auto number = [&] {
		int value = 0;
		auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
		if (error != std::errc()) {
			good = false;
			return 0;
		}
		size_t used = end - text.data();
		text.remove_prefix(std::min(used + 1, text.size()));
		return value;
	};
	auto word = [&](char until) {
		size_t end = text.find(until);
		if (end == text.npos) {
			good = false;
			return std::string();
		}
		std::string result(text.substr(0, end));
		text.remove_prefix(end + 1);
		return result;
	};

	int levelCount = number(), lineCount = number();
	Map map;
	map.start = number();
	if (!good || levelCount < 1 || levelCount > 1'000'000 || lineCount < 0 || lineCount > 5'000'000) return std::nullopt;
	if (map.start < 0 || map.start >= levelCount) return std::nullopt;
	map.levels.resize(levelCount);
	for (auto& level : map.levels) {
		level.id = number();
		level.x = number() / 10.f;
		level.y = number() / 10.f;
		level.face = number();
		level.glow = number();
		level.stars = number();
		level.moons = number() == 1;
		level.name = word('\t');
		level.creator = word('\n');
		if (!good) return std::nullopt;
	}
	map.lines.resize(lineCount);
	for (auto& line : map.lines) {
		line = { number(), number() };
		if (!good || line[0] < 0 || line[0] >= levelCount || line[1] < 0 || line[1] >= levelCount) return std::nullopt;
	}
	map.prepare();
	return map;
}
