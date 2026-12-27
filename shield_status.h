#ifndef SHIELD_STATUS_H
#define SHIELD_STATUS_H

#include "status_base.h"

class ShieldStatus : public StatusBase {
public:
	explicit ShieldStatus(int amount);

	StatusType type() const override;
	std::unique_ptr<IStatus> clone() const override;
	void merge(const IStatus& other) override;
	int absorb_damage(int damage) override;
	bool is_expired() const override;
	int magnitude() const override;

private:
	int amount;
	bool broken = false;
};

#endif
