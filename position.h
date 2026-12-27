#ifndef POSITION_H
#define POSITION_H

#include <algorithm>
#include <cstdlib>

struct Position {
	int x = 0;
	int y = 0;

	bool operator==(Position other) const {
		return x == other.x && y == other.y;
	}

	bool operator!=(Position other) const {
		return !(*this == other);
	}

	int chebyshev_distance(Position other) const {
		return std::max(std::abs(x - other.x), std::abs(y - other.y));
	}
};

#endif
