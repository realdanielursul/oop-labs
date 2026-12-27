#ifndef CONSOLE_H
#define CONSOLE_H

#include "game.h"
#include "visualizer.h"

#include <sstream>
#include <string>

class Console {
public:
	int run();

private:
	std::optional<Direction> parse_direction(const std::string& command);
	const char* describe(MoveResult result);
	const char* describe(AbilityResult result);
	void print_help();
	std::optional<int> read_choice(int min, int max);
	std::optional<AbilityType> choose_starting_ability();
	bool choose_upgrades(Game& game);
	void handle_ability_command(Game& game, std::istringstream& in);
	void handle_view_command(Visualizer& view, std::istringstream& in);
};

#endif
