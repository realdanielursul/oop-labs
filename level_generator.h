#ifndef LEVEL_GENERATOR_H
#define LEVEL_GENERATOR_H

#include "position.h"
#include "status.h"

#include <optional>
#include <random>

class Field;

class LevelGenerator {
public:
	explicit LevelGenerator(double wall_ratio = 0.15, double status_cell_ratio = 0.2);

	void place_walls(Field& field, std::mt19937& rng) const;

	std::optional<Position> place_factory(Field& field,
										  std::mt19937& rng,
										  std::optional<Position> avoid = std::nullopt,
										  int min_distance = 0) const;

	void place_cell_statuses(Field& field, std::mt19937& rng) const;

	std::optional<Position> random_free_cell(const Field& field,
											 std::mt19937& rng,
											 std::optional<Position> avoid = std::nullopt,
											 int min_distance = 0) const;

	static bool is_connected(const Field& field);

private:
	std::unique_ptr<IStatus> make_cell_status(StatusType type) const;

	double wall_ratio;
	double status_cell_ratio;
};

#endif
