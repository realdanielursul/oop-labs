#ifndef UPGRADE_OPTION_H
#define UPGRADE_OPTION_H

#include "ability.h"

struct UpgradeOption {
	enum class Kind { NewAbility, Improve };
	Kind kind;
	AbilityType ability;
};

#endif
