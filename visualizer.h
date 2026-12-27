#ifndef VISUALIZER_H
#define VISUALIZER_H

#include "position.h"

#include <ostream>

class Game;
class Robot;

enum class ViewMode {
	Standard,
	Enemies,
	Walls,
	StatusCells
};

class Visualizer {
public:
	void render(const Game& game) const;
	void render(const Game& game, std::ostream& out) const;

	ViewMode get_mode() const;
	void set_mode(ViewMode new_mode);
	void next_mode();

	static const char* mode_name(ViewMode mode);

private:
	void print_position(std::ostream& out, Position p) const;
	void print_statuses(std::ostream& out, const Robot& robot) const;
	void print_player_abilities(std::ostream& out, const Robot& player) const;
	static char cell_symbol(const Game& game, Position p);
	const char* cell_color(const Game& game, Position p) const;
	void print_mode_legend(std::ostream& out) const;

	ViewMode mode = ViewMode::Standard;
};

#endif
