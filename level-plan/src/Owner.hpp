#pragma once
#include <cstdint>
#include <string_view>

// Only the person who has the owner key can edit the map. The key is in a file on their
// computer, and this is just its fingerprint. This stops normal players from editing,
// but someone who changes this code and builds their own copy could still get around it.
namespace owner {
	constexpr uint64_t KEY_FINGERPRINT = 0xd38d7783a428efc5;

	constexpr uint64_t fingerprint(std::string_view key) {
		uint64_t hash = 0xcbf29ce484222325;
		for (char letter : key) {
			hash ^= static_cast<unsigned char>(letter);
			hash *= 0x100000001b3;
		}
		return hash;
	}
}
