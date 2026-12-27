#ifndef TELEPORT_H
#define TELEPORT_H

#include "ability_base.h"

class Teleport : public AbilityBase {
public:
	AbilityType type() const override;
	TargetKind target_kind() const override;
	int energy_cost() const override;
	int range() const override;
	int power() const override;
	bool can_upgrade() const override;
	void upgrade() override;
	AbilityResult check_target(const AbilityContext& ctx,
							   std::optional<Position> target) const override;
	void apply(AbilityContext& ctx, std::optional<Position> target) override;

private:
	int cost = 30;
};

#endif
