#ifndef LEVEL_H
#define LEVEL_H

#include "upgrade_option.h"
#include "ability.h"
#include "ability_system.h"
#include "enemy_ai.h"
#include "factory.h"
#include "field.h"
#include "movement_system.h"
#include "robot.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <random>
#include <vector>
#include <string>

class Level {
public:
	Level(std::unique_ptr<Robot> hero, unsigned seed, int difficulty);
	Level(std::unique_ptr<Robot> hero, unsigned seed, const std::vector<std::string>& rows);
	std::unique_ptr<Robot> take_player();

	Level(const Level&) = delete;
	Level& operator=(const Level&) = delete;
	Level(Level&&) = delete;
	Level& operator=(Level&&) = delete;

	MoveResult player_move(Direction dir);
	AbilityResult player_use_ability(std::size_t index,
									 std::optional<Position> target = std::nullopt);
	void player_wait();

	bool awaiting_upgrade() const;
	std::vector<UpgradeOption> get_upgrade_options() const;
	bool apply_upgrade(const UpgradeOption& option);

	bool is_over() const;
	bool is_won() const;
	int get_turn() const;

	const Field& get_field() const;
	const Robot& get_player() const;
	std::vector<const Robot*> get_enemies() const;
	const std::vector<Factory>& get_factories() const;

private:
	void ensure_player_can_act() const;
	void add_enemy(Position pos, AbilityType type, int difficulty);
	AbilityType random_ability();
	void finish_turn();
	void run_ai();
	void spawn_enemies();
	void process_statuses();
	void remove_dead_enemies();
	void restore_all_energy();
	void update_result();

	std::mt19937 rng;
	Field field;
	MovementSystem movement;
	AbilitySystem abilities;
	EnemyAI ai;

	std::unique_ptr<Robot> player;
	std::vector<std::unique_ptr<Robot>> enemies;
	std::vector<Factory> factories;

	int enemy_level = 1;
	int turn = 1;
	bool over = false;
	bool won = false;
};

#endif
