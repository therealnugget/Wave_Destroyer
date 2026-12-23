#include "enemy.hpp"
#include "player.hpp"
#include "EnemySpawner.hpp"
#include <vector>
static constexpr float default_immune_time = .6f;
int Enemy::numEnemies = 0;
bool Enemy::isSingleEnemy = true;
float Enemy::knockBack = 10.f;
std::vector<int> Enemy::insigniaTagList;
const std::unordered_map<int, const char*> Enemy::debuffPaths = { {confused, "question mark/question mark"}, {poisoned, "poison/poison debuff"} };
Enemy::Enemy(SubRBData data, IntVec2 debuffOffset, float max_health, float _damage, float _selfDamage, float _speed, int _numColsOnFrame, bool isBoss, float _minionSpawnTime, float _minionSpawnTimeVar, int _numMinions, int _numCrystals, bool defaultDeathBehaviour, int _hurtAnim, int _deathAnim, float _deathAnimSpeed) : frameIndex(0), _debuffActive(0), debuffImgOffset(debuffOffset), numColsOnFrame(_numColsOnFrame), speed(_speed), damage(_damage), selfDamage(_selfDamage), lateUpdateNode(nullptr), health(max_health), minionSpawnTime(_minionSpawnTime), minionSpawnTimeVariance(_minionSpawnTimeVar), numMinions(_numMinions), bIsBoss(isBoss), numCrystalsDrop(_numCrystals + (static_cast<float>(_numCrystals) * boss_num_crystal_multiplier * bIsBoss)), bDefaultDeathBehaviour(defaultDeathBehaviour), hurtAnimation(_hurtAnim), deathAnimation(_deathAnim), deathAnimSpeed(_deathAnimSpeed), Behaviour(&data) {
	colsOnFrame.reserve(numColsOnFrame);
	colsOnFrame.emplace(Main::Tag::player, false);
	colsOnFrame.emplace(Main::Tag::enemy, false);
	colsOnFrame.emplace(Main::Tag::whirlPool, false);
	colsOnFrame.emplace(Main::Tag::wrath, false);
	isSingleEnemy = ++numEnemies == 1;
    if (!bIsBoss) return;
    minionSpawnTimer = new Timer();
    minionSpawnTimer->Reset();
    health *= boss_health_multiplier;
    damage *= boss_damage_multiplier;
    speed *= boss_speed_multiplier;
    rb->SetSize(entity->GetSize() * boss_size_increase, true);
    for (int i = 0; i < rb->GetNumNarrowPhaseVertices(); i++) {
        *rb->NarrowPAtI(i) *= boss_size_increase;
    }
    entity->SetRenderOffsetChangeX(entity->GetRenderOffsetChangeX() * boss_size_increase);
}
//why does this method exist? well, i originally had constructor parameters for every base enemy class for whether it COULD be a boss or not, since the boss transformations happen in the constructor, so you can't set a base variable before it is constructed, so it was between that, this, and mallocing enemy classes, assigning a bool value for whether it can be a boss, and lazily constructing it. all solutions are ugly but this is undeniably the most scalable solution. HOWEVER, this is obviously an error-prone solution -- what if i call a method from the constructor before the "if(!bIsBoss)" line and it happens to check whether bIsBoss is true and does something to the enemy script? if i don't remember to undo that in this function, it leaves a hard-to-trace error.
void Enemy::UndoBoss(void) {
    delete minionSpawnTimer;
    health /= boss_health_multiplier;
    damage /= boss_damage_multiplier;
    speed /= boss_speed_multiplier;
    numCrystalsDrop = static_cast<float>(numCrystalsDrop) / boss_num_crystal_multiplier;
    rb->SetSize(entity->GetSize() / boss_size_increase, true);
    for (int i = 0; i < rb->GetNumNarrowPhaseVertices(); i++) {
        *rb->NarrowPAtI(i) /= boss_size_increase;
    }
    entity->SetRenderOffsetChangeX(entity->GetRenderOffsetChangeX() / boss_size_increase);
    bIsBoss = false;
}
Enemy::~Enemy() {
    isSingleEnemy = --numEnemies == 1;
    if (!lateUpdateNode) return;
	Main::LateUpdates -= lateUpdateNode;
}
void Enemy::SetPlayerDist(void) {
    plrDistSqr = toPlr.SqrMagnitude();
}
void Enemy::MoveEndFrame(FVector2 dir, bool setFlip) {
    if (dir == FVector2::NegInfinity) dir = toPlr.Normalized();
    rb->AddForce(dir * speed);
    if (!setFlip) return;
    entity->SetFlip(toPlr.x < .0f);
}
void Enemy::EnactDamage(void) {
    if (!GetDebuffActive(confused)) {
        Player::TakeDamage(damage);
        return;
    }
    auto closestEnemyBehav = EnemySpawner::closestEnemy;
    if (!closestEnemyBehav || closestEnemyBehav == this) return;
    closestEnemyBehav->TakeDamage(selfDamage);
}
void Enemy::LateUpdate(void) {
    for (auto& debuff : debuffTexes) {
        auto& debufTex = debuff.second.texture;
        if (entity) Physics::SetRealPos(debufTex.GetRectAddr(), entity, GetPosition() + static_cast<FVector2>(GetDebuffPos(debuff.second.index)), false);
        Textures::RenderStandaloneTex(debufTex);
    }
}
//don't call this directly. call OnDamaged() instead
void Enemy::TakeDamage(float damageAmount) {
	health -= damageAmount;
}
IntVec2 Enemy::GetDebuffPos(int index) {
    return IntVec2(debuffImgOffset.x + debuffSeparation * index * ((index & 1) * 2 - 1), debuffImgOffset.y);
}
void Enemy::AddDebuffTex(int debuff) {
    if (!lateUpdateNode && !isSingleEnemy) lateUpdateNode = (Main::LateUpdates += [this]() {LateUpdate(); });
    SetDebuffActive(debuff);
    int debuffTexSize = debuffTexes.size();
    auto debuffPos = GetDebuffPos(debuffTexSize);
#ifdef DEBUG_BUILD
    if (!debuffPaths.contains(debuff)) ThrowError("please add the enumerator and file path to \"debuffPaths\" at the top of ", __FILE__, ".");
#endif
    debuffTexes.emplace(debuff, Debuff(Textures::TextureRect(Textures::InitAnim(debuffPaths.at(debuff)), SDL_Rect{ debuffPos.x, debuffPos.y, debuffSize.x, debuffSize.y }), debuffTexSize));
}
void Enemy::OnDamaged(float damageAmount, FVector2 knockbackForce) {
    if (entity && entity->GetCurAnim() == hurtAnimation && !entity->AnimFinished() && hurtAnimation != -1) return;
#ifdef DEBUG_BUILD
    if (!derivedTakeDamage) ThrowError("derivedTakeDamage of enemy base class has not been assigned in the derived class. please assign it to the base function of TakeDamage(float).");
#endif
    derivedTakeDamage(damageAmount);
    rb->AddForce(knockbackForce);
}
void Enemy::CollisionCallback(Collision* collision) {
    if (!enabled) return;
    auto plrTag = Main::Tag::player;
    auto& curColOnFrame = colsOnFrame[plrTag];
    if (!curColOnFrame && collision->CompareTag(plrTag)) {
        EnactDamage();
        curColOnFrame = true;
        return;
    }
    for (int tag : insigniaTagList) {
        curColOnFrame = colsOnFrame[tag];
        if (curColOnFrame || !collision->CompareTag(tag)) continue;
        auto insigniaDmg = InsigniaEquipped::GetDamage(tag);
        if (insigniaDmg) OnDamaged(insigniaDmg, FVector2::Zero);
        curColOnFrame = true;
        if (tag != Main::Tag::whirlPool || !InsigniaEquipped::GetWhirlPoolActive()) return;
        rb->AddForce(toPlr.Normalized() * InsigniaEquipped::GetPullForce());
        return;
    }
    auto enemyTag = Main::Tag::enemy;
    curColOnFrame = colsOnFrame[enemyTag];
    if (GetDebuffActive(confused) && !curColOnFrame && collision->CompareTag(enemyTag)) {
        touchingEnemy = true;
        curColOnFrame = true;
        return;
    }
    if (colOnFrame) return;
    if (collision->CompareTag(Main::Tag::poison) && !GetDebuffActive(poisoned)) {
        colOnFrame = true;
        AddDebuffTex(poisoned);
        return;
    }
    if (!isSingleEnemy && !GetDebuffActive(confused) && collision->CompareTag(Main::Tag::enemyTurner)) {
        colOnFrame = true;
        AddDebuffTex(confused);
        rb->tag = Main::Tag::enemyTurned;
        return;
    }
    auto isPlr = collision->CompareTag(Main::Tag::playerAttack);
    if (!isPlr && !collision->CompareTag(Main::Tag::enemyTurned)) return;
    colOnFrame = true;
    OnDamaged(isPlr * Player::GetDamage() + !isPlr * selfDamage, collision->GetNormal() * (isPlr * Player::GetKnockBack() + !isPlr * knockBack));
}
//it's not as simple as deleting the enemy as soon as the collision callback is called. if you think about it, the collision callback is in the middle of the physics update. so we will be deleting a rigidbody in the middle of the narrow phase function, then trying to access it later on in that same function, and then again in the physics update. so the closest thing we can do is:
//1: if we need the enemy to appear as though he is deleted as soon as the collision occurs, delete the entity, and destroy the outer behaviour at the start of the next frame
// or 2: if we don't care about showing the enemy for the single frame in which he is, in this example, dead, then we can simply destroy the enemy at the start of the next frame as we've done here.
bool Enemy::Update(std::function<void(void)> onDeath) {
    if (health <= .0f) {
        rb->SetVelocity(FVector2::Zero);
        entity->SetAnimation(deathAnimation);
        entity->SetAnimSpd(deathAnimSpeed);
        if (enabled) {
            SpiderItem::CheckEnemyDeath(rb);
            if (onDeath) onDeath();
        }
        enabled = false;
        if (entity->AnimFinished()) {
            EnemySpawner::DestroyEnemy(enemySpawnNode);
        }
        return false;
    }
    if (!enabled) return true;
    for (auto& col : colsOnFrame) col.second = false;
    if (entity) {
        curAnim = entity->GetCurAnim();
        animFinished = entity->AnimFinished();
    }
    toPlr = rb->GetPosition().To(Player::GetPosition());
    SetPlayerDist();
    if (bIsBoss && minionSpawnTimer->GetElapsedSeconds() > minionSpawnTime + minionSpawnTimeVariance) {
        minionSpawnTimer->Reset(Main::GetRandFloat(.0f, minionSpawnTime * .5f));
        for (int minionIndex = 0; minionIndex < numMinions; minionIndex++) {
            EnemySpawner::AddEnemy(enemyType, GetPosition(), false);
        }
    }
    if (plrDistSqr < EnemySpawner::minPlrDist) {
        EnemySpawner::minPlrDist = plrDistSqr;
        EnemySpawner::closestEnemy = this;
    }
    if (isSingleEnemy && GetDebuffActive(confused)) {
        UnsubscribeLateUpdate();
        SetDebuffActive(confused, false);
    }
    if (GetDebuffActive(confused)) {
        toPlr = GetPosition().To(EnemySpawner::closestEnemy->GetPosition());
        SetPlayerDist();
    }
    if (GetDebuffActive(poisoned) && (frameIndex++ % Poison::damageFrameWait) == 0) {
        derivedTakeDamage(Poison::damageAmount);
    }
    Behaviour::Update();
    return true;
}