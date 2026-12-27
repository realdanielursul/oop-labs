#ifndef BURN_STATUS_H
#define BURN_STATUS_H

#include "status_base.h"

class BurnStatus : public StatusBase {
public:
	explicit BurnStatus(int turns, int damage_per_turn = 5);

	StatusType type() const override;
	std::unique_ptr<IStatus> clone() const override;
	void merge(const IStatus& other) override;
	void on_turn_end(Robot& owner) override;
	bool is_expired() const override;
	int magnitude() const override;

private:
	int turns;
	int damage_per_turn;
};

#endif
