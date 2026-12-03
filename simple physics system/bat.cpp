#include "bat.hpp"
#include "animations.hpp"
#include "player.hpp"
#include "EnemySpawner.hpp"
#include "math.hpp"
#include "camera.hpp"
static constexpr float batScale = 1.f;
static constexpr FVector2 batSize = FVector2(16.f * 2.f * batScale, 16.f * 2.f * batScale);
int Bat::bossChance = Enemy::GetDefaultBossChance();
Bat::Bat(void) : Enemy(SubRBData("bat", Animations::MakeAnimStrs(numBatAnims, idle, "idle", death, "death", hurt, "hurt", run, "run"), FVector2(16.f / 13.f, 12.f / 16.f) * batScale * Physics::GetDefaultSquareVertVec(), /*Main::halfDisplaySize + FVector2::GetRight() * 350.f*/Main::GetRandFVec(static_cast<FVector2>(Camera::GetCamExtentWorld(1.f)) - Main::halfDisplaySize * default_spawn_border, static_cast<FVector2>(Camera::GetCamExtentWorld(-1.f)) + Main::halfDisplaySize * default_spawn_border), batSize, std::initializer_list<FVector2>(), FVector2::Zero, IntVec2(-batSize.x * .5f, -batSize.y * .5f), Main::Tag::enemy, true, [this](Collision* collision) { CollisionCallback(collision); }, std::unordered_map<std::string, std::variant<FVector2, FVector2*>>(), std::unordered_map<std::string, bool>(), FVector2::Zero, .0, 1.f, true, false, { "right" }, true, .0f, Main::Layer::enemyLayer), IntVec2(7, -40), Enemy::GetDefaultMaxHealth() + 1.5f, Enemy::GetDefaultDamage(), Enemy::GetDefaultSelfDamage(), Enemy::GetDefaultSpeed(), Enemy::GetDefaultNumColsOnFrame(), Enemy::GetIsBoss(bossChance)) {
    entity->SetAnimation(run);
    for (auto& anim : { hurt, death }) {
        entity->SetNotLoop(anim);
    }
    SetUpdateNode(Main::Updates += [this]() {Update();});
    derivedTakeDamage = [this](float damageAmount) { TakeDamage(damageAmount); };
}
void Bat::TakeDamage(float damageAmount) {
    Enemy::TakeDamage(damageAmount);
    entity->SetAnimation(hurt);
}
bool Bat::Update(void) {
    if (!Enemy::Update()) return false;
    if (curAnim == hurt && !animFinished) return true;
    if (plrDistSqr < attackDistSqr) {
    attack:
        entity->SetAnimation(idle);
        goto ret;
    }
    if (touchingEnemy) {
        goto attack;
    }
    entity->SetAnimation(run);
ret:
    MoveEndFrame();
    touchingEnemy = false;
    entity->SetFlip(toPlr.x < .0f);
}