#pragma once
#include "debug.hpp"
#include "SDL_ttf.h"
#include "physics.hpp"
#include "multicast delegates.hpp"
#include "timer.hpp"
#include "usefulTypedefs.hpp"
#include "PlayerProjectile.hpp"
#include <typeinfo>
#include "InsigniaEquipped.hpp"
#include "player.hpp"
#include <format>
#include <tuple>
class Text {
private:
	static TTF_Font* font;
	static constexpr int defaultTextSize = 100;
	static constexpr const char* fontPath = "fonts/Pixie.ttf";
	static constexpr SDL_Point pointOfRotation = {};
	static bool initializedText;
	SDL_Surface *surface;
	SDL_Texture *texture;
	SDL_Color color;
	IntVec2 position;
	SDL_Rect* rect;
	typedef union UpdateNodeUnion {
		Node<std::function<void(void)>> *regularUpd;
		Node<std::function<void(float)>> *deltaTimeUpd;
	};
	UpdateNodeUnion lateUpdateNode;
	bool bIsPauseText;
	char* text;
	inline void SetInternalSize(IntVec2 size) {
		size.IntoRectWH(rect);
		(position - size * .5f).IntoRectXY(rect);
	}
	inline void AllocateAndSetInternalText(const std::string& newText, SDL_Color newColor, IntVec2 newSize = IntVec2(-1, -1)) {
		text = new char[newText.length() + 1];
		strcpy(text, newText.c_str());
		color = newColor;
		if (newSize != IntVec2::GetOne() * -1) {
			SetInternalSize(newSize);
		}
		surface = TTF_RenderText_Solid_Wrapped(font, text, color, 0);
		texture = SDL_CreateTextureFromSurface(Main::renderer, surface);
	}
public:
	struct TextData {
	private:
		IntVec2 size;
		bool bIsPauseText;
		bool bSubLateUpdate;
		SDL_Color color;
		std::string text;
	public:
		IntVec2 position;
		TextData(){}
		TextData(IntVec2 _size, IntVec2 startPos, std::string textDisplay, bool isPauseText = false, bool subLateUpdate = true, const SDL_Color _color = SDL_Color()) : size(_size), position(startPos), bIsPauseText(isPauseText), bSubLateUpdate(subLateUpdate), color(_color), text(textDisplay) {

		}
		inline IntVec2 GetSize(void) {
			return size;
		}
		inline void SetText(std::string newText) {
			text = newText;
		}
		inline void SetIsPauseText(bool value) {
			bIsPauseText = value;
		}
		inline void SetSubLateUpdate(bool value) {
			bSubLateUpdate = value;
		}
		inline void SetColor(SDL_Color newColor) {
			color = newColor;
		}
		friend class Text;
	};
protected:
	const SDL_Point *GetPointOfRotationAddr() {
		return &pointOfRotation;
	}
	inline void SetLateUpdateNode(Node<std::function<void(void)>>* node) {
		lateUpdateNode.regularUpd = node;
	}
	inline void SetLateUpdateNode(Node<std::function<void(float)>>* node) {
		lateUpdateNode.deltaTimeUpd = node;
	}
	//assumes img is already initialized, etc.
	void Init(TextData* data) {
		rect = new SDL_Rect();
		bIsPauseText = data->bIsPauseText;
		if (data->bSubLateUpdate) {
			if (bIsPauseText) SetLateUpdateNode(Main::PauseUpdates.AddAtTail([this]() {LateUpdate(); }));
			else SetLateUpdateNode(Main::dtUpdates.AddAtTail([this](float _) {LateUpdate();}));
		}
		position = data->position;
		SetInternalSize(data->size);
		if (!font) {
			if (!initializedText && TTF_Init() == -1) ThrowError("ttf couldn't initialize: ", TTF_GetError());
			initializedText = true;
			font = TTF_OpenFont(fontPath, defaultTextSize);
			if (!font) ThrowError(4, "couldn't load font at path ", fontPath, "error: ", TTF_GetError());
		}
		AllocateAndSetInternalText(data->text, data->color);
	}
	void Init(const TextData* data) {
		Init(const_cast<TextData *>(data));
	}
public:
	Text(){}
	Text(TextData* data) {
		Init(data);
	}
	Text(const TextData* data) {
		Init(data);
	}
	inline void SetText(const std::string& newText, IntVec2 newSize = IntVec2(-1, -1)) {
		delete text;
		SDL_FreeSurface(surface);
		SDL_DestroyTexture(texture);
		AllocateAndSetInternalText(newText, color, newSize);
	}
	inline void SetPosition(IntVec2 position) {
		position.IntoRectXY(rect);
	}
	virtual ~Text() {
		delete text;
		SDL_FreeSurface(surface);
		SDL_DestroyTexture(texture);
		delete rect;
		if (!bIsPauseText) {
			Main::dtUpdates -= lateUpdateNode.deltaTimeUpd;
			return;
		}
		Main::PauseUpdates -= lateUpdateNode.regularUpd;
	}
	void RenderText(void);
private:
	static void Finalize(void);
protected:
	virtual void LateUpdate(void);
};
class Item : public Text {
public:
	static constexpr int numItems = 3;
private:
	static int selectedItem;
	int itemIndex;
	bool firstItem;
	std::function<void(void)> onSelect;
	static constexpr IntVec2 itemTextSize = IntVec2(400, 175);
	static MouseBounds itemBounds[numItems];
	static constexpr IntVec2 ItemImgOffset = IntVec2 (-270, -20);
	static constexpr int itemYSeparation = 190;
	//don't worry about freeing. it doesn't actually belong to "Item", it's just stored in the global image hashmap
	Textures::TextureRect ItemImg;
	//leave these in counting order so they can be indexed using GetRandInt(int, int).
	enum ItemType {
		maxHealthAdd,
		enemyTurner,
		poison,
		pickupRange,
		healthRegen,
		whirlPool,
		wrath,
		coin,
		numItemTypes,
	};
	//the number of times left that the item can spawn
	static std::unordered_map<int, int> itemTimesLeft;
	static std::vector<int> availableItemTypes;
	static int itemTypes[numItems];
	static int itemIndices[numItems];
protected:
	inline void SetOnSelect(std::function<void(void)> selectFunc) {
		onSelect = selectFunc;
	}
	void LateUpdate(void) override;
public:
	static void StaticInit(void);
	static void MakeRandItems(void);
	Item(int index, const char *path, const char* message, IntVec2 ItemImgSize) {
		SetLateUpdateNode(Main::PauseUpdates += [this]() {LateUpdate(); });
		itemIndex = index;
		selectedItem = -1;
		firstItem = !index;
		auto pos = Main::halfDisplaySizeI + IntVec2::GetUp() * (index - 1) * itemYSeparation;
		ItemImg = Textures::TextureRect(Textures::InitAnim(path), SDL_Rect{ pos.x + ItemImgOffset.x, pos.y + ItemImgOffset.y, ItemImgSize.x, ItemImgSize.y });
#ifdef DEBUG_BUILD
		if (!ItemImg.GetTexture()) ThrowError("couldn't load item with file path \"", path, "\"");
#endif
		//final bool arg is to make sure we aren't subscribing the late update in two different places.
		auto data = Text::TextData(IntVec2::GetOne() * Item::itemTextSize, static_cast<FVector2>(pos), message, true, false);
		Init(&data);
	}
	virtual ~Item() {

	}
	friend class Main;
};
class ShopItem {
public:
	ShopItem(int _price, const char *_name, const char* _path, const char* _description, IntVec2 _itemImgSize) : price(_price), name(_name), path(_path), itemImgSize(_itemImgSize) {
		description = new char[strlen(_description) + 1];
		strcpy(description, _description);
	}
	const inline char* GetDescription(void) const {
		return description;
	}
	const inline char* GetName(void) const {
		return name;
	}
protected:
	virtual void OnPurchase(void);
	inline void AppendMessage(const char* append) {
		char* newMessage = new char[strlen(description) + strlen(append) + 1];
		strcpy(newMessage, description);
		strcat(newMessage, append);
		delete description;
		description = newMessage;
	}
private:
	const inline char* GetTexPath(void) const {
		return path;
	}
	const inline IntVec2 GetSize(void) const {
		return itemImgSize;
	}
	int price;
	const char* name;
	const char* path;
	char* description;
	IntVec2 itemImgSize;
	friend class Shop;
};
class BloodSword final : public ShopItem {
private:
	void OnPurchase(void) override;
	float damageIncrease;
public:
	BloodSword(int price = 10, float _damageIncrease = .3f) : damageIncrease(_damageIncrease), ShopItem(price, "blood sword", "blood sword", "upgrades base \ndamage by ", IntVec2(60, 60)) {
		std::string percentDamage = std::format("{:.1f}", damageIncrease * 100.f);
		AppendMessage((percentDamage + "%.").c_str());
	}
};
class SpiderItem final : public ShopItem {
public:
	typedef Node<std::tuple<RigidBody*, RigidBody*>> tetherList;
private:
	static bool bEffectActive;
	static float speedIncrease;
	static float tetherChance;
	static float newSpeedIncrease;
	static float newTetherChance;
	static RigidBody* lastEnemyAttacked;
	static tetherList* tetheredEnemies;
	void OnPurchase(void) override;
	void Update(void);
	Node<std::function<void(void)>>* updateNode;
public:
	static void OnAttack(Collision*);
	static void CheckEnemyDeath(RigidBody*);
	static inline bool GetEffectActive(void) {
		return bEffectActive;
	}
public:
	SpiderItem(int price = 10, float _speedIncrease = 450.f, float _tetherChance = 1.f) : ShopItem(price, "power of the spider", "spider powerup", "upgrades speed by ", IntVec2(60, 60)) {
		newSpeedIncrease = _speedIncrease;
		newTetherChance = _tetherChance;
		std::string speedUpgrade = std::format("{:.1f} and has a\n{:.1f}% chance to tether\nenemies together", newSpeedIncrease * Main::speed_display_multiplier, newTetherChance * 100.f);
		AppendMessage(speedUpgrade.c_str());
		updateNode = (Main::Updates += [this]() { Update(); });
	}
};
class GiftFromGods final : public ShopItem {
private:
	void OnPurchase(void) override;
	float knockbackIncrease;
	float attackSpeedIncrease;
public:
	GiftFromGods(int price = 10, float _knockBackIncrease = 400.f, float _attackSpeedIncrease = .1f) : knockbackIncrease(_knockBackIncrease), attackSpeedIncrease(_attackSpeedIncrease), ShopItem(price, "a gift from the gods", "gift from gods", "improves knockback by ", IntVec2(75, 75)) {
		std::string appendStr = std::format("{:.1f}\nand attack speed\nby {:.1f}.", knockbackIncrease * Main::knockback_display_multiplier, attackSpeedIncrease);
		AppendMessage(appendStr.c_str());
	}
};
class MaxHealthAdd final : public Item {
private:
	void OnSelect(void);
	float healthIncrease;
public:
	MaxHealthAdd(int index) : healthIncrease(.04f), Item(index, "main/heart/heart", "increase max\nhealth by 4%", IntVec2(11 * 4, 9 * 4)) {
		SetOnSelect([this]() {OnSelect(); });
	}
};
class Coin final : public Item {
private:
	void OnSelect(void);
	int numCoins;
	inline void SetCoins(int newNumCoins) {
		numCoins = newNumCoins;
	}
public:
	Coin(int index, int _numCoins = 20) : numCoins(_numCoins), Item(index, "main/coin/coin", "Gives player\n 20 coins", IntVec2(9 * 4, 9 * 4)) {
		SetOnSelect([this]() {OnSelect(); });
	}
};
class PickupRange final : public Item {
private:
	void OnSelect(void);
	float pickupIncrease;
public:
	PickupRange(int index) : pickupIncrease(.3f), Item(index, "increase_pickup_range", "increase pickup\nrange by 30%", IntVec2(11 * 4, 11 * 4)) {
		SetOnSelect([this]() {OnSelect(); });
	}
};
class HealthRegenIncrease final : public Item {
private:
	void OnSelect(void);
	float healthRegenIncrease;
public:
	HealthRegenIncrease(int index) : healthRegenIncrease(1.f), Item(index, "health_regen_increase", "increase regen\nby 1 h/p/s", IntVec2(11 * 4, 11 * 4)) {
		SetOnSelect([this]() {OnSelect(); });
	}
};
class EnemyTurner final : public Item {
private:
	void LateUpdate(void) override;
	static const std::string startPath;
	static const char *endPath;
	static const std::string fullPath;
	static constexpr int num_projectiles = 3;
public:
	EnemyTurner(int index) : Item(index, fullPath.c_str(), "turns enemies\nagainst one another", IntVec2(32 * 2, 32 * 2)) {
		SetOnSelect([]()-> void {
			new PlayerProjectile(startPath, endPath, num_projectiles);
			});
	}
};
class Poison final : public Item {
private:
	void LateUpdate(void) override;
	static const std::string startPath;
	static const char *endPath;
	static const std::string fullPath;
	static constexpr int num_projectiles = 6;
public:
	static constexpr int damageFrameWait = 60;
	static constexpr float damageAmount = .3f;
	Poison(int index) : Item(index, fullPath.c_str(), "poisons       \nenemies       ", IntVec2(32 * 2, 32 * 2)) {
		SetOnSelect([]()-> void {
			new PlayerProjectile(startPath, endPath, num_projectiles, Main::Tag::poison, 64);
			});
	}
};
class Insignia : public Item {
	std::string startPath;
	const char* endPath;
	float noEffectTime;
	float effectTime;
	float damageAmount;
	int effectTag;
	float effectSizeDilation;
	float effectDilationSpeed;
	float effectDistSqrd;
	IntVec2 effectSize;
	static constexpr const char* defaultPreviewPath = "whirlpool/whirlpool_preview";
	static constexpr const char* defaultStartPath = "whirlpool";
public:
	Insignia(int index, std::string _startPath = defaultStartPath, const char* _endPath = "whirlpool", std::string previewPath = defaultPreviewPath, const char* tooltip = "pulls in enemies\nand damages them periodically", float _noEffectTime = 3.f, float _effectTime = 1.f, float _damageAmount = .3f, int _effectTag = Main::Tag::whirlPool, float _effectSizeDilation = 50.f, float _effectDilationSpeed = 10.f, float _effectDistSqrd = 19000.f, IntVec2 _effectSize = IntVec2::GetOne() * 170, IntVec2 previewSize = IntVec2::GetOne() * 64) : startPath(_startPath), endPath(_endPath), noEffectTime(_noEffectTime), effectTime(_effectTime), damageAmount(_damageAmount), effectTag(_effectTag), effectSizeDilation(_effectSizeDilation), effectDilationSpeed(_effectDilationSpeed), effectDistSqrd(_effectDistSqrd), effectSize(_effectSize), Item(index, previewPath.c_str(), tooltip, previewSize) {
		SetOnSelect([this]()-> void {
			auto data = SubRBData(startPath, { endPath }, Physics::DefaultSquareVerticesVec, Player::GetPosition(), effectSize, SDL_Point(), FVector2::Zero, effectSize * -.5f, effectTag, true, nullptr, std::unordered_map<std::string, std::variant<FVector2, FVector2*>>(), std::unordered_map<std::string, bool>(), FVector2::Zero, .0f, 1.f, true, true, {Main::empty_cc});
			new InsigniaEquipped(&data, noEffectTime, effectTime, damageAmount, effectSizeDilation, effectDilationSpeed, effectDistSqrd);
			});
	}
	friend class InsigniaEquipped;
};