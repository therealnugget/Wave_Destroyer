#include "Item.hpp"
#include "player.hpp"
#include "types.hpp"
#include "enemy.hpp"
TTF_Font* Text::font = nullptr;
bool Text::initializedText = false;
MouseBounds Item::itemBounds[Item::numItems] = { {{756.f / 1920.f, 274.f / 1080.f}, {1165.f / 1920.f, 458.f / 1080.f}}, {{756.f / 1920.f, 458.f / 1080.f}, {1165.f / 1920.f, 643.f / 1080.f}}, {{756.f / 1920.f, 643.f / 1080.f}, {1165.f / 1920.f, 807.f / 1080.f}} };
void Text::RenderText(void) {
	SDL_RenderCopyEx(Main::renderer, texture, nullptr, rect, .0, GetPointOfRotationAddr(), SDL_FLIP_NONE);
}
void Text::LateUpdate(void) {
	RenderText();
}
int Item::selectedItem = -1;
int Item::itemTypes[Item::numItems];
int Item::itemIndices[Item::numItems];
std::unordered_map<int, int> Item::itemTimesLeft = std::unordered_map<int, int>{
		{maxHealthAdd, 100},
		{enemyTurner, 1},
		{poison, 1},
		{pickupRange, 250},
		{healthRegen, 10},
		{whirlPool, 1},
		{wrath, 1},
};
void Item::LateUpdate(void) {
	Text::LateUpdate();
	Textures::RenderStandaloneTex(ItemImg);
	if (!Main::leftClickOnFrame) return;
	if (selectedItem == -1) {
		for (int i = 0; i < numItems; i++) {
			if (Physics::PointInBounds(Main::rawMousePosition, itemBounds[i])) {
				selectedItem = i;
				goto selected;
			}
		}
		return;
	}
selected:
	if (selectedItem == itemIndex && onSelect) {
		onSelect();
		auto& curItemTimesLeft = itemTimesLeft[itemTypes[itemIndex]];
		if (curItemTimesLeft > 1) curItemTimesLeft--;
		else {
			for (int i = itemIndices[itemIndex]; i < availableItemTypes.size() - 1; i++) {
				availableItemTypes[i] = availableItemTypes[i + 1];
			}
			availableItemTypes.resize(availableItemTypes.size() - 1);
		}
	}
	Main::canChangePause = true;
	Main::SetPauseState(false);
	delete this;
}
void Text::Finalize(void) {
	TTF_CloseFont(font);
}
void ShopItem::OnPurchase(void) {
	ThrowError("this function should not be called from the base class: instances of this class should derive from the \"ShopItem\" base class.");
}
void BloodSword::OnPurchase(void) {
	Player::UpgradeBaseSword(Main::color_red, 1.f + damageIncrease);
}
bool SpiderItem::bEffectActive = false;
float SpiderItem::speedIncrease = .0f;
float SpiderItem::tetherChance = .0f;
float SpiderItem::newSpeedIncrease = .0f;
float SpiderItem::newTetherChance = .0f;
SpiderItem::tetherList* SpiderItem::tetheredEnemies = nullptr;
RigidBody *SpiderItem::lastEnemyAttacked = nullptr;
void SpiderItem::OnPurchase(void) {
	bEffectActive = true;
	speedIncrease = newSpeedIncrease;
	tetherChance = newTetherChance;
}
void SpiderItem::CheckEnemyDeath(RigidBody* enemy) {
	tetherList* curTethered = tetheredEnemies;
	tetherList* nextTethered;
	while (curTethered) {
		nextTethered = curTethered->GetNext();
		auto curVal = curTethered->value;
		if (std::get<0>(curVal) == enemy || std::get<1>(curVal) == enemy) {
			tetherList::Remove(&tetheredEnemies, curTethered);
		}
		curTethered = nextTethered;
	}
	if (enemy != lastEnemyAttacked) return;
	lastEnemyAttacked = nullptr;
}
void SpiderItem::OnAttack(Collision *collision) {
	auto other = collision->GetCollider();
	if (Main::GetRandFloat(.0f, 1.f) < tetherChance && lastEnemyAttacked) {
		tetherList* curTethered = tetheredEnemies;
		while (curTethered) {
			auto first = std::get<0>(curTethered->value);
			auto second = std::get<1>(curTethered->value);
			if (other == first || other == second || lastEnemyAttacked == first || lastEnemyAttacked == second) {
				goto noTether;
			}
			tetherList::Advance(&curTethered);
		}
		auto enemiesTuple = std::make_tuple(other, lastEnemyAttacked);
		tetherList::AddAtHead(enemiesTuple, &tetheredEnemies);
		lastEnemyAttacked = nullptr;
	}
noTether:
	if (lastEnemyAttacked) return;
	lastEnemyAttacked = other;
}
void SpiderItem::Update(void) {
	auto curTethered = tetheredEnemies;
	while (curTethered) {
		auto firstPos = Physics::GetRealPos(std::get<0>(curTethered->value), false);
		auto secondPos = Physics::GetRealPos(std::get<1>(curTethered->value), false);
		SDL_SetRenderDrawColor(Main::renderer, 255, 255, 255, 255);
		SDL_RenderDrawLine(Main::renderer, firstPos.x, firstPos.y, secondPos.x, secondPos.y);
		tetherList::Advance(&curTethered);
	}
}
void GiftFromGods::OnPurchase(void) {
	Player::IncreaseKnockback(knockbackIncrease);
	Player::IncreaseAttackSpeed(attackSpeedIncrease);
}
void Coin::OnSelect(void) {
	Player::AddCoins(numCoins);
}
void MaxHealthAdd::OnSelect(void) {
	Player::IncreaseHealthByFactor(healthIncrease);
	Player::ReplenishHealth();
}
void PickupRange::OnSelect(void) {
	Player::IncreasePickupRangeByFactor(pickupIncrease);
}
void HealthRegenIncrease::OnSelect(void) {
	Player::IncreaseRegenRate(healthRegenIncrease);
}
const std::string EnemyTurner::startPath = "question mark";
const char *EnemyTurner::endPath = "question mark";
const std::string EnemyTurner::fullPath = EnemyTurner::startPath + '/' + EnemyTurner::endPath;
const std::string Poison::startPath = "poison";
const char *Poison::endPath = "poison";
const std::string Poison::fullPath = Poison::startPath + '/' + Poison::endPath;
void EnemyTurner::LateUpdate(void) {
	Item::LateUpdate();
}
void Poison::LateUpdate(void) {
	Item::LateUpdate();
}
vector<int> Item::availableItemTypes;
void Item::StaticInit(void) {
	availableItemTypes.resize(numItemTypes);
	for (int i = 0; i < numItemTypes; i++) availableItemTypes[i] = i;
}
//functions like these, and other parts of the code, are incredibly repetitive. i could use parameterized definitions to cut down the maintainability and character count of the code, but the problem with parameterized definitions is that they destroy the readability of the code. it is never easy to understand what is happening inside the definition. for this reason, i stopped using them a while ago.
void Item::MakeRandItems(void) {
	auto randInd = Main::GetRandInt(0, availableItemTypes.size());
	for (int index = 0; index < Item::numItems; index++) {
		auto randType = availableItemTypes[randInd];
		switch (randType) {
		case maxHealthAdd:
			new MaxHealthAdd(index);
			break;
		case enemyTurner:
			new EnemyTurner(index);
			break;
		case poison:
			new Poison(index);
			break;
		case pickupRange:
			new PickupRange(index);
			break;
		case healthRegen:
			new HealthRegenIncrease(index);
			break;
		case coin:
			new Coin(index);
			break;
		case whirlPool:
			new Insignia(index);
			break;
		case wrath:
			new Insignia(index, "wrath", "wrath", "wrath/wrath_preview", "Wrath insignia that burns you\nbut burns enemies more", 3.f, 1.f, .4f, Main::Tag::wrath);
			break;
		default:
			ThrowError("case not supported");
			break;
		}
		itemTypes[index] = randType;
		itemIndices[index] = randInd;
		randInd++;
	}
}