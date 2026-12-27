#ifndef ABILITY_CONTEXT_H
#define ABILITY_CONTEXT_H

#include "position.h"
class Field;
class Robot;
class MovementSystem;

struct AbilityContext {
	Robot& user;
	Position user_pos;
	Field& field;
	MovementSystem& movement;
};

#endif
