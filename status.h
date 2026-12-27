#ifndef STATUS_H
#define STATUS_H

#include <memory>

class Robot;

enum class StatusType { Slow, Overload, Burn, Shield };

class IStatus {
public:
	virtual ~IStatus() = 0;

	virtual StatusType type() const = 0;
	virtual std::unique_ptr<IStatus> clone() const = 0;

	virtual void merge(const IStatus& other) = 0;

	virtual void on_step_end() = 0;

	virtual void on_turn_end(Robot& owner) = 0;

	virtual int absorb_damage(int damage) = 0;

	virtual void on_ability_attempt() = 0;

	virtual bool blocks_movement() const = 0;
	virtual bool blocks_ability() const = 0;
	virtual bool is_expired() const = 0;

	virtual int magnitude() const = 0;
};

inline IStatus::~IStatus() {}

#endif
