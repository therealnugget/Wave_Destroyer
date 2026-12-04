#pragma once
#include "enemy.hpp"
#include "player.hpp"
#include "multicast delegates.hpp"
class Tower final : public Enemy {
private:
	void TakeDamage(float damageAmount) override;
	bool Update(void) override;
	static constexpr float projectile_spawn_time = 1.5f;
	static constexpr float minion_spawn_time = 5.f;
	static constexpr float projectile_damage_scale = .07f;
	enum TowerAnimation {
		init,
		idle,
		death,
		attack,
		hurt,
		numTowerAnims,
	};
	bool pastDead;
	Timer projectileSpawnTimer;
	Timer minionSpawnTimer;
public:
	Tower(void);
	~Tower(void) override {
	}
};