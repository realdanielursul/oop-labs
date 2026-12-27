#include "playthrough.h"

#include "fixed_levels.h"
#include "game.h"
#include "random_levels.h"

#include <stdexcept>

Playthrough::Playthrough(Mode type, AbilityType ability, unsigned initial_seed, std::string layouts)
	: mode(type), starting(ability), seed(initial_seed), maps(std::move(layouts)) {
	switch (mode) {
		case Mode::Fixed:
			game = std::make_unique<Game<FixedLevels>>(FixedLevels(maps), starting, seed);
			break;
		case Mode::Random:
			game = std::make_unique<Game<RandomLevels<3>>>(RandomLevels<3>{}, starting, seed);
			break;
		case Mode::Endless:
			game = std::make_unique<Game<EndlessLevels>>(EndlessLevels{}, starting, seed);
			break;
		default: throw std::invalid_argument("Unknown game mode");
	}
}

Result Playthrough::execute(const Command& command) {
	auto result = game->execute(command);
	// Overload consumes a status even though the ability does not fire.
	if (result == Result{true} || result == Result{MoveResult::Moved} ||
		result == Result{MoveResult::Interacted} || result == Result{AbilityResult::Success} ||
		result == Result{AbilityResult::Overloaded}) {
		history.push_back(command);
	}
	return result;
}
