#ifndef ABILITY_BASE_H
#define ABILITY_BASE_H

#include "ability.h"

class AbilityBase : public IAbility {
public:
	bool can_upgrade() const override { return true; }
	int upgrade_level() const override { return level; }

protected:
	int level = 0;
};

#endif
