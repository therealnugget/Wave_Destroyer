#pragma once
#include "Item.hpp"
#include "physics.hpp"
//static
class DeathScreen final {
	static constexpr IntVec2 deathTextSize = IntVec2(280, 140);
	static constexpr IntVec2 deathTextOffset = IntVec2(0, 0);
	static Text::TextData deathTextData;
	void MakeDeathScreen(void);
	void DestroyDeathScreen(void);
};