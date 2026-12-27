#ifndef ABILITY_SYSTEM_H
#define ABILITY_SYSTEM_H

#include "ability.h"

#include <cstddef>
#include <optional>

class Field;
class MovementSystem;
class Robot;

class AbilitySystem {
public:
	AbilitySystem(Field& field, MovementSystem& movement);

	AbilityResult use(Robot& robot, std::size_t ability_index,
					  std::optional<Position> target = std::nullopt);

private:
	Field& field;
	MovementSystem& movement;
};

#endif
