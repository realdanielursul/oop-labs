#pragma once

#include "level.h"

class FixedLevels {
public:
	explicit FixedLevels(const std::string& text);
	bool has_level(int number) const;
	std::unique_ptr<Level> create(int number, unsigned seed, std::unique_ptr<Robot> player) const;

private:
	using Map = std::vector<std::string>;
	void add_map(const Map& rows);
	std::vector<Map> maps;
};
