#ifndef ROBOT_H
#define ROBOT_H

#include "ability.h"
#include "status.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

enum class Team { Player, Enemy };

class Robot {
public:
	Robot(Team team, int max_hp, int max_energy, int damage,
		  int xp_to_next_rank = 10, int max_rank = 10);

	Robot(const Robot&) = delete;
	Robot& operator=(const Robot&) = delete;

	void set_hp(int value);
	void set_energy(int value);

	void set_max_hp(int value);
	void set_max_energy(int value);
	void set_damage(int value);

	Team get_team() const;
	int get_rank() const;
	int get_max_rank() const;
	int get_xp() const;
	int get_xp_to_next_rank() const;
	int get_hp() const;
	int get_max_hp() const;
	int get_energy() const;
	int get_max_energy() const;
	int get_damage() const;
	bool is_alive() const;

	void take_damage(int amount);
	void heal(int amount);
	bool spend_energy(int amount);
	void restore_energy();
	void add_xp(int amount);
	void prepare_enemy(int difficulty);

	void deal_damage(Robot& target, int amount);

	void interact(Robot& other);

	bool add_ability(std::unique_ptr<IAbility> ability);
	bool has_ability(AbilityType type) const;
	std::size_t ability_count() const;
	IAbility* get_ability(std::size_t index);
	const IAbility* get_ability(std::size_t index) const;
	std::optional<std::size_t> ability_index(AbilityType type) const;

	int get_pending_upgrades() const;
	bool consume_pending_upgrade();

	void add_status(std::unique_ptr<IStatus> status);
	bool has_status(StatusType type) const;
	bool can_move() const;

	bool try_start_ability();

	void process_turn_end();
	void clear_statuses();
	std::vector<const IStatus*> get_statuses() const;

private:
	static void require_non_negative(int amount, const char* what);
	void rank_up();
	void remove_expired_statuses();
	IStatus* find_active_status(StatusType type);

	Team team;
	int rank = 1;
	int max_rank;
	int xp = 0;
	int xp_to_next_rank;
	int max_hp;
	int hp;
	int max_energy;
	int energy;
	int damage;

	std::vector<std::unique_ptr<IStatus>> statuses;
	std::vector<std::unique_ptr<IAbility>> abilities;
	int pending_upgrades = 0;
};

#endif
