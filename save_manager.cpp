#include "save_manager.h"

#include <cstdio>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

unsigned SaveManager::checksum(const std::string& data) {
	unsigned value = 2166136261u;
	for (unsigned char c : data) {
		value = (value ^ c) * 16777619u;
	}
	return value;
}

void SaveManager::save(const Playthrough& run, ViewMode view) const {
	if (run.level().is_over()) {
		throw std::logic_error("Game already over");
	}
	// The initial seed, fixed maps and accepted commands reproduce all random decisions.
	std::ostringstream out;
	out << static_cast<int>(run.mode) << ' ' << static_cast<int>(run.starting)
		<< ' ' << run.seed << ' ' << static_cast<int>(view) << '\n'
		<< std::quoted(run.maps) << '\n' << run.history.size() << '\n';
	for (const auto& cmd : run.history) {
		out << static_cast<int>(cmd.action) << ' ' << cmd.number << ' ' << cmd.target.has_value();
		if (cmd.target) {
			out << ' ' << cmd.target->x << ' ' << cmd.target->y;
		}
		out << '\n';
	}
	const auto data = out.str();
	std::ofstream file("save.tmp", std::ios::binary);
	file << "ROBOTS1 " << checksum(data) << '\n' << data;
	file.close();
	if (!file || std::rename("save.tmp", "save.txt") != 0) {
		throw std::runtime_error("Cannot write save.txt");
	}
}

Playthrough SaveManager::load(ViewMode& view) const {
	std::ifstream file("save.txt", std::ios::binary);
	if (!file) {
		throw std::runtime_error("Cannot open save.txt");
	}
	const std::runtime_error invalid("Invalid save.txt");
	std::string header;
	std::getline(file, header);
	std::string data{std::istreambuf_iterator<char>(file), {}};
	if (header != "ROBOTS1 " + std::to_string(checksum(data))) {
		throw invalid;
	}

	std::istringstream input(data);
	int mode, ability, display;
	unsigned seed;
	std::string maps;
	std::size_t count;
	if (!(input >> mode >> ability >> seed >> display >> std::quoted(maps) >> count) ||
		mode < 0 || mode > 2 || ability < 0 || ability > 3 || display < 0 || display > 3 ||
		(mode == 0) != !maps.empty() || count > data.size() / 6) {
		throw invalid;
	}

	Playthrough candidate(static_cast<Mode>(mode), static_cast<AbilityType>(ability), seed, maps);
	for (std::size_t i = 0; i < count; ++i) {
		int action, number;
		bool targeted;
		if (!(input >> action >> number >> targeted) || action < 0 ||
			action > static_cast<int>(Action::Upgrade)) {
			throw invalid;
		}
		Command cmd{static_cast<Action>(action), number};
		const bool numbered = cmd.action == Action::Use || cmd.action == Action::Upgrade;
		if (numbered ? (number < 1 || number > 4) : number != 0) {
			throw invalid;
		}
		if (targeted) {
			Position pos;
			if (cmd.action != Action::Use || !(input >> pos.x >> pos.y) ||
				!candidate.level().get_field().is_inside(pos)) {
				throw invalid;
			}
			cmd.target = pos;
		}
		candidate.execute(cmd);
		if (candidate.history.size() != i + 1 || candidate.level().is_over()) {
			throw invalid;
		}
	}
	if (!(input >> std::ws).eof()) {
		throw invalid;
	}
	view = static_cast<ViewMode>(display);
	return candidate;
}
