#include "cell.h"

#include <stdexcept>

bool Cell::set_passable(bool value) {
	if (!value && robot != nullptr) {
		return false;
	}
	passable = value;
	if (!passable) {
		statuses.clear();
	}
	return true;
}

bool Cell::place_robot(Robot* new_robot) {
	if (new_robot == nullptr || !can_enter()) {
		return false;
	}
	robot = new_robot;
	return true;
}

void Cell::remove_robot() {
	robot = nullptr;
}

bool Cell::is_passable() const {
	return passable;
}

bool Cell::is_empty() const {
	return robot == nullptr;
}

bool Cell::can_enter() const {
	return passable && robot == nullptr;
}

Robot* Cell::get_robot() {
	return robot;
}

const Robot* Cell::get_robot() const {
	return robot;
}

bool Cell::add_status(std::unique_ptr<IStatus> status) {
	if (!status || !passable || statuses.size() >= MAX_STATUSES) {
		return false;
	}
	statuses.push_back(std::move(status));
	return true;
}

std::size_t Cell::status_count() const {
	return statuses.size();
}

std::vector<const IStatus*> Cell::get_statuses() const {
	std::vector<const IStatus*> result;
	for (const auto& status : statuses) {
		result.push_back(status.get());
	}
	return result;
}

std::vector<std::unique_ptr<IStatus>> Cell::clone_statuses() const {
	std::vector<std::unique_ptr<IStatus>> result;
	for (const auto& status : statuses) {
		result.push_back(status->clone());
	}
	return result;
}

void Cell::remove_status(std::size_t index) {
	if (index >= statuses.size()) {
		throw std::out_of_range("Cell: status index out of range");
	}
	statuses.erase(statuses.begin() + static_cast<std::ptrdiff_t>(index));
}
