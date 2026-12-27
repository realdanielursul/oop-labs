#include "game.h"

#include "abilities.h"
#include "level_generator.h"

#include <algorithm>
#include <stdexcept>

namespace {
constexpr int PLAYER_HP = 100;
constexpr int PLAYER_ENERGY = 100;
constexpr int PLAYER_DAMAGE = 15;

constexpr EnemyStats ENEMY_STATS{40, 50, 8};

constexpr int MIN_ENEMY_DISTANCE = 4;
constexpr int MIN_FACTORY_DISTANCE = 4;
constexpr int FACTORY_SPAWN_INTERVAL = 5;
}

Game::Game(int width, int height, AbilityType starting_ability, int enemy_count, unsigned seed)
	: rng(seed),
	  field(width, height),
	  movement(field, rng),
	  abilities(field, movement),
	  player(std::make_unique<Robot>(Team::Player, PLAYER_HP, PLAYER_ENERGY, PLAYER_DAMAGE)) {
	if (enemy_count < 1) {
		throw std::invalid_argument("Game: enemy_count must be positive");
	}
	player->add_ability(Abilities::create(starting_ability));
	setup_level(enemy_count);
}

void Game::setup_level(int enemy_count) {
	LevelGenerator generator;
	generator.place_walls(field, rng);

	auto player_pos = generator.random_free_cell(field, rng);
	if (!player_pos) {
		throw std::runtime_error("Game: no free cell for player");
	}
	field.place_robot(*player_pos, *player);

	if (auto factory_pos = generator.place_factory(field, rng, *player_pos, MIN_FACTORY_DISTANCE)) {
		factories.emplace_back(*factory_pos, FACTORY_SPAWN_INTERVAL, ENEMY_STATS);
	}

	generator.place_cell_statuses(field, rng);

	for (int i = 0; i < enemy_count; ++i) {
		auto pos = generator.random_free_cell(field, rng, *player_pos, MIN_ENEMY_DISTANCE);
		if (!pos) {
			pos = generator.random_free_cell(field, rng);
		}
		if (!pos) {
			break;
		}

		auto enemy = std::make_unique<Robot>(Team::Enemy, ENEMY_STATS.max_hp,
											 ENEMY_STATS.max_energy, ENEMY_STATS.damage);
		give_enemy_ability(*enemy);
		field.place_robot(*pos, *enemy);
		enemies.push_back(std::move(enemy));
	}

	if (enemies.empty()) {
		throw std::runtime_error("Game: no free cells for enemies");
	}
}

void Game::give_enemy_ability(Robot& enemy) {
	std::bernoulli_distribution coin(0.5);
	enemy.add_ability(Abilities::create(coin(rng) ? AbilityType::Heal : AbilityType::Teleport));
}

void Game::ensure_player_can_act() const {
	if (over) {
		throw std::logic_error("Game: game is over");
	}
	if (awaiting_upgrade()) {
		throw std::logic_error("Game: choose an upgrade first");
	}
}

MoveResult Game::player_move(Direction dir) {
	ensure_player_can_act();

	MoveResult result = movement.try_move(*player, dir);
	if (result == MoveResult::Moved || result == MoveResult::Interacted) {
		finish_turn();
	}
	return result;
}

AbilityResult Game::player_use_ability(std::size_t index, std::optional<Position> target) {
	ensure_player_can_act();

	AbilityResult result = abilities.use(*player, index, target);
	if (result == AbilityResult::Success) {
		remove_dead_enemies();
		update_result();
	}
	return result;
}

void Game::player_wait() {
	ensure_player_can_act();
	finish_turn();
}

bool Game::awaiting_upgrade() const {
	return player->get_pending_upgrades() > 0;
}

std::vector<UpgradeOption> Game::get_upgrade_options() const {
	std::vector<UpgradeOption> options;
	for (AbilityType type : Abilities::types) {
		if (auto index = player->ability_index(type)) {
			if (player->get_ability(*index)->can_upgrade()) {
				options.push_back({UpgradeOption::Kind::Improve, type});
			}
		} else {
			options.push_back({UpgradeOption::Kind::NewAbility, type});
		}
	}
	return options;
}

bool Game::apply_upgrade(const UpgradeOption& option) {
	if (!awaiting_upgrade()) {
		return false;
	}

	if (option.kind == UpgradeOption::Kind::NewAbility) {
		if (!player->add_ability(Abilities::create(option.ability))) {
			return false;
		}
	} else {
		auto index = player->ability_index(option.ability);
		if (!index || !player->get_ability(*index)->can_upgrade()) {
			return false;
		}
		player->get_ability(*index)->upgrade();
	}

	player->consume_pending_upgrade();
	return true;
}

void Game::finish_turn() {
	remove_dead_enemies();
	update_result();

	if (!over) {
		run_ai();
		remove_dead_enemies();
		update_result();
	}

	if (!over) {
		process_statuses();
		remove_dead_enemies();
		update_result();
	}

	if (!over) {
		spawn_enemies();
	}

	restore_all_energy();

	if (!over) {
		++turn;
	}
}

void Game::run_ai() {
	for (auto& enemy : enemies) {
		if (!player->is_alive()) {
			return;
		}
		if (enemy->is_alive()) {
			ai.act(*enemy, *player, field, movement, abilities);
		}
	}
}

void Game::spawn_enemies() {
	for (auto& factory : factories) {
		if (auto enemy = factory.try_spawn(field, rng)) {
			give_enemy_ability(*enemy);
			enemies.push_back(std::move(enemy));
		}
	}
}

void Game::process_statuses() {
	if (player->is_alive()) {
		player->process_turn_end();
	}
	for (auto& enemy : enemies) {
		if (enemy->is_alive()) {
			enemy->process_turn_end();
		}
	}
}

void Game::remove_dead_enemies() {
	for (const auto& enemy : enemies) {
		if (!enemy->is_alive()) {
			if (auto pos = field.find_robot(*enemy)) {
				field.remove_robot(*pos);
			}
		}
	}

	enemies.erase(
		std::remove_if(enemies.begin(), enemies.end(),
					   [](const std::unique_ptr<Robot>& e) { return !e->is_alive(); }),
		enemies.end());
}

void Game::restore_all_energy() {
	if (player->is_alive()) {
		player->restore_energy();
	}
	for (auto& enemy : enemies) {
		enemy->restore_energy();
	}
}

void Game::update_result() {
	if (!player->is_alive()) {
		over = true;
		won = false;
		return;
	}
	if (enemies.empty()) {
		over = true;
		won = true;
	}
}

bool Game::is_over() const {
	return over;
}

bool Game::is_won() const {
	return won;
}

int Game::get_turn() const {
	return turn;
}

const Field& Game::get_field() const {
	return field;
}

const Robot& Game::get_player() const {
	return *player;
}

std::vector<const Robot*> Game::get_enemies() const {
	std::vector<const Robot*> result;
	result.reserve(enemies.size());
	for (const auto& enemy : enemies) {
		result.push_back(enemy.get());
	}
	return result;
}

const std::vector<Factory>& Game::get_factories() const {
	return factories;
}
