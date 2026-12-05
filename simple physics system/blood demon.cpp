#include "blood demon.hpp"
#include "animations.hpp"
#include "player.hpp"
#include "physics.hpp"
#include "EnemySpawner.hpp"
#include "math.hpp"
#include "camera.hpp"
#include "crystal.hpp"
static constexpr FVector2 demonSize = FVector2(100.f, 100.f);
int Demon::bossChance = 3;
Demon::Demon(void) : attackTimer(Timer()), randAwayPos(FVector2::NegInfinity), Enemy(SubRBData("blood demon", Animations::MakeAnimStrs(numDemonAnims, idle, "idle", attack_2, "attack2", death, "death", attack, "attack", hurt, "hurt", walk, "walk"), FVector2(20.f / 100.f, 20.f / 100.f)* Physics::GetDefaultSquareVertVec(), Main::GetRandScreenPos(), demonSize, SDL_Point(), FVector2::Zero, IntVec2(-demonSize.x * .5f, -demonSize.y * .5f), Main::Tag::enemy, true, [this](Collision* collision) { CollisionCallback(collision); }, std::unordered_map<std::string, std::variant<FVector2, FVector2*>>(), std::unordered_map<std::string, bool>(), FVector2::Zero, .0, 1.f, true, false, {"right"}, true, .0f, Main::Layer::enemyLayer), IntVec2(7, -40), Enemy::GetDefaultMaxHealth() + 1.f, Enemy::GetDefaultDamage() * .6f, Enemy::GetDefaultSelfDamage(), Enemy::GetDefaultSpeed() * 1.4f, Enemy::GetDefaultNumColsOnFrame(), GetIsBoss(bossChance), 5.f, 3.f, 1, 0, true, hurt, death) {
    entity->SetAnimation(walk);
    for (auto& anim : { death, hurt, attack, attack_2 }) {
        entity->SetNotLoop(anim);
    }
    SetUpdateNode(Main::Updates += [this]() {Update(); });
    derivedTakeDamage = [this](float damageAmount) { TakeDamage(damageAmount); };
}
bool Demon::Update(std::function<void(void)> onDeath) {
    if (!Enemy::Update()) return false;
    if (plrDistSqr > swarm_dist) {
        MoveEndFrame();
        entity->SetAnimation(walk);
    }
    else {
        auto curAnim = entity->GetCurAnim();
        bool attackAnim = curAnim == attack || curAnim == attack_2;
        bool notAttacking = !attackAnim || entity->AnimFinished();
        if (attackAnim && entity->AnimFinished()) {
            attackTimer.Reset();
        }
        if (attackTimer.GetElapsedSeconds() > attack_time && notAttacking) {
            entity->SetAnimation(Main::GetRandInt(attack, attack_2 + 1));
            MoveEndFrame(toPlr.Normalized() * dash_speed_mult);
            randAwayPos = FVector2::NegInfinity;
        }
        else if (notAttacking) {
            if (randAwayPos == FVector2::NegInfinity) {
                randAwayPos = FVector2::Random(FVector2(-1.f, -1.f), FVector2(1.f, 1.f)) * swarm_away_rand_range;
            }
            if ((GetPosition() - randAwayPos).SqrMagnitude() < away_min_dist) {
                auto velocity = rb->GetVelocity();
                rb->SetVelocity(velocity - FVector2::Clamp(velocity, -swarm_no_move_friction, swarm_no_move_friction));
                entity->SetAnimation(idle);
            }
            else {
                MoveEndFrame(GetPosition().To(Player::GetPosition() + randAwayPos).Normalized() * away_speed_mult);
                entity->SetAnimation(walk);
            }
        }
    }
}
void Demon::TakeDamage(float damage) {
    Enemy::TakeDamage(damage);
    entity->SetAnimation(hurt);
}