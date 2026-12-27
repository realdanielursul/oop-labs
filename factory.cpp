#include "factory.h"

#include "field.h"
#include "robot.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>

Factory::Factory(Position top_left, int spawn_interval, EnemyStats stats)
	: top_left(top_left), spawn_interval(spawn_interval), stats(stats) {
	if (spawn_interval < 1) {
		throw std::invalid_argument("Factory: spawn_interval must be at least 1");
	}
	if (stats.max_hp <= 0 || stats.max_energy <= 0 || stats.damage <= 0) {
		throw std::invalid_argument("Factory: enemy stats must be positive");
	}
}

std::unique_ptr<Robot> Factory::try_spawn(Field& field, std::mt19937& rng) {
	if (turns_since_spawn < spawn_interval) {
		++turns_since_spawn;
	}
	if (turns_since_spawn < spawn_interval) {
		return nullptr;
	}

	std::vector<Position> cells = free_neighbours(field);
	if (cells.empty()) {
		return nullptr;
	}

	std::uniform_int_distribution<std::size_t> dist(0, cells.size() - 1);
	Position spawn_pos = cells[dist(rng)];

	auto enemy = std::make_unique<Robot>(Team::Enemy, stats.max_hp, stats.max_energy, stats.damage);
	field.place_robot(spawn_pos, *enemy);
	turns_since_spawn = 0;
	return enemy;
}

std::vector<Position> Factory::free_neighbours(const Field& field) const {
	std::vector<Position> result;
	for (int y = top_left.y - 1; y <= top_left.y + SIZE; ++y) {
		for (int x = top_left.x - 1; x <= top_left.x + SIZE; ++x) {
			Position p{x, y};
			if (!occupies(p) && field.can_enter(p)) {
				result.push_back(p);
			}
		}
	}
	return result;
}

Position Factory::get_position() const {
	return top_left;
}

bool Factory::occupies(Position p) const {
	return p.x >= top_left.x && p.x < top_left.x + SIZE &&
		   p.y >= top_left.y && p.y < top_left.y + SIZE;
}

int Factory::get_spawn_interval() const {
	return spawn_interval;
}

int Factory::get_turns_until_spawn() const {
	return std::max(0, spawn_interval - turns_since_spawn);
}
