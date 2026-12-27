#pragma once

#include "position.h"
#include <optional>

enum class Action {
	Up, Down, Left, Right, Wait, Use, Upgrade, View, Save, Load, Menu, Help
};

struct Command {
	Action action;
	int number = 0;
	std::optional<Position> target = std::nullopt;
};
