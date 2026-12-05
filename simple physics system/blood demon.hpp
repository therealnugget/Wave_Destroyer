#pragma once
#include "enemy.hpp"
#include "player.hpp"
#include "multicast delegates.hpp"
class Demon final : public Enemy {
private:
	static constexpr float swarm_dist = 45000.f;
	static constexpr float dash_speed_mult = 50.f;
	static constexpr float away_speed_mult = 2.f;
	static constexpr float attack_time = 4.5f;
	static constexpr float away_min_dist = .01f;
	static constexpr FVector2 swarm_no_move_friction = FVector2(1000.f, 1000.f);
	static constexpr FVector2 swarm_away_rand_range = FVector2(swarm_dist * .5f, swarm_dist * .5f);
	static int bossChance;
	Timer attackTimer;
	void TakeDamage(float damageAmount) override;
	bool Update(std::function<void(void)> onDeath = nullptr) override;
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
	FVector2 randAwayPos;
public:
	Demon(void);
	~Demon(void) override {
	}
};