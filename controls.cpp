#include "controls.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
struct Binding {
	const char* name;
	char key;
	Action action;
};

constexpr Binding commands[] = {
	{"up", 'w', Action::Up}, {"down", 's', Action::Down},
	{"left", 'a', Action::Left}, {"right", 'd', Action::Right},
	{"wait", '.', Action::Wait}, {"use", 'u', Action::Use},
	{"upgrade", 'r', Action::Upgrade}, {"view", 'm', Action::View},
	{"save", 'k', Action::Save}, {"load", 'l', Action::Load},
	{"menu", 'q', Action::Menu}, {"help", 'h', Action::Help}
};
}

std::map<char, Action> Controls::defaults() {
	std::map<char, Action> result;
	for (const auto& entry : commands) {
		result.emplace(entry.key, entry.action);
	}
	return result;
}

Controls::Controls() : bindings(defaults()) {}

bool Controls::configure(std::istream& input) {
	bindings = defaults();
	std::map<char, Action> candidate;
	std::set<Action> assigned;
	std::string line;
	while (std::getline(input, line)) {
		std::istringstream row(line);
		std::string name, button, extra;
		if (!(row >> name)) {
			continue;
		}
		if (!(row >> button) || row >> extra || button.size() != 1 ||
			!std::isgraph(static_cast<unsigned char>(button[0]))) {
			return false;
		}
		auto entry = std::find_if(std::begin(commands), std::end(commands),
								  [&](const Binding& item) { return name == item.name; });
		if (entry == std::end(commands) || !assigned.insert(entry->action).second ||
			!candidate.emplace(button[0], entry->action).second) {
			return false;
		}
	}
	if (input.bad() || candidate.size() != bindings.size()) {
		return false;
	}
	bindings = std::move(candidate);
	return true;
}

char Controls::key(Action action) const {
	for (const auto& item : bindings) {
		if (item.second == action) {
			return item.first;
		}
	}
	throw std::logic_error("Missing key binding");
}

std::optional<Command> Controls::parse(const std::string& line) const {
	std::istringstream input(line);
	char button;
	if (!(input >> button) || !bindings.count(button)) {
		return std::nullopt;
	}
	Command cmd{bindings.at(button)};
	if (cmd.action == Action::Use || cmd.action == Action::Upgrade ||
		(cmd.action == Action::View && !(input >> std::ws).eof())) {
		if (!(input >> cmd.number) || cmd.number < 1 || cmd.number > 4) {
			return std::nullopt;
		}
	}
	if (cmd.action == Action::Use && !(input >> std::ws).eof()) {
		Position pos;
		if (!(input >> pos.x >> pos.y)) {
			return std::nullopt;
		}
		cmd.target = pos;
	}
	if (!(input >> std::ws).eof()) {
		return std::nullopt;
	}
	return cmd;
}
