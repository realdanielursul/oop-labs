#pragma once

#include "abilities.h"
#include "session.h"

template<class LevelSource>
class Game final : public Session {
public:
	Game(LevelSource source, AbilityType ability, unsigned seed);
	const Level& level() const override { return *current; }
	int level_number() const override { return number; }
	Result execute(const Command& command) override;

private:
	Result act(const Command& command);

	LevelSource levels;
	std::mt19937 seeds;
	int number = 1;
	std::unique_ptr<Level> current;
};

template<class LevelSource>
Game<LevelSource>::Game(LevelSource source, AbilityType ability, unsigned seed)
	: levels(std::move(source)), seeds(seed) {
	auto player = std::make_unique<Robot>(Team::Player, 100, 100, 15);
	player->add_ability(Abilities::create(ability));
	current = levels.create(number, seeds(), std::move(player));
}

template<class LevelSource>
Result Game<LevelSource>::execute(const Command& command) {
	if (current->is_over()) {
		return false;
	}
	Result result = act(command);
	if (current->is_won() && levels.has_level(number + 1)) {
		++number;
		current = levels.create(number, seeds(), current->take_player());
	}
	return result;
}

template<class LevelSource>
Result Game<LevelSource>::act(const Command& command) {
	if (current->awaiting_upgrade()) {
		auto options = current->get_upgrade_options();
		if (command.action != Action::Upgrade || command.number < 1 ||
			static_cast<std::size_t>(command.number) > options.size()) {
			return false;
		}
		return current->apply_upgrade(options[command.number - 1]);
	}
	switch (command.action) {
		case Action::Up: return current->player_move(Direction::Up);
		case Action::Down: return current->player_move(Direction::Down);
		case Action::Left: return current->player_move(Direction::Left);
		case Action::Right: return current->player_move(Direction::Right);
		case Action::Wait:
			current->player_wait();
			return true;
		case Action::Use: {
			if (command.number < 1 || command.number > 4) {
				return AbilityResult::NoSuchAbility;
			}
			const auto* ability = current->get_player().get_ability(command.number - 1);
			if (ability && ability->target_kind() == TargetKind::None && command.target) {
				return AbilityResult::InvalidTarget;
			}
			return current->player_use_ability(command.number - 1, command.target);
		}
		default: return false;
	}
}
