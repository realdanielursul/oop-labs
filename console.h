#pragma once

#include "controls.h"
#include "save_manager.h"

class Console {
public:
	int run();

private:
	const char* describe(MoveResult result);
	const char* describe(AbilityResult result);
	void print_help() const;
	void print_upgrades(const Level& level) const;
	std::optional<int> read_choice(int min, int max);
	std::optional<AbilityType> choose_starting_ability();
	std::optional<Playthrough> new_game();
	void play(Playthrough& run, Visualizer& view);
	void dispatch(const Command& command, Playthrough& run, Visualizer& view);

	Controls controls;
	SaveManager saves;
};
