#include "movement_system.h"

#include "field.h"
#include "robot.h"

#include <cstddef>
#include <stdexcept>

Position MovementSystem::step(Position from, Direction dir) {
	switch (dir) {
		case Direction::Up:    return {from.x, from.y - 1};
		case Direction::Down:  return {from.x, from.y + 1};
		case Direction::Left:  return {from.x - 1, from.y};
		case Direction::Right: return {from.x + 1, from.y};
	}
	return from;
}

MovementSystem::MovementSystem(Field& field, std::mt19937& rng, int move_cost, int interact_cost)
	: field(field), rng(rng), move_cost(move_cost), interact_cost(interact_cost) {
	if (move_cost < 0 || interact_cost < 0) {
		throw std::invalid_argument("MovementSystem: costs must be non-negative");
	}
}

MoveResult MovementSystem::try_move(Robot& robot, Direction dir) {
	if (!robot.is_alive()) {
		return MoveResult::Dead;
	}

	auto from = field.find_robot(robot);
	if (!from) {
		return MoveResult::NotOnField;
	}

	Position to = step(*from, dir);
	if (!field.is_inside(to)) {
		return MoveResult::OutOfBounds;
	}
	if (!field.is_passable(to)) {
		return MoveResult::Blocked;
	}

	Robot* other = field.get_robot(to);
	if (other == nullptr && !robot.can_move()) {
		return MoveResult::Slowed;
	}

	int cost = (other != nullptr) ? interact_cost : move_cost;
	if (!robot.spend_energy(cost)) {
		return MoveResult::NotEnoughEnergy;
	}

	if (other != nullptr) {
		robot.interact(*other);
		return MoveResult::Interacted;
	}

	field.move_robot(*from, to);
	apply_cell_statuses(robot, to, true);
	return MoveResult::Moved;
}

void MovementSystem::apply_cell_statuses(Robot& robot, Position cell, bool ends_turn) {
	auto statuses = field.clone_cell_statuses(cell);
	if (statuses.empty()) {
		return;
	}

	for (auto& status : statuses) {
		if (ends_turn) {
			status->on_step_end();
		}
		robot.add_status(std::move(status));
	}

	std::uniform_int_distribution<std::size_t> dist(0, statuses.size() - 1);
	field.remove_cell_status(cell, dist(rng));
}

int MovementSystem::get_move_cost() const {
	return move_cost;
}

int MovementSystem::get_interact_cost() const {
	return interact_cost;
}
