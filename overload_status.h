#ifndef OVERLOAD_STATUS_H
#define OVERLOAD_STATUS_H

#include "status_base.h"

class OverloadStatus : public StatusBase {
public:
	StatusType type() const override;
	std::unique_ptr<IStatus> clone() const override;
	void merge(const IStatus& other) override;
	void on_ability_attempt() override;
	bool blocks_ability() const override;
	bool is_expired() const override;
	int magnitude() const override;

private:
	bool consumed = false;
};

#endif
