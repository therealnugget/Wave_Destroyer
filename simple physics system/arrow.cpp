#include "arrow.hpp"
#include "player.hpp"
#include "math.hpp"
FVector2 Arrow::GetAdjustedTargetPos(void) {
	return target->GetPosition() + target_offset;
}
FVector2 Arrow::GetScreenPos(void) {
	return FVector2::Clamp(GetAdjustedTargetPos(), Player::GetPosition() - Main::halfDisplaySize + border, Player::GetPosition() + Main::halfDisplaySize - border);
}
bool Arrow::Update(void) {
	auto targetEnt = target->GetEntity();
	Physics::SetRealPos(entity->GetRectAddr(), targetEnt, GetScreenPos());
	auto toTarget = static_cast<FVector2>(Player::GetRigidBody()->GetEntity()->GetRectPosition().To(Physics::GetRealPos(targetEnt, GetAdjustedTargetPos())));
	entity->SetAngle(toTarget.Angle() + 90.f);
	entity->SetSize(toTarget.SqrMagnitude() < minShowDist ? IntVec2::Zero : size);
	return true;
}
Arrow::~Arrow(void) {

}