#include "fixed_levels.h"
#include "level_generator.h"

#include <sstream>
#include <stdexcept>

FixedLevels::FixedLevels(const std::string& text) {
	std::istringstream input(text);
	Map rows;
	std::string line;
	while (std::getline(input, line)) {
		if (!line.empty() && line.back() == '\r') {
			line.pop_back();
		}
		if (!line.empty()) {
			rows.push_back(line);
		} else if (!rows.empty()) {
			add_map(rows);
			rows.clear();
		}
	}
	if (!rows.empty()) {
		add_map(rows);
	}
	if (maps.empty()) {
		throw std::invalid_argument("No levels in levels.txt");
	}
}

void FixedLevels::add_map(const Map& rows) {
	if (rows.size() > Field::MAX_SIZE || rows.front().size() > Field::MAX_SIZE) {
		throw std::invalid_argument("Map too large");
	}
	Field field(rows.front().size(), rows.size());
	int players = 0;
	int enemies = 0;
	for (int y = 0; y < field.get_height(); ++y) {
		const auto& row = rows[y];
		if (row.size() != rows.front().size() || row.find_first_not_of(".#PHTsob+") != std::string::npos) {
			throw std::invalid_argument("Invalid row in levels.txt");
		}
		for (int x = 0; x < field.get_width(); ++x) {
			players += row[x] == 'P';
			enemies += row[x] == 'H' || row[x] == 'T';
			if (row[x] == '#') {
				field.set_passable({x, y}, false);
			}
		}
	}
	if (players != 1 || !enemies || !LevelGenerator::is_connected(field)) {
		throw std::invalid_argument("Map needs one player, enemies and connected paths");
	}
	maps.push_back(rows);
}

bool FixedLevels::has_level(int number) const {
	return number > 0 && static_cast<std::size_t>(number) <= maps.size();
}

std::unique_ptr<Level> FixedLevels::create(int number, unsigned seed, std::unique_ptr<Robot> player) const {
	return std::make_unique<Level>(std::move(player), seed, maps.at(number - 1));
}
