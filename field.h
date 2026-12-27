#ifndef FIELD_H
#define FIELD_H

#include "cell.h"
#include "position.h"
#include "status.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

class Robot;

class Field {
public:
	static constexpr int MIN_SIZE = 5;
	static constexpr int MAX_SIZE = 30;

	Field(int width, int height);

	int get_width() const;
	int get_height() const;

	bool is_inside(Position p) const;
	bool is_passable(Position p) const;
	bool is_empty(Position p) const;
	bool can_enter(Position p) const;

	bool set_passable(Position p, bool passable);

	bool place_robot(Position p, Robot& robot);
	void remove_robot(Position p);

	Robot* get_robot(Position p);
	const Robot* get_robot(Position p) const;
	std::optional<Position> find_robot(const Robot& robot) const;

	bool move_robot(Position from, Position to);

	bool add_cell_status(Position p, std::unique_ptr<IStatus> status);
	std::size_t cell_status_count(Position p) const;
	std::vector<std::unique_ptr<IStatus>> clone_cell_statuses(Position p) const;
	void remove_cell_status(Position p, std::size_t index);

	const Cell& get_cell(Position p) const;

private:
	static int validated_size(int size);
	std::size_t index(Position p) const;

	int width;
	int height;
	std::vector<Cell> cells;
};

#endif
