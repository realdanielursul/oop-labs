#ifndef FACTORY_H
#define FACTORY_H

#include "enemy_stats.h"
#include "position.h"

#include <memory>
#include <random>
#include <vector>

class Field;
class Robot;

class Factory {
public:
	static constexpr int SIZE = 2;

	Factory(Position top_left, int spawn_interval, EnemyStats stats);

	std::unique_ptr<Robot> try_spawn(Field& field, std::mt19937& rng);

	Position get_position() const;
	bool occupies(Position p) const;
	int get_spawn_interval() const;
	int get_turns_until_spawn() const;

private:
	std::vector<Position> free_neighbours(const Field& field) const;

	Position top_left;
	int spawn_interval;
	EnemyStats stats;
	int turns_since_spawn = 0;
};

#endif
