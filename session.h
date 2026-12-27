#pragma once

#include "command.h"
#include "level.h"
#include <variant>

using Result = std::variant<MoveResult, AbilityResult, bool>;

class Session {
public:
	virtual ~Session() = default;
	virtual const Level& level() const = 0;
	virtual int level_number() const = 0;
	virtual Result execute(const Command& command) = 0;
};
