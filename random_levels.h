#pragma once

#include "level.h"

// Zero denotes an endless campaign.
template<int Count>
class RandomLevels {
	static_assert(Count >= 0);
public:
	bool has_level(int number) const {
		return number > 0 && (Count == 0 || number <= Count);
	}

	std::unique_ptr<Level> create(int number, unsigned seed, std::unique_ptr<Robot> player) const {
		return std::make_unique<Level>(std::move(player), seed, number);
	}
};

using EndlessLevels = RandomLevels<0>;
