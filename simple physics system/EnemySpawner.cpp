#include "EnemySpawner.hpp"
#include "bob.hpp"
#include "bat.hpp"
#include "ghost.hpp"
#include "spinning blade.hpp"
#include "tower.hpp"
#include "blood demon.hpp"
#include "multicast delegates.hpp"
#include "Item.hpp"
#include "Crystal.hpp"
#include "types.hpp"
#include "spider.hpp"
int EnemySpawner::frameIndex;
int EnemySpawner::numSelfSpawnedEnemies = 0;
bool EnemySpawner::lastFrameEndWave = false;
Text* EnemySpawner::waveText;
Timer* EnemySpawner::waveTextTimer = nullptr;
Node<Enemy*> *EnemySpawner::enemies = nullptr;
int EnemySpawner::waveIndex = 0;
int EnemySpawner::maxEnemies = 10;
int EnemySpawner::progressionIndex = -1;
Text::TextData EnemySpawner::textData;
float EnemySpawner::minPlrDist = FLT_MAX;
Enemy* EnemySpawner::closestEnemy;
const std::vector<int> EnemySpawner::enemyTypeProgression = { tower, bob, bat, bob | bat, ghost, spinning_blade, spider };
void EnemySpawner::DestroyWaveText(void) {
	delete waveTextTimer;
	waveTextTimer = nullptr;
	delete waveText;
}
//if you're trying to spawn an enemy from another script, use the AddEnemy function; do not use this one.
Enemy *EnemySpawner::SpawnEnemy(int type, FVector2 position) {
	Enemy* returnVal
#ifdef DEBUG_BUILD
		= nullptr
#endif
		;
	switch (type) {
	case bob:
		returnVal = new SwordGuy();
		break;
	case bat:
		returnVal = new Bat();
		break;
	case ghost:
		returnVal = new Ghost();
		break;
	case spider:
		returnVal = new Spider();
		break;
	case spinning_blade:
		returnVal = new SpinningBlade();
		break;
	case tower:
		returnVal = new Tower();
		break;
	case demon:
		returnVal = new Demon();
		break;
	default:
		ThrowError("unsupported enemy type");
	}
#ifdef DEBUG_BUILD
	if (!returnVal) {
		ThrowError("return val shouldnt' be null");
		return nullptr;
	}
#endif
	if (position != FVector2::Infinity) returnVal->rb->SetPosition(position);
	returnVal->enemyType = type;
	return returnVal;
}
Enemy* EnemySpawner::AddEnemy(int enemyType, FVector2 position, bool canBeBoss) {
	auto guy = SpawnEnemy(enemyType, position);
	if (!canBeBoss && guy->bIsBoss) guy->UndoBoss();
	guy->enemySpawnNode = Node<Enemy*>::AddAtHeadByVal(guy, &enemies);
	return guy;
}
void EnemySpawner::Update(void) {
	minPlrDist = FLT_MAX;
	closestEnemy = nullptr;
	if (waveTextTimer && waveTextTimer->GetElapsedSeconds() > waveTextDisappearTime) DestroyWaveText();
	auto bIsEndWave = Enemy::GetNumEnemies() == 0;
	if (bIsEndWave && !lastFrameEndWave) {
		maxEnemies = maxEnemies * wave_num_enemy_mult + wave_num_enemy_add;
		progressionIndex = (progressionIndex + 1) % enemyTypeProgression.size();
		numSelfSpawnedEnemies = 0;
		if (waveTextTimer) DestroyWaveText();
		textData.SetText("Wave " + std::to_string(++waveIndex));
		waveText = new Text(&textData);
		waveTextTimer = new Timer();
	}
	lastFrameEndWave = bIsEndWave;
	if ((frameIndex++ % spawnFrameInterval) || numSelfSpawnedEnemies == maxEnemies) return;
	int bitIndex = 1;
	while (bitIndex != 0 && numSelfSpawnedEnemies != maxEnemies) {
		if (enemyTypeProgression[progressionIndex] & bitIndex) {
			auto guy = SpawnEnemy(bitIndex);
			guy->enemySpawnNode = Node<Enemy*>::AddAtHeadByVal(guy, &enemies);
			numSelfSpawnedEnemies++;
		}
		bitIndex <<= 1;
	}
}
void EnemySpawner::DestroyEnemy(Node<Enemy*> *guy) {
	auto enemy = guy->value;
	for (int i = 0; i < enemy->numCrystalsDrop; i++) {
		new Crystal(enemy->GetPosition());
	}
 	delete enemy;
	Node<Enemy*>::Remove(&enemies, guy);
}
void EnemySpawner::Init(void) {
	textData = Text::TextData(waveTextSizeVec, Main::halfDisplaySizeI + waveTextOffset, "broken");
	Main::EarlyUpdates += EnemySpawner::Update;
}