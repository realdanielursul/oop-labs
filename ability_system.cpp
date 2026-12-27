#include "ability_system.h"

#include "field.h"
#include "movement_system.h"
#include "robot.h"

AbilitySystem::AbilitySystem(Field& field, MovementSystem& movement)
	: field(field), movement(movement) {}

AbilityResult AbilitySystem::use(Robot& robot, std::size_t ability_index,
								 std::optional<Position> target) {
	if (!robot.is_alive()) {
		return AbilityResult::UserDead;
	}

	auto pos = field.find_robot(robot);
	if (!pos) {
		return AbilityResult::NotOnField;
	}

	IAbility* ability = robot.get_ability(ability_index);
	if (ability == nullptr) {
		return AbilityResult::NoSuchAbility;
	}

	AbilityContext ctx{robot, *pos, field, movement};

	AbilityResult check = ability->check_target(ctx, target);
	if (check != AbilityResult::Success) {
		return check;
	}

	if (robot.get_energy() < ability->energy_cost()) {
		return AbilityResult::NotEnoughEnergy;
	}

	if (!robot.try_start_ability()) {
		return AbilityResult::Overloaded;
	}

	robot.spend_energy(ability->energy_cost());
	ability->apply(ctx, target);
	return AbilityResult::Success;
}
