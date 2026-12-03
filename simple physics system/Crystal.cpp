#include "Crystal.hpp"
void Crystal::SetHomeForce(float destoryDist, float maxHomeTime, float forceAdd, float& currentForce, RigidBody *rigidBody, std::function<void(void)> onCollect, Timer *homingTimer, RigidBody *target) {
	auto dt = Main::DefCapDeltaTime();
	auto toTarget = FVector2::FromTo(rigidBody->GetPosition(), target->GetPosition());
	rigidBody->AddForce(toTarget.Normalized() * currentForce * dt);
	currentForce += forceAdd * dt;
	if (toTarget.SqrMagnitude() < destoryDist || homingTimer->GetElapsedSeconds() > maxHomeTime) {
		onCollect();
	}
}
bool Crystal::Update(void) {
	if (!home) {
		if (aliveTime.GetElapsedSeconds() > max_alive_seconds) goto destroy;
		return true;
	}
	SetHomeForce(crystal_destroy_dist, max_crystal_home_time, crystal_in_force_add, crystalInForce, rb, [this]() { entity->SetAnimation(collect); }, crystalHomeTimer, target);
	if (!entity->AnimFinished(collect)) return true;
	OnCollect();
destroy:
	delete crystalHomeTimer;
	delete this;
}