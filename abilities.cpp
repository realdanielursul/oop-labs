#include "abilities.h"

#include "field.h"
#include "movement_system.h"
#include "robot.h"
#include "statuses.h"

#include <algorithm>
#include <memory>
#include <vector>
#include <stdexcept>

namespace {
constexpr int AREA_COST = 20;
constexpr int AREA_RADIUS_UPGRADE = 1;

constexpr int RANGED_COST = 15;
constexpr int RANGED_RANGE = 3;
constexpr int RANGED_DAMAGE_UPGRADE = 6;
constexpr int RANGED_BURN_TURNS = 2;
constexpr int RANGED_BURN_DAMAGE = 4;

constexpr int HEAL_COST = 20;
constexpr int HEAL_UPGRADE = 10;

constexpr int TELEPORT_RANGE = 5;
constexpr int TELEPORT_COST_UPGRADE = 5;
constexpr int TELEPORT_MIN_COST = 5;
}

AbilityType AreaStrike::type() const { return AbilityType::AreaStrike; }
TargetKind AreaStrike::target_kind() const { return TargetKind::None; }
int AreaStrike::energy_cost() const { return AREA_COST; }
int AreaStrike::range() const { return radius; }
int AreaStrike::power() const { return damage; }

void AreaStrike::upgrade() {
	radius += AREA_RADIUS_UPGRADE;
	++level;
}

AbilityResult AreaStrike::check_target(const AbilityContext&, std::optional<Position>) const {
	return AbilityResult::Success;
}

void AreaStrike::apply(AbilityContext& ctx, std::optional<Position>) {
	std::vector<Robot*> targets;
	for (int y = ctx.user_pos.y - radius; y <= ctx.user_pos.y + radius; ++y) {
		for (int x = ctx.user_pos.x - radius; x <= ctx.user_pos.x + radius; ++x) {
			Robot* robot = ctx.field.get_robot({x, y});
			if (robot != nullptr && robot != &ctx.user && robot->is_alive()) {
				targets.push_back(robot);
			}
		}
	}

	for (Robot* target : targets) {
		ctx.user.deal_damage(*target, damage);
		target->add_status(std::make_unique<OverloadStatus>());
	}
}

AbilityType RangedStrike::type() const { return AbilityType::RangedStrike; }
TargetKind RangedStrike::target_kind() const { return TargetKind::Robot; }
int RangedStrike::energy_cost() const { return RANGED_COST; }
int RangedStrike::range() const { return RANGED_RANGE; }
int RangedStrike::power() const { return damage; }

void RangedStrike::upgrade() {
	damage += RANGED_DAMAGE_UPGRADE;
	++level;
}

AbilityResult RangedStrike::check_target(const AbilityContext& ctx,
										 std::optional<Position> target) const {
	if (!target) {
		return AbilityResult::NeedTarget;
	}
	if (!ctx.field.is_inside(*target)) {
		return AbilityResult::InvalidTarget;
	}
	if (ctx.user_pos.chebyshev_distance(*target) > RANGED_RANGE) {
		return AbilityResult::OutOfRange;
	}
	const Robot* robot = ctx.field.get_robot(*target);
	if (robot == nullptr || robot == &ctx.user || !robot->is_alive()) {
		return AbilityResult::InvalidTarget;
	}
	return AbilityResult::Success;
}

void RangedStrike::apply(AbilityContext& ctx, std::optional<Position> target) {
	Robot* robot = ctx.field.get_robot(*target);
	ctx.user.deal_damage(*robot, damage);
	robot->add_status(std::make_unique<BurnStatus>(RANGED_BURN_TURNS, RANGED_BURN_DAMAGE));
}

AbilityType Heal::type() const { return AbilityType::Heal; }
TargetKind Heal::target_kind() const { return TargetKind::None; }
int Heal::energy_cost() const { return HEAL_COST; }
int Heal::range() const { return 0; }
int Heal::power() const { return amount; }

void Heal::upgrade() {
	amount += HEAL_UPGRADE;
	++level;
}

AbilityResult Heal::check_target(const AbilityContext&, std::optional<Position>) const {
	return AbilityResult::Success;
}

void Heal::apply(AbilityContext& ctx, std::optional<Position>) {
	const int missing = ctx.user.get_max_hp() - ctx.user.get_hp();
	const int excess = amount - missing;

	ctx.user.heal(amount);
	if (excess > 0) {
		ctx.user.add_status(std::make_unique<ShieldStatus>(excess));
	}
}

AbilityType Teleport::type() const { return AbilityType::Teleport; }
TargetKind Teleport::target_kind() const { return TargetKind::Cell; }
int Teleport::energy_cost() const { return cost; }
int Teleport::range() const { return TELEPORT_RANGE; }
int Teleport::power() const { return 0; }

bool Teleport::can_upgrade() const {
	return cost > TELEPORT_MIN_COST;
}

void Teleport::upgrade() {
	if (!can_upgrade()) {
		return;
	}
	cost = std::max(TELEPORT_MIN_COST, cost - TELEPORT_COST_UPGRADE);
	++level;
}

AbilityResult Teleport::check_target(const AbilityContext& ctx,
									 std::optional<Position> target) const {
	if (!target) {
		return AbilityResult::NeedTarget;
	}
	if (!ctx.field.is_inside(*target) || *target == ctx.user_pos) {
		return AbilityResult::InvalidTarget;
	}
	if (ctx.user_pos.chebyshev_distance(*target) > TELEPORT_RANGE) {
		return AbilityResult::OutOfRange;
	}
	if (!ctx.user.can_move()) {
		return AbilityResult::Slowed;
	}
	if (!ctx.field.can_enter(*target)) {
		return AbilityResult::InvalidTarget;
	}
	return AbilityResult::Success;
}

void Teleport::apply(AbilityContext& ctx, std::optional<Position> target) {
	ctx.field.move_robot(ctx.user_pos, *target);
	ctx.movement.apply_cell_statuses(ctx.user, *target);
}

std::unique_ptr<IAbility> Abilities::create(AbilityType type) {
	switch (type) {
		case AbilityType::AreaStrike:   return std::make_unique<AreaStrike>();
		case AbilityType::RangedStrike: return std::make_unique<RangedStrike>();
		case AbilityType::Heal:         return std::make_unique<Heal>();
		case AbilityType::Teleport:     return std::make_unique<Teleport>();
	}
	throw std::invalid_argument("Unknown ability type");
}
