#ifndef AREA_STRIKE_H
#define AREA_STRIKE_H

#include "ability_base.h"

class AreaStrike : public AbilityBase {
public:
	AbilityType type() const override;
	TargetKind target_kind() const override;
	int energy_cost() const override;
	int range() const override;
	int power() const override;
	void upgrade() override;
	AbilityResult check_target(const AbilityContext& ctx,
							   std::optional<Position> target) const override;
	void apply(AbilityContext& ctx, std::optional<Position> target) override;

private:
	int radius = 1;
	int damage = 12;
};

#endif
