#include "game.h"

#include "fixed_levels.h"
#include "random_levels.h"

template class Game<FixedLevels>;
template class Game<RandomLevels<3>>;
template class Game<EndlessLevels>;
