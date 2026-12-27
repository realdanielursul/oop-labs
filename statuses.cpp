#include "statuses.h"

#include "robot.h"

#include <stdexcept>

SlowStatus::SlowStatus(int turns) : turns(turns) {
	if (turns < 1) {
		throw std::invalid_argument("SlowStatus: turns must be at least 1");
	}
}

StatusType SlowStatus::type() const { return StatusType::Slow; }

std::unique_ptr<IStatus> SlowStatus::clone() const {
	return std::make_unique<SlowStatus>(*this);
}

void SlowStatus::merge(const IStatus& other) {
	if (auto* o = dynamic_cast<const SlowStatus*>(&other)) {
		turns += o->turns;
	}
}

void SlowStatus::on_turn_end(Robot&) {
	if (fresh) {
		fresh = false;
		return;
	}
	if (turns > 0) {
		--turns;
	}
}

bool SlowStatus::blocks_movement() const { return turns > 0; }
bool SlowStatus::is_expired() const { return turns <= 0; }
int SlowStatus::magnitude() const { return turns; }

StatusType OverloadStatus::type() const { return StatusType::Overload; }

std::unique_ptr<IStatus> OverloadStatus::clone() const {
	return std::make_unique<OverloadStatus>(*this);
}

void OverloadStatus::merge(const IStatus&) {
}

void OverloadStatus::on_ability_attempt() { consumed = true; }
bool OverloadStatus::blocks_ability() const { return !consumed; }
bool OverloadStatus::is_expired() const { return consumed; }
int OverloadStatus::magnitude() const { return consumed ? 0 : 1; }

BurnStatus::BurnStatus(int turns, int damage_per_turn)
	: turns(turns), damage_per_turn(damage_per_turn) {
	if (turns < 1 || damage_per_turn < 1) {
		throw std::invalid_argument("BurnStatus: turns and damage must be positive");
	}
}

StatusType BurnStatus::type() const { return StatusType::Burn; }

std::unique_ptr<IStatus> BurnStatus::clone() const {
	return std::make_unique<BurnStatus>(*this);
}

void BurnStatus::merge(const IStatus& other) {
	if (auto* o = dynamic_cast<const BurnStatus*>(&other)) {
		turns += o->turns;
	}
}

void BurnStatus::on_turn_end(Robot& owner) {
	if (turns > 0) {
		owner.take_damage(damage_per_turn);
		--turns;
	}
}

bool BurnStatus::is_expired() const { return turns <= 0; }
int BurnStatus::magnitude() const { return turns; }

ShieldStatus::ShieldStatus(int amount) : amount(amount) {
	if (amount < 1) {
		throw std::invalid_argument("ShieldStatus: amount must be positive");
	}
}

StatusType ShieldStatus::type() const { return StatusType::Shield; }

std::unique_ptr<IStatus> ShieldStatus::clone() const {
	return std::make_unique<ShieldStatus>(*this);
}

void ShieldStatus::merge(const IStatus& other) {
	if (auto* o = dynamic_cast<const ShieldStatus*>(&other)) {
		amount += o->amount;
	}
}

int ShieldStatus::absorb_damage(int damage) {
	if (broken) {
		return damage;
	}
	if (damage > amount) {
		broken = true;
		return damage - amount;
	}
	return 0;
}

bool ShieldStatus::is_expired() const { return broken; }
int ShieldStatus::magnitude() const { return amount; }
