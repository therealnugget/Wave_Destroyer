#include "tower.hpp"
#include "blood demon.hpp"
#include "animations.hpp"
#include "player.hpp"
#include "EnemySpawner.hpp"
#include "math.hpp"
#include "camera.hpp"
#include "crystal.hpp"
#include "arrow.hpp"
static constexpr FVector2 towerSize = FVector2(64.f * 2.f, 96.f * 2.f);
Tower::Tower(void) : pastDead(false), minionSpawnTimer(Timer(minion_spawn_time)), projectileSpawnTimer(Timer()), Enemy(SubRBData("tower", Animations::MakeAnimStrs(numTowerAnims, idle, "idle", init, "init", death, "death", attack, "attack", hurt, "hurt"), FVector2(32.f / 64.f, 81.f / 96.f) * Physics::GetDefaultSquareVertVec(), Main::GetRandScreenPos(), towerSize, SDL_Point(), FVector2::Zero, IntVec2(-towerSize.x * .5f, -towerSize.y * .5f), Main::Tag::enemy, true, [this](Collision* collision) { CollisionCallback(collision); }, std::unordered_map<std::string, std::variant<FVector2, FVector2*>>(), std::unordered_map<std::string, bool>(), FVector2::Zero, .0, 1.f, false, false, {"right"}, true, .0f, Main::Layer::enemyLayer), IntVec2(7, -40), Enemy::GetDefaultMaxHealth() + 1.f, Enemy::GetDefaultDamage()* projectile_damage_scale, Enemy::GetDefaultSelfDamage(), Enemy::GetDefaultSpeed(), Enemy::GetDefaultNumColsOnFrame(), false, 5.f, 3.f, 5, 3, true, hurt, death, death_anim_speed) {
    entity->ResetAnim(init);
    for (auto& anim : { death, init, hurt }) {
        entity->SetNotLoop(anim);
    }
    SetUpdateNode(Main::Updates += [this]() {Update(); });
    derivedTakeDamage = [this](float damageAmount) { TakeDamage(damageAmount); };
    arrow = new Arrow(rb);
}
bool Tower::Update(std::function<void(void)> onDeath) {
    if (!Enemy::Update([this]() { delete arrow; })) return false;
    if (projectileSpawnTimer.GetElapsedSeconds() > projectile_spawn_time) {
        projectileSpawnTimer.Reset();
        new Crystal(GetPosition(), -1.f, Crystal::red_crystal, Player::GetRigidBody(), [this]() {Player::TakeDamage(damage);}, true);
    }
    if (minionSpawnTimer.GetElapsedSeconds() > minion_spawn_time) {
        minionSpawnTimer.Reset();
        EnemySpawner::AddEnemy(EnemySpawner::demon, GetPosition());
    }
    if (entity->AnimFinished(init) || entity->AnimFinished(hurt)) entity->SetAnimation(idle);
}
void Tower::TakeDamage(float damage) {
    Enemy::TakeDamage(damage);
    entity->SetAnimation(hurt);
}