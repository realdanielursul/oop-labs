#include "level_generator.h"

#include "factory.h"
#include "field.h"
#include "statuses.h"

#include <algorithm>
#include <cstddef>
#include <queue>
#include <stdexcept>
#include <vector>

namespace {
constexpr double DOUBLE_STATUS_SHARE = 0.25;

constexpr int CELL_SLOW_TURNS = 1;
constexpr int CELL_BURN_TURNS = 3;
constexpr int CELL_BURN_DAMAGE = 5;
constexpr int CELL_SHIELD = 10;
}

std::unique_ptr<IStatus> LevelGenerator::make_cell_status(StatusType type) const {
	switch (type) {
		case StatusType::Slow:     return std::make_unique<SlowStatus>(CELL_SLOW_TURNS);
		case StatusType::Overload: return std::make_unique<OverloadStatus>();
		case StatusType::Burn:     return std::make_unique<BurnStatus>(CELL_BURN_TURNS, CELL_BURN_DAMAGE);
		case StatusType::Shield:   return std::make_unique<ShieldStatus>(CELL_SHIELD);
	}
	return nullptr;
}

LevelGenerator::LevelGenerator(double wall_ratio, double status_cell_ratio)
	: wall_ratio(wall_ratio), status_cell_ratio(status_cell_ratio) {
	if (wall_ratio < 0.0 || wall_ratio > 0.5) {
		throw std::invalid_argument("LevelGenerator: wall_ratio must be in [0, 0.5]");
	}
	if (status_cell_ratio < 0.0 || status_cell_ratio > 1.0) {
		throw std::invalid_argument("LevelGenerator: status_cell_ratio must be in [0, 1]");
	}
}

void LevelGenerator::place_cell_statuses(Field& field, std::mt19937& rng) const {
	std::vector<Position> available;
	for (int y = 0; y < field.get_height(); ++y) {
		for (int x = 0; x < field.get_width(); ++x) {
			if (field.can_enter({x, y})) {
				available.push_back({x, y});
			}
		}
	}
	// Random positions, but a predictable number of affected cells for each level.
	std::shuffle(available.begin(), available.end(), rng);
	available.resize(static_cast<std::size_t>(available.size() * status_cell_ratio));
	std::bernoulli_distribution two_statuses(DOUBLE_STATUS_SHARE);
	std::vector<StatusType> types = {
		StatusType::Slow, StatusType::Overload, StatusType::Burn, StatusType::Shield};
	for (Position pos : available) {
		std::shuffle(types.begin(), types.end(), rng);
		field.add_cell_status(pos, make_cell_status(types[0]));
		if (two_statuses(rng)) {
			field.add_cell_status(pos, make_cell_status(types[1]));
		}
	}
}

void LevelGenerator::place_walls(Field& field, std::mt19937& rng) const {
	std::vector<Position> cells;
	for (int y = 0; y < field.get_height(); ++y) {
		for (int x = 0; x < field.get_width(); ++x) {
			cells.push_back({x, y});
		}
	}
	std::shuffle(cells.begin(), cells.end(), rng);

	const int target = static_cast<int>(cells.size() * wall_ratio);
	int placed = 0;

	for (Position p : cells) {
		if (placed >= target) {
			break;
		}
		if (!field.can_enter(p)) {
			continue;
		}

		field.set_passable(p, false);
		if (is_connected(field)) {
			++placed;
		} else {
			field.set_passable(p, true);
		}
	}
}

std::optional<Position> LevelGenerator::place_factory(Field& field,
													  std::mt19937& rng,
													  std::optional<Position> avoid,
													  int min_distance) const {
	const int size = Factory::SIZE;

	auto block_cells = [&](Position top_left) {
		std::vector<Position> cells;
		for (int dy = 0; dy < size; ++dy) {
			for (int dx = 0; dx < size; ++dx) {
				cells.push_back({top_left.x + dx, top_left.y + dy});
			}
		}
		return cells;
	};

	std::vector<Position> candidates;
	for (int y = 0; y + size <= field.get_height(); ++y) {
		for (int x = 0; x + size <= field.get_width(); ++x) {
			bool ok = true;
			for (Position p : block_cells({x, y})) {
				if (!field.can_enter(p) ||
					(avoid && p.chebyshev_distance(*avoid) < min_distance)) {
					ok = false;
					break;
				}
			}
			if (ok) {
				candidates.push_back({x, y});
			}
		}
	}
	std::shuffle(candidates.begin(), candidates.end(), rng);

	for (Position top_left : candidates) {
		const std::vector<Position> cells = block_cells(top_left);
		for (Position p : cells) {
			field.set_passable(p, false);
		}
		if (is_connected(field)) {
			return top_left;
		}
		for (Position p : cells) {
			field.set_passable(p, true);
		}
	}

	return std::nullopt;
}

std::optional<Position> LevelGenerator::random_free_cell(const Field& field,
														 std::mt19937& rng,
														 std::optional<Position> avoid,
														 int min_distance) const {
	std::vector<Position> candidates;
	for (int y = 0; y < field.get_height(); ++y) {
		for (int x = 0; x < field.get_width(); ++x) {
			Position p{x, y};
			if (!field.can_enter(p)) {
				continue;
			}
			if (avoid && p.chebyshev_distance(*avoid) < min_distance) {
				continue;
			}
			candidates.push_back(p);
		}
	}

	if (candidates.empty()) {
		return std::nullopt;
	}

	std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
	return candidates[dist(rng)];
}

bool LevelGenerator::is_connected(const Field& field) {
	const int width = field.get_width();
	const int height = field.get_height();

	int total = 0;
	std::optional<Position> start;
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			if (field.is_passable({x, y})) {
				++total;
				if (!start) {
					start = Position{x, y};
				}
			}
		}
	}
	if (!start) {
		return false;
	}

	auto index = [width](Position p) {
		return static_cast<std::size_t>(p.y) * width + p.x;
	};

	std::vector<bool> visited(static_cast<std::size_t>(width) * height, false);
	std::queue<Position> queue;
	queue.push(*start);
	visited[index(*start)] = true;
	int reached = 1;

	const Position offsets[] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

	while (!queue.empty()) {
		Position current = queue.front();
		queue.pop();

		for (Position offset : offsets) {
			Position next{current.x + offset.x, current.y + offset.y};
			if (!field.is_passable(next) || visited[index(next)]) {
				continue;
			}
			visited[index(next)] = true;
			++reached;
			queue.push(next);
		}
	}

	return reached == total;
}
