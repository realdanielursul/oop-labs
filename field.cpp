#include "field.h"

#include <stdexcept>
#include <string>

Field::Field(int width, int height)
	: width(validated_size(width)),
	  height(validated_size(height)),
	  cells(static_cast<std::size_t>(this->width) * this->height) {}

int Field::validated_size(int size) {
	if (size < MIN_SIZE || size > MAX_SIZE) {
		throw std::invalid_argument(
			"Field: size must be in [" + std::to_string(MIN_SIZE) + ", " +
			std::to_string(MAX_SIZE) + "], got " + std::to_string(size));
	}
	return size;
}

std::size_t Field::index(Position p) const {
	return static_cast<std::size_t>(p.y) * width + p.x;
}

int Field::get_width() const {
	return width;
}

int Field::get_height() const {
	return height;
}

bool Field::is_inside(Position p) const {
	return p.x >= 0 && p.x < width && p.y >= 0 && p.y < height;
}

bool Field::is_passable(Position p) const {
	return is_inside(p) && cells[index(p)].is_passable();
}

bool Field::is_empty(Position p) const {
	return is_inside(p) && cells[index(p)].is_empty();
}

bool Field::can_enter(Position p) const {
	return is_inside(p) && cells[index(p)].can_enter();
}

bool Field::set_passable(Position p, bool passable) {
	if (!is_inside(p)) {
		return false;
	}
	return cells[index(p)].set_passable(passable);
}

bool Field::place_robot(Position p, Robot& robot) {
	if (!is_inside(p)) {
		return false;
	}
	return cells[index(p)].place_robot(&robot);
}

void Field::remove_robot(Position p) {
	if (is_inside(p)) {
		cells[index(p)].remove_robot();
	}
}

Robot* Field::get_robot(Position p) {
	return is_inside(p) ? cells[index(p)].get_robot() : nullptr;
}

const Robot* Field::get_robot(Position p) const {
	return is_inside(p) ? cells[index(p)].get_robot() : nullptr;
}

std::optional<Position> Field::find_robot(const Robot& robot) const {
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			Position p{x, y};
			if (cells[index(p)].get_robot() == &robot) {
				return p;
			}
		}
	}
	return std::nullopt;
}

bool Field::move_robot(Position from, Position to) {
	if (!is_inside(from) || !can_enter(to)) {
		return false;
	}

	Robot* robot = cells[index(from)].get_robot();
	if (robot == nullptr) {
		return false;
	}

	cells[index(from)].remove_robot();
	cells[index(to)].place_robot(robot);
	return true;
}

bool Field::add_cell_status(Position p, std::unique_ptr<IStatus> status) {
	if (!is_inside(p)) {
		return false;
	}
	return cells[index(p)].add_status(std::move(status));
}

std::size_t Field::cell_status_count(Position p) const {
	return is_inside(p) ? cells[index(p)].status_count() : 0;
}

std::vector<std::unique_ptr<IStatus>> Field::clone_cell_statuses(Position p) const {
	if (!is_inside(p)) {
		return {};
	}
	return cells[index(p)].clone_statuses();
}

void Field::remove_cell_status(Position p, std::size_t index_in_cell) {
	if (!is_inside(p)) {
		throw std::out_of_range("Field: position outside the field");
	}
	cells[index(p)].remove_status(index_in_cell);
}

const Cell& Field::get_cell(Position p) const {
	if (!is_inside(p)) {
		throw std::out_of_range("Field: position outside the field");
	}
	return cells[index(p)];
}
