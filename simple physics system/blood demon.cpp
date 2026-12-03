#include "blood demon.hpp"
#include "animations.hpp"
#include "player.hpp"
#include "EnemySpawner.hpp"
#include "math.hpp"
#include "camera.hpp"
#include "crystal.hpp"
static constexpr FVector2 demonSize = FVector2(100.f, 100.f);
int Demon::bossChance = 3;
Demon::Demon(void) : attackTimer(Timer()), Enemy(SubRBData("blood demon", Animations::MakeAnimStrs(numDemonAnims, idle, "idle", attack_2, "attack2", death, "death", attack, "attack", hurt, "hurt", walk, "walk"), FVector2(20.f / 100.f, 20.f / 100.f)* Physics::GetDefaultSquareVertVec(), Main::GetRandScreenPos(), demonSize, std::initializer_list<FVector2>(), FVector2::Zero, IntVec2(-demonSize.x * .5f, -demonSize.y * .5f), Main::Tag::enemy, true, [this](Collision* collision) { CollisionCallback(collision); }, std::unordered_map<std::string, std::variant<FVector2, FVector2*>>(), std::unordered_map<std::string, bool>(), FVector2::Zero, .0, 1.f, false, true, {"right"}, true, .0f, Main::Layer::physicalEnemyLayer), IntVec2(7, -40), Enemy::GetDefaultMaxHealth() + 1.f, Enemy::GetDefaultDamage() * .05f, Enemy::GetDefaultSelfDamage(), Enemy::GetDefaultSpeed() * 4.f, Enemy::GetDefaultNumColsOnFrame(), GetIsBoss(bossChance), 5.f, 3.f, 1, 0, true, hurt, death) {
    for (auto& anim : { death, hurt, attack, attack_2 }) {
        entity->SetNotLoop(anim);
    }
    SetUpdateNode(Main::Updates += [this]() {Update(); });
    derivedTakeDamage = [this](float damageAmount) { TakeDamage(damageAmount); };
}
bool Demon::Update(void) {
    if (!Enemy::Update()) return false;
    if (!entity->AnimFinished(attack) || !entity->AnimFinished(attack_2)) {

        return true;
    }
    if (plrDistSqr > swarm_dist) {
        MoveEndFrame();
        entity->SetAnimation(walk);
    }
    else {
        if (attackTimer.GetElapsedSeconds() > attack_time) {
            attackTimer.Reset();
            entity->SetAnimation(Main::GetRandInt(attack, attack_2 + 1));
        }
    }
}
void Demon::TakeDamage(float damage) {
    Enemy::TakeDamage(damage);
    entity->SetAnimation(hurt);
}