#include "console.h"

#include "abilities.h"
#include "display_names.h"

#include <exception>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <stdexcept>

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
		case AbilityResult::NeedTarget:      return "This ability needs target coordinates after the ability number";
		case AbilityResult::OutOfRange:      return "Target is out of range";
		case AbilityResult::InvalidTarget:   return "Invalid target";
		case AbilityResult::NotEnoughEnergy: return "Not enough energy";
		case AbilityResult::Slowed:         return "Slowed: cannot teleport this turn";
		case AbilityResult::Overloaded:      return "Overloaded! Ability failed, overload removed";
	}
	return "Unknown result";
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

void Console::print_help() const {
	std::cout << controls.key(Action::Up) << "/" << controls.key(Action::Left) << "/"
			  << controls.key(Action::Down) << "/" << controls.key(Action::Right)
			  << " move, " << controls.key(Action::Wait) << " wait\n"
			  << controls.key(Action::Use) << " <n> [x y] use ability, "
			  << controls.key(Action::Upgrade) << " <n> choose upgrade, "
			  << controls.key(Action::View) << " [1-4] view\n"
			  << controls.key(Action::Save) << " save, " << controls.key(Action::Load)
			  << " load, " << controls.key(Action::Menu) << " menu, "
			  << controls.key(Action::Help) << " help\n";
}

void Console::print_upgrades(const Level& level) const {
	std::cout << "Rank up! Choose an upgrade with " << controls.key(Action::Upgrade) << " <n>\n";
	int number = 1;
	for (const auto& option : level.get_upgrade_options()) {
		std::cout << number++ << ") ";
		if (option.kind == UpgradeOption::Kind::NewAbility) {
			std::cout << "New ability: " << DisplayNames::ability_name(option.ability);
		} else {
			std::cout << "Improve " << DisplayNames::ability_name(option.ability)
					  << " (" << DisplayNames::improvement_name(option.ability) << ")";
		}
		std::cout << "\n";
	}
}

std::optional<Playthrough> Console::new_game() {
	std::cout << "1) Fixed levels  2) Random (3 levels)  3) Endless  0) Back\n> ";
	auto choice = read_choice(0, 3);
	if (!choice || !*choice) {
		return std::nullopt;
	}
	auto mode = static_cast<Mode>(*choice - 1);
	std::string maps;
	if (mode == Mode::Fixed) {
		std::ifstream file("levels.txt");
		if (!file) {
			throw std::runtime_error("Cannot open levels.txt");
		}
		maps.assign(std::istreambuf_iterator<char>(file), {});
	}
	auto ability = choose_starting_ability();
	if (!ability) {
		return std::nullopt;
	}
	return Playthrough(mode, *ability, std::random_device{}(), std::move(maps));
}

void Console::dispatch(const Command& command, Playthrough& run, Visualizer& view) {
	switch (command.action) {
		case Action::Help:
			print_help();
			return;
		case Action::View:
			if (command.number) {
				view.set_mode(static_cast<ViewMode>(command.number - 1));
			} else {
				view.next_mode();
			}
			return;
		case Action::Save:
			saves.save(run, view.get_mode());
			std::cout << "Saved to save.txt\n";
			return;
		case Action::Load: {
			ViewMode mode;
			run = saves.load(mode);
			view.set_mode(mode);
			std::cout << "Game loaded\n";
			return;
		}
		default: break;
	}
	auto result = run.execute(command);
	if (auto move = std::get_if<MoveResult>(&result)) {
		std::cout << describe(*move) << "\n";
	} else if (auto use = std::get_if<AbilityResult>(&result)) {
		std::cout << describe(*use) << "\n";
	} else if (!std::get<bool>(result)) {
		std::cout << "Command unavailable. Check the upgrade options.\n";
	}
}

void Console::play(Playthrough& run, Visualizer& view) {
	print_help();
	while (std::cin) {
		std::cout << "Level " << run.level_number() << "\n";
		view.render(run.level());
		if (run.level().is_over()) {
			std::cout << (run.level().is_won() ? "You won!\n" : "Game over.\n");
			return;
		}
		if (run.level().awaiting_upgrade()) {
			print_upgrades(run.level());
		}
		std::cout << "> ";
		std::string line;
		if (!std::getline(std::cin, line)) {
			return;
		}
		auto command = controls.parse(line);
		if (!command) {
			std::cout << "Invalid command. Press " << controls.key(Action::Help) << " for help.\n";
		} else if (command->action == Action::Menu) {
			return;
		} else {
			try {
				dispatch(*command, run, view);
			} catch (const std::exception& error) {
				std::cout << error.what() << "\n";
			}
		}
	}
}

int Console::run() {
	std::ifstream file("controls.txt");
	if (!controls.configure(file)) {
		std::cout << "Missing or invalid controls.txt. Using default controls.\n";
	}
	while (std::cin) {
		std::cout << "\n1) New game  2) Load game  0) Exit\n> ";
		auto choice = read_choice(0, 2);
		if (!choice || !*choice) {
			break;
		}
		try {
			Visualizer view;
			if (*choice == 1) {
				if (auto run = new_game()) {
					play(*run, view);
				}
			} else {
				ViewMode mode;
				auto run = saves.load(mode);
				view.set_mode(mode);
				play(run, view);
			}
		} catch (const std::exception& error) {
			std::cout << error.what() << "\n";
		}
	}
	return 0;
}
