#pragma once
#include "enemy.hpp"
#include "math.hpp"
#include "player.hpp"
#include "multicast delegates.hpp"
class Bat final: public Enemy {
private:
	void TakeDamage(float damageAmount) override;
	bool Update(std::function<void(void)> onDeath = nullptr) override;
	enum BatAnimation {
		idle,
		death,
		hurt,
		run,
		numBatAnims,
	};
	static constexpr float attackDistSqr = 5500.f;
	//the chance that one of these enemies will spawn as a boss is (1 / bossChance).
	static int bossChance;
public:
	Bat(void);
	~Bat(void) override {
	}
};