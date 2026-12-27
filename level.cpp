#include "level.h"

#include "abilities.h"
#include "statuses.h"
#include "level_generator.h"

#include <algorithm>
#include <stdexcept>

namespace {
constexpr EnemyStats ENEMY_STATS{40, 50, 8};

constexpr int MIN_ENEMY_DISTANCE = 4;
constexpr int MIN_FACTORY_DISTANCE = 4;
constexpr int FACTORY_SPAWN_INTERVAL = 5;
}

Level::Level(std::unique_ptr<Robot> hero, unsigned seed, int difficulty)
	: rng(seed), field(10, 10), movement(field, rng), abilities(field, movement),
	  player(std::move(hero)), enemy_level(difficulty) {
	LevelGenerator generator(0.15, std::min(0.9, 0.2 + 0.1 * (difficulty - 1)));
	generator.place_walls(field, rng);
	const auto start = generator.random_free_cell(field, rng).value();
	field.place_robot(start, *player);
	if (auto pos = generator.place_factory(field, rng, start, MIN_FACTORY_DISTANCE)) {
		factories.emplace_back(*pos, FACTORY_SPAWN_INTERVAL, ENEMY_STATS);
	}
	generator.place_cell_statuses(field, rng);
	for (int i = 0; i < 3; ++i) {
		auto pos = generator.random_free_cell(field, rng, start, MIN_ENEMY_DISTANCE);
		if (!pos) {
			pos = generator.random_free_cell(field, rng);
		}
		add_enemy(pos.value(), random_ability(), difficulty);
	}
}

Level::Level(std::unique_ptr<Robot> hero, unsigned seed, const std::vector<std::string>& rows)
	: rng(seed), field(rows.at(0).size(), rows.size()), movement(field, rng),
	  abilities(field, movement), player(std::move(hero)) {
	for (int y = 0; y < field.get_height(); ++y) {
		for (int x = 0; x < field.get_width(); ++x) {
			Position pos{x, y};
			switch (rows.at(y).at(x)) {
				case '#': field.set_passable(pos, false); break;
				case 'P': field.place_robot(pos, *player); break;
				case 'H': add_enemy(pos, AbilityType::Heal, 1); break;
				case 'T': add_enemy(pos, AbilityType::Teleport, 1); break;
				case 's': field.add_cell_status(pos, std::make_unique<SlowStatus>()); break;
				case 'o': field.add_cell_status(pos, std::make_unique<OverloadStatus>()); break;
				case 'b': field.add_cell_status(pos, std::make_unique<BurnStatus>(3)); break;
				case '+': field.add_cell_status(pos, std::make_unique<ShieldStatus>(10)); break;
				case '.': break;
				default: throw std::invalid_argument("Unknown map symbol");
			}
		}
	}
}

std::unique_ptr<Robot> Level::take_player() {
	if (!won) {
		throw std::logic_error("Level not complete");
	}
	field.remove_robot(field.find_robot(*player).value());
	player->clear_statuses();
	player->set_energy(player->get_max_energy());
	return std::move(player);
}

void Level::add_enemy(Position pos, AbilityType type, int difficulty) {
	auto enemy = std::make_unique<Robot>(Team::Enemy, ENEMY_STATS.max_hp,
										 ENEMY_STATS.max_energy, ENEMY_STATS.damage);
	enemy->prepare_enemy(difficulty);
	enemy->add_ability(Abilities::create(type));
	if (!field.place_robot(pos, *enemy)) {
		throw std::invalid_argument("Invalid enemy position");
	}
	enemies.push_back(std::move(enemy));
}

AbilityType Level::random_ability() {
	return std::bernoulli_distribution(0.5)(rng) ? AbilityType::Heal : AbilityType::Teleport;
}

void Level::ensure_player_can_act() const {
	if (over) {
		throw std::logic_error("Level: game is over");
	}
	if (awaiting_upgrade()) {
		throw std::logic_error("Level: choose an upgrade first");
	}
}

MoveResult Level::player_move(Direction dir) {
	ensure_player_can_act();

	MoveResult result = movement.try_move(*player, dir);
	if (result == MoveResult::Moved || result == MoveResult::Interacted) {
		finish_turn();
	}
	return result;
}

AbilityResult Level::player_use_ability(std::size_t index, std::optional<Position> target) {
	ensure_player_can_act();

	AbilityResult result = abilities.use(*player, index, target);
	if (result == AbilityResult::Success) {
		remove_dead_enemies();
		update_result();
	}
	return result;
}

void Level::player_wait() {
	ensure_player_can_act();
	finish_turn();
}

bool Level::awaiting_upgrade() const {
	return player->get_pending_upgrades() > 0;
}

std::vector<UpgradeOption> Level::get_upgrade_options() const {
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

bool Level::apply_upgrade(const UpgradeOption& option) {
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

void Level::finish_turn() {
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

void Level::run_ai() {
	for (auto& enemy : enemies) {
		if (!player->is_alive()) {
			return;
		}
		if (enemy->is_alive()) {
			ai.act(*enemy, *player, field, movement, abilities);
		}
	}
}

void Level::spawn_enemies() {
	for (auto& factory : factories) {
		if (auto enemy = factory.try_spawn(field, rng)) {
			enemy->prepare_enemy(enemy_level);
			enemy->add_ability(Abilities::create(random_ability()));
			enemies.push_back(std::move(enemy));
		}
	}
}

void Level::process_statuses() {
	if (player->is_alive()) {
		player->process_turn_end();
	}
	for (auto& enemy : enemies) {
		if (enemy->is_alive()) {
			enemy->process_turn_end();
		}
	}
}

void Level::remove_dead_enemies() {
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

void Level::restore_all_energy() {
	if (player->is_alive()) {
		player->restore_energy();
	}
	for (auto& enemy : enemies) {
		enemy->restore_energy();
	}
}

void Level::update_result() {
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

bool Level::is_over() const {
	return over;
}

bool Level::is_won() const {
	return won;
}

int Level::get_turn() const {
	return turn;
}

const Field& Level::get_field() const {
	return field;
}

const Robot& Level::get_player() const {
	return *player;
}

std::vector<const Robot*> Level::get_enemies() const {
	std::vector<const Robot*> result;
	result.reserve(enemies.size());
	for (const auto& enemy : enemies) {
		result.push_back(enemy.get());
	}
	return result;
}

const std::vector<Factory>& Level::get_factories() const {
	return factories;
}
