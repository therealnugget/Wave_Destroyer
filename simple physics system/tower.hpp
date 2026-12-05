#pragma once
#include "enemy.hpp"
#include "player.hpp"
#include "multicast delegates.hpp"
#include "arrow.hpp"
class Tower final : public Enemy {
private:
	void TakeDamage(float damageAmount) override;
	bool Update(std::function<void(void)> onDeath = nullptr) override;
	static constexpr float projectile_spawn_time = 1.5f;
	static constexpr float minion_spawn_time = 5.f;
	static constexpr float projectile_damage_scale = .07f;
	static constexpr float death_anim_speed = 1.45f;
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
	Arrow *arrow;
public:
	Tower(void);
	~Tower(void) override {
	}
};