#ifndef ABILITIES_H
#define ABILITIES_H

#include "ability_base.h"
#include "area_strike.h"
#include "ranged_strike.h"
#include "heal.h"
#include "teleport.h"

#include <memory>

class Abilities {
public:
	inline static constexpr AbilityType types[] = {
		AbilityType::AreaStrike, AbilityType::RangedStrike,
		AbilityType::Heal, AbilityType::Teleport};

	static std::unique_ptr<IAbility> create(AbilityType type);
};

#endif
