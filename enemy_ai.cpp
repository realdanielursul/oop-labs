#include "enemy_ai.h"

#include "ability_system.h"
#include "field.h"
#include "movement_system.h"
#include "robot.h"

#include <cstddef>
#include <optional>
#include <queue>
#include <vector>

namespace {
constexpr int TELEPORT_WHEN_FARTHER_THAN = 2;

constexpr Direction ALL_DIRECTIONS[] = {
	Direction::Up, Direction::Down, Direction::Left, Direction::Right};
}

std::optional<Direction> EnemyAI::first_step_towards(const Field& field, Position from, Position to) const {
	const int width = field.get_width();
	const int height = field.get_height();
	auto index = [width](Position p) {
		return static_cast<std::size_t>(p.y) * width + p.x;
	};

	std::vector<bool> visited(static_cast<std::size_t>(width) * height, false);
	std::vector<Direction> first_dir(visited.size(), Direction::Up);

	std::queue<Position> queue;
	visited[index(from)] = true;

	for (Direction dir : ALL_DIRECTIONS) {
		Position next = MovementSystem::step(from, dir);
		if (next == to) {
			return dir;
		}
		if (field.can_enter(next)) {
			visited[index(next)] = true;
			first_dir[index(next)] = dir;
			queue.push(next);
		}
	}

	while (!queue.empty()) {
		Position current = queue.front();
		queue.pop();

		for (Direction dir : ALL_DIRECTIONS) {
			Position next = MovementSystem::step(current, dir);
			if (next == to) {
				return first_dir[index(current)];
			}
			if (!field.can_enter(next) || visited[index(next)]) {
				continue;
			}
			visited[index(next)] = true;
			first_dir[index(next)] = first_dir[index(current)];
			queue.push(next);
		}
	}

	return std::nullopt;
}

void EnemyAI::try_heal(Robot& self, AbilitySystem& abilities) const {
	auto heal = self.ability_index(AbilityType::Heal);
	if (!heal) {
		return;
	}
	while (self.get_hp() * 2 <= self.get_max_hp()) {
		if (abilities.use(self, *heal) != AbilityResult::Success) {
			break;
		}
	}
}

void EnemyAI::try_teleport(Robot& self, Position from, Position target,
				  const Field& field, AbilitySystem& abilities) const {
	auto teleport = self.ability_index(AbilityType::Teleport);
	if (!teleport) {
		return;
	}

	const int current = from.chebyshev_distance(target);
	if (current <= TELEPORT_WHEN_FARTHER_THAN) {
		return;
	}

	const int range = self.get_ability(*teleport)->range();
	std::optional<Position> best;
	int best_distance = current;

	for (int y = from.y - range; y <= from.y + range; ++y) {
		for (int x = from.x - range; x <= from.x + range; ++x) {
			Position p{x, y};
			if (!field.can_enter(p)) {
				continue;
			}
			int d = p.chebyshev_distance(target);
			if (d < best_distance) {
				best_distance = d;
				best = p;
			}
		}
	}

	if (best) {
		abilities.use(self, *teleport, best);
	}
}

void EnemyAI::act(Robot& self, const Robot& target, const Field& field,
				  MovementSystem& movement, AbilitySystem& abilities) const {
	auto from = field.find_robot(self);
	auto to = field.find_robot(target);
	if (!from || !to) {
		return;
	}

	try_heal(self, abilities);
	try_teleport(self, *from, *to, field, abilities);

	from = field.find_robot(self);
	if (!from) {
		return;
	}

	if (auto dir = first_step_towards(field, *from, *to)) {
		movement.try_move(self, *dir);
	}
}
