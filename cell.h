#ifndef CELL_H
#define CELL_H

#include "status.h"

#include <cstddef>
#include <memory>
#include <vector>

class Robot;

class Cell {
public:
	static constexpr std::size_t MAX_STATUSES = 2;

	Cell() = default;

	bool set_passable(bool value);

	bool place_robot(Robot* robot);
	void remove_robot();

	bool is_passable() const;
	bool is_empty() const;
	bool can_enter() const;

	Robot* get_robot();
	const Robot* get_robot() const;

	bool add_status(std::unique_ptr<IStatus> status);
	std::size_t status_count() const;
	std::vector<const IStatus*> get_statuses() const;

	std::vector<std::unique_ptr<IStatus>> clone_statuses() const;

	void remove_status(std::size_t index);

private:
	bool passable = true;
	Robot* robot = nullptr;
	std::vector<std::unique_ptr<IStatus>> statuses;
};

#endif
