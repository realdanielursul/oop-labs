#pragma once

#include "session.h"

enum class Mode { Fixed, Random, Endless };

class Playthrough {
public:
	Playthrough(Mode mode, AbilityType ability, unsigned seed, std::string maps);
	Result execute(const Command& command);
	const Level& level() const { return game->level(); }
	int level_number() const { return game->level_number(); }

private:
	friend class SaveManager;
	Mode mode;
	AbilityType starting;
	unsigned seed;
	std::string maps;
	std::unique_ptr<Session> game;
	std::vector<Command> history;
};
