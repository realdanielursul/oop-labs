#ifndef ABILITY_H
#define ABILITY_H

#include "ability_context.h"
#include "position.h"

#include <optional>

enum class AbilityType { AreaStrike, RangedStrike, Heal, Teleport };

enum class TargetKind {
	None,
	Robot,
	Cell
};

enum class AbilityResult {
	Success,
	NoSuchAbility,
	UserDead,
	NotOnField,
	NeedTarget,
	OutOfRange,
	InvalidTarget,
	NotEnoughEnergy,
	Slowed,
	Overloaded
};

class IAbility {
public:
	virtual ~IAbility() = 0;

	virtual AbilityType type() const = 0;
	virtual TargetKind target_kind() const = 0;
	virtual int energy_cost() const = 0;
	virtual int range() const = 0;
	virtual int power() const = 0;
	virtual int upgrade_level() const = 0;

	virtual bool can_upgrade() const = 0;
	virtual void upgrade() = 0;

	virtual AbilityResult check_target(const AbilityContext& ctx,
									   std::optional<Position> target) const = 0;

	virtual void apply(AbilityContext& ctx, std::optional<Position> target) = 0;
};

inline IAbility::~IAbility() {}

#endif
