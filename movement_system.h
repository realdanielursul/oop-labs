#ifndef MOVEMENT_SYSTEM_H
#define MOVEMENT_SYSTEM_H

#include "position.h"

#include <random>

class Field;
class Robot;

enum class Direction { Up, Down, Left, Right };

enum class MoveResult {
	Moved,
	Interacted,
	OutOfBounds,
	Blocked,
	NotEnoughEnergy,
	Slowed,
	NotOnField,
	Dead
};

class MovementSystem {
public:
	static Position step(Position from, Direction dir);
	MovementSystem(Field& field, std::mt19937& rng, int move_cost = 5, int interact_cost = 10);

	MoveResult try_move(Robot& robot, Direction dir);

	void apply_cell_statuses(Robot& robot, Position cell, bool ends_turn = false);

	int get_move_cost() const;
	int get_interact_cost() const;

private:
	Field& field;
	std::mt19937& rng;
	int move_cost;
	int interact_cost;
};

#endif
