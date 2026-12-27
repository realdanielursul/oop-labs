#pragma once

#include "command.h"
#include <istream>
#include <map>
#include <string>

class Controls {
public:
	Controls();
	bool configure(std::istream& input);
	std::optional<Command> parse(const std::string& line) const;
	char key(Action action) const;

private:
	static std::map<char, Action> defaults();
	std::map<char, Action> bindings;
};
