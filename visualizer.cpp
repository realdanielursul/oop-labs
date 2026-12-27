#include "visualizer.h"

#include "display_names.h"
#include "factory.h"
#include "field.h"
#include "game.h"
#include "robot.h"

#include <cstddef>
#include <iostream>
#include <vector>

namespace {
constexpr const char* RESET = "\033[0m";
constexpr const char* BG_RED = "\033[41m";
constexpr const char* BG_YELLOW = "\033[43m";
constexpr const char* BG_CYAN = "\033[46m";
constexpr const char* BG_MAGENTA = "\033[45m";
}

void Visualizer::print_position(std::ostream& out, Position p) const {
	out << "(" << p.x << "," << p.y << ")";
}

void Visualizer::print_statuses(std::ostream& out, const Robot& robot) const {
	const auto statuses = robot.get_statuses();
	if (statuses.empty()) {
		return;
	}
	out << "  [";
	for (std::size_t i = 0; i < statuses.size(); ++i) {
		if (i > 0) {
			out << " ";
		}
		out << DisplayNames::status_name(statuses[i]->type());
		if (statuses[i]->type() != StatusType::Overload) {
			out << "(" << statuses[i]->magnitude() << ")";
		}
	}
	out << "]";
}

void Visualizer::print_player_abilities(std::ostream& out, const Robot& player) const {
	out << "Abilities:\n";
	for (std::size_t i = 0; i < player.ability_count(); ++i) {
		const IAbility* ability = player.get_ability(i);
		out << "  " << (i + 1) << ") " << DisplayNames::ability_name(ability->type())
			<< "  cost " << ability->energy_cost();
		if (ability->range() > 0) {
			out << "  range " << ability->range();
		}
		if (ability->power() > 0) {
			out << "  power " << ability->power();
		}
		out << "  lvl " << ability->upgrade_level() << "\n";
	}
}

char Visualizer::cell_symbol(const Game& game, Position p) {
	for (const Factory& factory : game.get_factories()) {
		if (factory.occupies(p)) {
			return 'F';
		}
	}

	const Field& field = game.get_field();
	if (const Robot* robot = field.get_robot(p)) {
		if (robot->get_team() == Team::Player) {
			return robot->is_alive() ? 'P' : 'x';
		}
		return 'E';
	}
	return field.is_passable(p) ? '.' : '#';
}

const char* Visualizer::cell_color(const Game& game, Position p) const {
	const Field& field = game.get_field();

	switch (mode) {
		case ViewMode::Standard:
			return nullptr;

		case ViewMode::Enemies: {
			const Robot* robot = field.get_robot(p);
			return (robot != nullptr && robot->get_team() == Team::Enemy) ? BG_RED : nullptr;
		}

		case ViewMode::Walls:
			return field.is_passable(p) ? nullptr : BG_YELLOW;

		case ViewMode::StatusCells: {
			const std::size_t count = field.cell_status_count(p);
			if (count >= 2) {
				return BG_MAGENTA;
			}
			return count == 1 ? BG_CYAN : nullptr;
		}
	}
	return nullptr;
}

void Visualizer::print_mode_legend(std::ostream& out) const {
	out << "View: " << mode_name(mode);
	switch (mode) {
		case ViewMode::Standard:
			break;
		case ViewMode::Enemies:
			out << "  (" << BG_RED << " " << RESET << " enemy)";
			break;
		case ViewMode::Walls:
			out << "  (" << BG_YELLOW << " " << RESET << " impassable)";
			break;
		case ViewMode::StatusCells:
			out << "  (" << BG_CYAN << " " << RESET << " 1 status  "
				<< BG_MAGENTA << " " << RESET << " 2 statuses)";
			break;
	}
	out << "   m - switch view\n";
}

ViewMode Visualizer::get_mode() const {
	return mode;
}

void Visualizer::set_mode(ViewMode new_mode) {
	mode = new_mode;
}

void Visualizer::next_mode() {
	switch (mode) {
		case ViewMode::Standard:    mode = ViewMode::Enemies; break;
		case ViewMode::Enemies:     mode = ViewMode::Walls; break;
		case ViewMode::Walls:       mode = ViewMode::StatusCells; break;
		case ViewMode::StatusCells: mode = ViewMode::Standard; break;
	}
}

const char* Visualizer::mode_name(ViewMode mode) {
	switch (mode) {
		case ViewMode::Standard:    return "Standard";
		case ViewMode::Enemies:     return "Enemies";
		case ViewMode::Walls:       return "Walls";
		case ViewMode::StatusCells: return "Status cells";
	}
	return "?";
}

void Visualizer::render(const Game& game) const {
	render(game, std::cout);
}

void Visualizer::render(const Game& game, std::ostream& out) const {
	const Field& field = game.get_field();
	const Robot& player = game.get_player();

	out << "Turn " << game.get_turn() << "\n";

	out << "  ";
	for (int x = 0; x < field.get_width(); ++x) {
		out << x % 10;
	}
	out << "\n";
	for (int y = 0; y < field.get_height(); ++y) {
		out << y % 10 << " ";
		for (int x = 0; x < field.get_width(); ++x) {
			const Position p{x, y};
			if (const char* color = cell_color(game, p)) {
				out << color << cell_symbol(game, p) << RESET;
			} else {
				out << cell_symbol(game, p);
			}
		}
		out << "\n";
	}

	out << "P player  E enemy  F factory  . floor  # wall\n";
	print_mode_legend(out);
	out << "Player ";
	if (auto pos = field.find_robot(player)) {
		print_position(out, *pos);
	}
	out << "  HP " << player.get_hp() << "/" << player.get_max_hp()
		<< "  Energy " << player.get_energy() << "/" << player.get_max_energy()
		<< "  Rank " << player.get_rank() << "/" << player.get_max_rank()
		<< "  XP " << player.get_xp() << "/" << player.get_xp_to_next_rank()
		<< "  Damage " << player.get_damage();
	print_statuses(out, player);
	out << "\n";
	print_player_abilities(out, player);

	for (const Robot* enemy : game.get_enemies()) {
		out << "Enemy ";
		if (auto pos = field.find_robot(*enemy)) {
			print_position(out, *pos);
		}
		out << "  HP " << enemy->get_hp() << "/" << enemy->get_max_hp()
			<< "  Rank " << enemy->get_rank();
		if (const IAbility* ability = enemy->get_ability(0)) {
			out << "  " << DisplayNames::ability_name(ability->type());
		}
		print_statuses(out, *enemy);
		out << "\n";
	}

	for (const Factory& factory : game.get_factories()) {
		out << "Factory ";
		print_position(out, factory.get_position());
		int turns = factory.get_turns_until_spawn();
		if (turns > 0) {
			out << "  next enemy in " << turns << " turn(s)\n";
		} else {
			out << "  ready, waiting for a free cell\n";
		}
	}
}
