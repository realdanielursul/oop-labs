#ifndef SLOW_STATUS_H
#define SLOW_STATUS_H

#include "status_base.h"

class SlowStatus : public StatusBase {
public:
	explicit SlowStatus(int turns = 1);

	StatusType type() const override;
	std::unique_ptr<IStatus> clone() const override;
	void merge(const IStatus& other) override;
	void on_step_end() override { fresh = true; }
	void on_turn_end(Robot& owner) override;
	bool blocks_movement() const override;
	bool is_expired() const override;
	int magnitude() const override;

private:
	int turns;
	bool fresh = false;
};

#endif
