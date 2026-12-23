#pragma once
#include "SDL_ttf.h"
#include "physics.hpp"
#include "Item.hpp"
//instance, singleton
class Shop final {
private:
	static constexpr FVector2 shop_ui_start_divisor = FVector2(1920.f, 1080.f);
	static constexpr MouseBounds cross_exit_bounds = MouseBounds{
		.min = {126, 2},
		.max = {255, 120},
	};
	static constexpr float shopScale = 3.f;
	static constexpr float player_prompt_dst_sqr = 69000.f;
	static constexpr float confirm_button_jiggle = 17.f;
	static constexpr float confirm_button_sin_scale = 23.f;
	static constexpr float confirm_button_size_dilation_add = .3f;
	static constexpr float purchase_attempt_max_time = .4f;
	static constexpr int enter_shop_key = SDL_SCANCODE_E;
	static constexpr int num_tabs = 4;
	static constexpr int num_button_slots = 2;
	static constexpr int num_item_col = 5;
	static constexpr int num_item_row = 3;
	static constexpr int cancel_button_index = 0;
	static constexpr int confirm_button_index = 1;
	static constexpr const char* item_icons_path = "UI/item icons";
	static constexpr const char* shop_ui_path = "UI/shop";
	//the number of shop items per item page
	static constexpr int num_shop_items = num_item_col * num_item_row;
	static const tuple<float, float, float> shopRenderDrawColor;
	typedef ShopItem* shopItemBucket;
	ShopItem** shopItems[num_tabs];
	//text, size, position
	static const std::tuple<std::string, FVector2, FVector2> tabDatas[];
	int currentTabIndex;
	int currentButtonIndex;
	std::string promptMessage;
	Node<std::function<void(void)>>* pauseUpdateNode;
	Node<Entity*>* backgroundNode;
	Node<Entity*>* foregroundNode;
	Node<Entity*>* backDropUINode;
	Node<Entity*>* crossUINode;
	Node<Entity*>* tabUINode;
	Node<Entity*>* selectedButtonUINode;
	Node<Entity*>* itemUINode;
	Node<Entity*>* buttonUINode;
	Node<Entity*>* cellUINode;
	Node<Entity*>* shopItemNodes[num_shop_items];
	Entity* foregroundEnt;
	Entity* tabUIEnt;
	Entity *buttonUIEnt;
	Entity* itemUIEnt;
	Timer purchaseAttemptTime;
	IntVec2 selectedItemCellPos;
	FVector2 shop_ui_scale = FVector2(1920.f, 1080.f);
	void Update(void);
	inline bool GetShopKey(void) {
		return Main::KeyPressed(enter_shop_key);
	}
	void PauseUpdate(void);
	void DestroyPrompt(void);
	struct TextUI {
	public:
		Text::TextData data;
		Text* text = nullptr;
	};
	void DestroyText(TextUI&);
	ShopItem* GetSelectedShopItem(void);
	void InitShopData(TextUI *textUI, IntVec2 size, IntVec2 offset, std::string message);
	void CreateShopText(TextUI &textUI);
	Node<Entity *> *CreateShopUINode(const char *, CCList, FVector2 offset, IntVec2 size);
	void SetHorizontalDifference(Entity* entity, IntVec2 offset, IntVec2 size, int index, int difference);
	void SetHorizontalDifference(Entity* entity, IntVec2 offset, IntVec2 size, IntVec2 cellPosition, IntVec2 difference);
	void SetButtonDifference(void);
	void RenderItemPage(void);
	void DestroyCross(void);
	const inline IntVec2 GetTabTextSize(FVector2 scale) const {
		return static_cast<FVector2>(IntVec2(shopTabSize)) * shopTabTextScale * scale;
	}
	Text* promptText;
	TextUI shopTitle = TextUI{
		.data = Text::TextData(
			IntVec2(270, 145),
			IntVec2(930, 155),
			"Shop"
			),
	};
	TextUI itemNameText = TextUI{
		.data = Text::TextData(
			IntVec2(200, 45),
			IntVec2(1650, 270),
			"broken"
			),
	};
	TextUI itemDescText = TextUI{
		.data = Text::TextData(
			IntVec2(385, 150),
			IntVec2(1672, 541),
			"broken"
			),

	};
	TextUI tabText;
	TextUI confirmButtonText = TextUI{
		.data = Text::TextData(
			IntVec2(110, 45),
			IntVec2(1062, 896),
			"Confirm"
			),

	};
	TextUI cancelButtonText;
	static constexpr IntVec2 promptSize = IntVec2(315, 40);
	static constexpr IntVec2 shopSize = IntVec2(207 * shopScale, 183 * shopScale);
	static constexpr float backDropScale = 3.9f;
	static constexpr IntVec2 shopTabSize = IntVec2(32 * backDropScale, 23 * backDropScale);
	static constexpr IntVec2 buttonSize = IntVec2(64.f * backDropScale, 27.f * backDropScale);
	static constexpr IntVec2 selectedItemSize = IntVec2(34.f * backDropScale, 34.f * backDropScale);
	static constexpr IntVec2 buttonDenyDifference = IntVec2(-.5f * buttonSize.x, -.5f * buttonSize.y);
	static constexpr FVector2 shopTabTextScale = FVector2(.7f, .55f);
	static constexpr SDL_Color shopFontColor = SDL_Color(156, 136, 118, 255);
	static constexpr IntVec2 backDropSize = IntVec2(404 * backDropScale, 256 * backDropScale);
	static constexpr IntVec2 crossSize = IntVec2(10 * backDropScale, 10 * backDropScale);
	static constexpr FVector2 backDropOffset = FVector2(.0f, -70.0f);
	static constexpr FVector2 crossOffset = FVector2(-704.f, -485.0f);
	static constexpr FVector2 shopFrontOffset = FVector2(.0f, 165.f);
	static FVector2 ShopOffset;
	static IntVec2 promptOffset;
	static IntVec2 shopTabOffset;
	static IntVec2 selectedButtonOffset;
	static IntVec2 selectedItemOffset;
	static IntVec2 buttonOffset;
	static IntVec2 shopTabTextOffset;
	static FVector2 firstItemOffset;
	static FVector2 itemDifference;
	static int shopTabDifference;
	static int buttonDifference;
	Text::TextData promptData;
	~Shop(void);
public:
	Shop(void);
	friend class Environment;
};