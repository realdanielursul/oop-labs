#ifndef STATUS_BASE_H
#define STATUS_BASE_H

#include "status.h"

class StatusBase : public IStatus {
public:
	void on_step_end() override {}
	void on_turn_end(Robot&) override {}
	int absorb_damage(int damage) override { return damage; }
	void on_ability_attempt() override {}
	bool blocks_movement() const override { return false; }
	bool blocks_ability() const override { return false; }
};

#endif
