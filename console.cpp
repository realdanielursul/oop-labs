#include "console.h"
#include "abilities.h"
#include <iterator>
#include "display_names.h"
#include "game.h"
#include "visualizer.h"

#include <cstddef>
#include <exception>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

std::optional<Direction> Console::parse_direction(const std::string& command) {
	if (command == "w") return Direction::Up;
	if (command == "s") return Direction::Down;
	if (command == "a") return Direction::Left;
	if (command == "d") return Direction::Right;
	return std::nullopt;
}

const char* Console::describe(MoveResult result) {
	switch (result) {
		case MoveResult::Moved:           return "Moved";
		case MoveResult::Interacted:      return "Interacted";
		case MoveResult::OutOfBounds:     return "Cannot leave the field";
		case MoveResult::Blocked:         return "That cell is a wall";
		case MoveResult::NotEnoughEnergy: return "Not enough energy, try waiting";
		case MoveResult::Slowed:          return "Robot is slowed and cannot move this turn";
		case MoveResult::NotOnField:      return "Robot is not on the field";
		case MoveResult::Dead:            return "Robot is destroyed";
	}
	return "Unknown result";
}

const char* Console::describe(AbilityResult result) {
	switch (result) {
		case AbilityResult::Success:         return "Ability used";
		case AbilityResult::NoSuchAbility:   return "No ability with that number";
		case AbilityResult::UserDead:        return "Robot is destroyed";
		case AbilityResult::NotOnField:      return "Robot is not on the field";
		case AbilityResult::NeedTarget:      return "This ability needs a target: u <n> <x> <y>";
		case AbilityResult::OutOfRange:      return "Target is out of range";
		case AbilityResult::InvalidTarget:   return "Invalid target";
		case AbilityResult::NotEnoughEnergy: return "Not enough energy";
		case AbilityResult::Slowed:         return "Slowed: cannot teleport this turn";
		case AbilityResult::Overloaded:      return "Overloaded! Ability failed, overload removed";
	}
	return "Unknown result";
}

void Console::print_help() {
	std::cout << "w/a/s/d      - move (ends turn)\n"
			  << ".            - wait (ends turn)\n"
			  << "u <n>        - use ability n (does not end turn)\n"
			  << "u <n> <x> <y> - use ability n on cell (x, y)\n"
			  << "m            - next view mode, m <1-4> - pick mode\n"
			  << "               (1 standard, 2 enemies, 3 walls, 4 status cells)\n"
			  << "h            - help, q - quit\n";
}

std::optional<int> Console::read_choice(int min, int max) {
	std::string line;
	while (std::getline(std::cin, line)) {
		std::istringstream in(line);
		int value = 0;
		if (in >> value && (in >> std::ws).eof() && value >= min && value <= max) {
			return value;
		}
		std::cout << "Enter a number from " << min << " to " << max << ": ";
	}
	return std::nullopt;
}

std::optional<AbilityType> Console::choose_starting_ability() {
	std::cout << "Choose your starting ability:\n";
	for (std::size_t i = 0; i < std::size(Abilities::types); ++i) {
		std::cout << "  " << (i + 1) << ") " << DisplayNames::ability_name(Abilities::types[i]) << "\n";
	}
	std::cout << "> ";
	auto choice = read_choice(1, static_cast<int>(std::size(Abilities::types)));
	if (!choice) {
		return std::nullopt;
	}
	return Abilities::types[*choice - 1];
}

bool Console::choose_upgrades(Game& game) {
	while (game.awaiting_upgrade()) {
		const std::vector<UpgradeOption> options = game.get_upgrade_options();
		std::cout << "Rank up! Choose an upgrade:\n";
		for (std::size_t i = 0; i < options.size(); ++i) {
			std::cout << "  " << (i + 1) << ") ";
			if (options[i].kind == UpgradeOption::Kind::NewAbility) {
				std::cout << "New ability: " << DisplayNames::ability_name(options[i].ability);
			} else {
				std::cout << "Improve " << DisplayNames::ability_name(options[i].ability)
						  << " (" << DisplayNames::improvement_name(options[i].ability) << ")";
			}
			std::cout << "\n";
		}
		std::cout << "> ";
		auto choice = read_choice(1, static_cast<int>(options.size()));
		if (!choice) {
			return false;
		}
		game.apply_upgrade(options[*choice - 1]);
	}
	return true;
}

void Console::handle_ability_command(Game& game, std::istringstream& in) {
	int number = 0;
	if (!(in >> number) || number < 1) {
		std::cout << "Usage: u <n> or u <n> <x> <y>\n";
		return;
	}

	std::optional<Position> target;
	int x = 0;
	int y = 0;
	if (!(in >> std::ws).eof()) {
		if (!(in >> x >> y) || !(in >> std::ws).eof()) {
			std::cout << "Usage: u <n> or u <n> <x> <y>\n";
			return;
		}
		target = Position{x, y};
	}

	AbilityResult result = game.player_use_ability(static_cast<std::size_t>(number - 1), target);
	std::cout << describe(result) << "\n";
}

void Console::handle_view_command(Visualizer& view, std::istringstream& in) {
	constexpr ViewMode MODES[] = {
		ViewMode::Standard, ViewMode::Enemies, ViewMode::Walls, ViewMode::StatusCells};

	int number = 0;
	if (!(in >> std::ws).eof()) {
		if (!(in >> number) || !(in >> std::ws).eof() || number < 1 || number > static_cast<int>(std::size(MODES))) {
			std::cout << "View mode must be 1-4\n";
			return;
		}
		view.set_mode(MODES[number - 1]);
	} else {
		view.next_mode();
	}
}

int Console::run() {
	try {
		auto starting = choose_starting_ability();
		if (!starting) {
			return 0;
		}

		Game game(10, 10, *starting);
		Visualizer view;
		print_help();

		while (!game.is_over()) {
			view.render(game);
			std::cout << "> ";

			std::string line;
			if (!std::getline(std::cin, line)) {
				break;
			}
			std::istringstream in(line);
			std::string command;
			if (!(in >> command)) {
				continue;
			}

			if (command == "q") {
				break;
			} else if (command == "h") {
				print_help();
			} else if (command == ".") {
				game.player_wait();
			} else if (command == "u") {
				handle_ability_command(game, in);
			} else if (command == "m") {
				handle_view_command(view, in);
				continue;
			} else if (auto dir = parse_direction(command)) {
				MoveResult result = game.player_move(*dir);
				if (result != MoveResult::Moved && result != MoveResult::Interacted) {
					std::cout << describe(result) << "\n";
				}
			} else {
				std::cout << "Unknown command, h for help\n";
			}

			if (!game.is_over() && !choose_upgrades(game)) {
				break;
			}
		}

		view.render(game);

		if (game.is_won()) {
			std::cout << "All enemies destroyed. Level complete.\n";
		} else if (!game.get_player().is_alive()) {
			std::cout << "Player robot destroyed.\n";
		}
	} catch (const std::exception& e) {
		std::cerr << "Error: " << e.what() << "\n";
		return 1;
	}
	return 0;
}
