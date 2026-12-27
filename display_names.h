#ifndef DISPLAY_NAMES_H
#define DISPLAY_NAMES_H

#include "ability.h"
#include "status.h"

class DisplayNames {
public:
	static const char* ability_name(AbilityType type) {
		switch (type) {
			case AbilityType::AreaStrike:   return "Area strike";
			case AbilityType::RangedStrike: return "Ranged strike";
			case AbilityType::Heal:         return "Heal";
			case AbilityType::Teleport:     return "Teleport";
		}
		return "?";
	}

	static const char* improvement_name(AbilityType type) {
		switch (type) {
			case AbilityType::AreaStrike:   return "radius +1";
			case AbilityType::RangedStrike: return "damage +6";
			case AbilityType::Heal:         return "healing +10";
			case AbilityType::Teleport:     return "energy cost -5";
		}
		return "?";
	}

	static const char* status_name(StatusType type) {
		switch (type) {
			case StatusType::Slow:     return "Slow";
			case StatusType::Overload: return "Overload";
			case StatusType::Burn:     return "Burn";
			case StatusType::Shield:   return "Shield";
		}
		return "?";
	}
};

#endif
