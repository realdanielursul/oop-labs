#ifndef ENEMY_AI_H
#define ENEMY_AI_H

#include "movement_system.h"
#include <optional>

class AbilitySystem;
class Field;
class MovementSystem;
class Robot;

class EnemyAI {
public:
	void act(Robot& self, const Robot& target, const Field& field,
			 MovementSystem& movement, AbilitySystem& abilities) const;

private:
	std::optional<Direction> first_step_towards(const Field& field, Position from, Position to) const;
	void try_heal(Robot& self, AbilitySystem& abilities) const;
	void try_teleport(Robot& self, Position from, Position target,
				  const Field& field, AbilitySystem& abilities) const;
};

#endif
