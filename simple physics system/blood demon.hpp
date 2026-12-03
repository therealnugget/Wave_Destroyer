#pragma once
#include "enemy.hpp"
#include "player.hpp"
#include "multicast delegates.hpp"
class Demon final : public Enemy {
private:
	static constexpr float swarm_dist = 8000.f;
	static constexpr float dash_plr_speed = 100000.f;
	static constexpr float attack_time = 3.f;
	static int bossChance;
	Timer attackTimer;
	void TakeDamage(float damageAmount) override;
	bool Update(void) override;
	enum DemonAnimation {
		//these are next to eachother numerically for animation logic reasons.
		attack = 0,
		attack_2 = 1,
		death,
		hurt,
		idle,
		walk,
		numDemonAnims,
	};
public:
	Demon(void);
	~Demon(void) override {
	}
};