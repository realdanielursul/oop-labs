#ifndef VISUALIZER_H
#define VISUALIZER_H

#include "position.h"

#include <ostream>

class Level;
class Robot;

enum class ViewMode {
	Standard,
	Enemies,
	Walls,
	StatusCells
};

class Visualizer {
public:
	void render(const Level& game) const;
	void render(const Level& game, std::ostream& out) const;

	ViewMode get_mode() const;
	void set_mode(ViewMode new_mode);
	void next_mode();

	static const char* mode_name(ViewMode mode);

private:
	void print_position(std::ostream& out, Position p) const;
	void print_statuses(std::ostream& out, const Robot& robot) const;
	void print_player_abilities(std::ostream& out, const Robot& player) const;
	static char cell_symbol(const Level& game, Position p);
	const char* cell_color(const Level& game, Position p) const;
	void print_mode_legend(std::ostream& out) const;

	ViewMode mode = ViewMode::Standard;
};

#endif
