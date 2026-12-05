#pragma once
#include "main.hpp"
#include "physics.hpp"
#include "multicast delegates.hpp"
class Arrow : public StandaloneEntityBehaviour {
private:
	constexpr static IntVec2 size = IntVec2(20, 20);
	constexpr static FVector2 border = FVector2(120.f, 140.f);
	constexpr static FVector2 target_offset = FVector2(66.f, 75.f);
	FVector2 GetScreenPos(void);
	FVector2 GetAdjustedTargetPos(void);
	RigidBody* target;
	bool Update(void) override;
	float minShowDist;
public:
	Arrow(RigidBody*_target, float _minShowDist = 1000000.f): target(_target), minShowDist(_minShowDist), StandaloneEntityBehaviour(Entity::MakeEntity("arrow", {"arrow"}, FVector2::Zero, size))
	{

	}
	~Arrow(void) override;
};