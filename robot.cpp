#include "robot.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace {
constexpr int ENERGY_REGEN_DIVISOR = 5;
constexpr int XP_PER_HIT = 1;
constexpr int XP_PER_KILL = 5;

constexpr int RANK_UP_HP = 20;
constexpr int RANK_UP_ENERGY = 10;
constexpr int RANK_UP_DAMAGE = 5;
}

void Robot::require_non_negative(int amount, const char* what) {
	if (amount < 0) {
		throw std::invalid_argument(what);
	}
}

Robot::Robot(Team team, int max_hp, int max_energy, int damage,
			 int xp_to_next_rank, int max_rank)
	: team(team),
	  max_rank(max_rank),
	  xp_to_next_rank(xp_to_next_rank),
	  max_hp(max_hp),
	  hp(max_hp),
	  max_energy(max_energy),
	  energy(max_energy),
	  damage(damage) {
	if (max_hp <= 0 || max_energy <= 0 || damage <= 0 ||
		xp_to_next_rank <= 0 || max_rank < 1) {
		throw std::invalid_argument("Robot: invalid characteristics");
	}
}

void Robot::set_hp(int value) {
	hp = std::clamp(value, 0, max_hp);
}

void Robot::set_energy(int value) {
	energy = std::clamp(value, 0, max_energy);
}

void Robot::set_max_hp(int value) {
	if (value <= 0) {
		throw std::invalid_argument("Robot: max_hp must be positive");
	}
	max_hp = value;
	hp = std::min(hp, max_hp);
}

void Robot::set_max_energy(int value) {
	if (value <= 0) {
		throw std::invalid_argument("Robot: max_energy must be positive");
	}
	max_energy = value;
	energy = std::min(energy, max_energy);
}

void Robot::set_damage(int value) {
	if (value <= 0) {
		throw std::invalid_argument("Robot: damage must be positive");
	}
	damage = value;
}

Team Robot::get_team() const { return team; }
int Robot::get_rank() const { return rank; }
int Robot::get_max_rank() const { return max_rank; }
int Robot::get_xp() const { return xp; }
int Robot::get_xp_to_next_rank() const { return xp_to_next_rank; }
int Robot::get_hp() const { return hp; }
int Robot::get_max_hp() const { return max_hp; }
int Robot::get_energy() const { return energy; }
int Robot::get_max_energy() const { return max_energy; }
int Robot::get_damage() const { return damage; }
bool Robot::is_alive() const { return hp > 0; }

void Robot::take_damage(int amount) {
	require_non_negative(amount, "Robot: damage amount must be non-negative");

	for (auto& status : statuses) {
		if (!status->is_expired()) {
			amount = status->absorb_damage(amount);
		}
	}
	set_hp(hp - amount);
}

void Robot::heal(int amount) {
	require_non_negative(amount, "Robot: heal amount must be non-negative");
	if (!is_alive()) {
		return;
	}
	set_hp(hp + amount);
}

bool Robot::spend_energy(int amount) {
	require_non_negative(amount, "Robot: energy amount must be non-negative");
	if (energy < amount) {
		return false;
	}
	energy -= amount;
	return true;
}

void Robot::restore_energy() {
	set_energy(energy + std::max(1, max_energy / ENERGY_REGEN_DIVISOR));
}

void Robot::add_xp(int amount) {
	require_non_negative(amount, "Robot: xp amount must be non-negative");
	if (rank >= max_rank) {
		return;
	}

	xp += amount;
	while (rank < max_rank && xp >= xp_to_next_rank) {
		xp -= xp_to_next_rank;
		rank_up();
	}

	if (rank >= max_rank) {
		xp = 0;
	}
}

void Robot::rank_up() {
	++rank;
	xp_to_next_rank = xp_to_next_rank * 3 / 2;

	max_hp += RANK_UP_HP;
	hp = max_hp;
	max_energy += RANK_UP_ENERGY;
	damage += RANK_UP_DAMAGE;

	if (team == Team::Player) {
		++pending_upgrades;
	}
}

void Robot::deal_damage(Robot& target, int amount) {
	if (&target == this || !target.is_alive()) {
		return;
	}
	target.take_damage(amount);
	add_xp(target.is_alive() ? XP_PER_HIT : XP_PER_KILL);
}

void Robot::interact(Robot& other) {
	if (&other == this || !is_alive() || !other.is_alive()) {
		return;
	}

	if (team == other.team) {
		other.heal(damage);
		return;
	}

	deal_damage(other, damage);
}

bool Robot::add_ability(std::unique_ptr<IAbility> ability) {
	if (!ability || has_ability(ability->type())) {
		return false;
	}
	abilities.push_back(std::move(ability));
	return true;
}

bool Robot::has_ability(AbilityType type) const {
	return std::any_of(abilities.begin(), abilities.end(),
					   [type](const auto& a) { return a->type() == type; });
}

std::size_t Robot::ability_count() const {
	return abilities.size();
}

IAbility* Robot::get_ability(std::size_t index) {
	return index < abilities.size() ? abilities[index].get() : nullptr;
}

const IAbility* Robot::get_ability(std::size_t index) const {
	return index < abilities.size() ? abilities[index].get() : nullptr;
}

std::optional<std::size_t> Robot::ability_index(AbilityType type) const {
	for (std::size_t i = 0; i < abilities.size(); ++i) {
		if (abilities[i]->type() == type) {
			return i;
		}
	}
	return std::nullopt;
}

int Robot::get_pending_upgrades() const {
	return pending_upgrades;
}

bool Robot::consume_pending_upgrade() {
	if (pending_upgrades <= 0) {
		return false;
	}
	--pending_upgrades;
	return true;
}

void Robot::add_status(std::unique_ptr<IStatus> status) {
	if (!status) {
		throw std::invalid_argument("Robot: status must not be null");
	}

	remove_expired_statuses();
	if (IStatus* existing = find_active_status(status->type())) {
		existing->merge(*status);
		return;
	}
	statuses.push_back(std::move(status));
}

bool Robot::has_status(StatusType type) const {
	return std::any_of(statuses.begin(), statuses.end(), [type](const auto& s) {
		return !s->is_expired() && s->type() == type;
	});
}

bool Robot::can_move() const {
	return std::none_of(statuses.begin(), statuses.end(), [](const auto& s) {
		return !s->is_expired() && s->blocks_movement();
	});
}

bool Robot::try_start_ability() {
	for (auto& status : statuses) {
		if (!status->is_expired() && status->blocks_ability()) {
			status->on_ability_attempt();
			remove_expired_statuses();
			return false;
		}
	}
	return true;
}

void Robot::process_turn_end() {
	for (std::size_t i = 0; i < statuses.size(); ++i) {
		if (!statuses[i]->is_expired()) {
			statuses[i]->on_turn_end(*this);
		}
	}
	remove_expired_statuses();
}

void Robot::clear_statuses() {
	statuses.clear();
}

std::vector<const IStatus*> Robot::get_statuses() const {
	std::vector<const IStatus*> result;
	for (const auto& status : statuses) {
		if (!status->is_expired()) {
			result.push_back(status.get());
		}
	}
	return result;
}

void Robot::remove_expired_statuses() {
	statuses.erase(
		std::remove_if(statuses.begin(), statuses.end(),
					   [](const auto& s) { return s->is_expired(); }),
		statuses.end());
}

IStatus* Robot::find_active_status(StatusType type) {
	for (auto& status : statuses) {
		if (!status->is_expired() && status->type() == type) {
			return status.get();
		}
	}
	return nullptr;
}

void Robot::prepare_enemy(int difficulty) {
	if (team != Team::Enemy || difficulty < 1) {
		throw std::invalid_argument("Invalid enemy level");
	}
	while (rank < max_rank && rank < difficulty) {
		rank_up();
	}
	// After the rank cap, endless levels still increase enemy damage.
	damage = static_cast<int>(std::min<long long>(std::numeric_limits<int>::max(),
		static_cast<long long>(damage) + std::max(0, difficulty - max_rank)));
	energy = max_energy;
}
