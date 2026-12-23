#include "shop.hpp"
#include "Environment.hpp"
#include "player.hpp"
#include "Item.hpp"
FVector2 Shop::ShopOffset = FVector2(-351.f, .0f);
IntVec2 Shop::promptOffset = IntVec2(-10, -35);
IntVec2 Shop::shopTabOffset = IntVec2(-191.f + ShopOffset.x, -271.99f + ShopOffset.y);
IntVec2 Shop::selectedButtonOffset = IntVec2(-133.f + ShopOffset.x, 306.f + ShopOffset.y);
IntVec2 Shop::selectedItemOffset = IntVec2(-249.f + ShopOffset.x, -136.f + ShopOffset.y);
IntVec2 Shop::buttonOffset = IntVec2(-133.f + ShopOffset.x, 290.f + ShopOffset.y);
IntVec2 Shop::shopTabTextOffset = IntVec2(20.f, 37.f);
FVector2 Shop::firstItemOffset = FVector2(-245.f + ShopOffset.x, -120.f + ShopOffset.y);
FVector2 Shop::itemDifference = FVector2(125.f, 125.f);
int Shop::shopTabDifference = 129;
int Shop::buttonDifference = 270;
const std::tuple<std::string, FVector2, FVector2> Shop::tabDatas[num_tabs] = { {std::string("weapons"), FVector2(1.f, .75f), FVector2(.0f, 5.f)}, {std::string("buffs"), FVector2::One, FVector2::Zero}, {std::string("armor"), FVector2::One, FVector2::Zero}, {std::string("equip"), FVector2::One, FVector2::Zero}};
const std::tuple<float, float, float> Shop::shopRenderDrawColor = { .0f, .0f, .0f };
void Shop::InitShopData(TextUI *textUI, IntVec2 size, IntVec2 offset, std::string message) {
	textUI->data = Text::TextData(size, Main::halfDisplaySizeI + offset, message, true, true, shopFontColor);
}
void Shop::CreateShopText(TextUI& textUI) {
	auto& data = textUI.data;
	data.SetIsPauseText(true);
	data.SetSubLateUpdate(true);
	data.SetColor(shopFontColor);
	textUI.data.position = IntVec2(static_cast<FVector2>(textUI.data.position) * shop_ui_scale + ShopOffset);
	textUI.text = new Text(&textUI.data);
}
Shop::Shop(void) {
	shop_ui_scale = Main::DisplaySize / shop_ui_start_divisor;

	buttonDifference = 270 * shop_ui_scale.x;
	cancelButtonText = TextUI{
		.data = Text::TextData(
			IntVec2(110, 45),
			IntVec2(1062, 896) - IntVec2::GetRight() * buttonDifference,
			"Cancel"
		),
	};
	ShopOffset = FVector2(-351.f, .0f);
	promptOffset = IntVec2(-10, -35);
	shopTabOffset = IntVec2(-191.f + ShopOffset.x, -271.99f + ShopOffset.y);
	selectedButtonOffset = IntVec2(-133.f + ShopOffset.x, 306.f + ShopOffset.y);
	selectedItemOffset = IntVec2(-249.f + ShopOffset.x, -136.f + ShopOffset.y);
	buttonOffset = IntVec2(-133.f + ShopOffset.x, 290.f + ShopOffset.y);
	shopTabTextOffset = IntVec2(20.f, 37.f);
	firstItemOffset = FVector2(-245.f + ShopOffset.x, -120.f + ShopOffset.y);
	itemDifference = FVector2(125.f, 125.f);
	shopTabDifference = 129 * shop_ui_scale.x;
	auto randExtentInput = Environment::GetRandExtentInput();
	auto startPos = Environment::RandOffScreenPos(randExtentInput == IntVec2::Zero ? IntVec2::One : randExtentInput) - FVector2(static_cast<IntVec2>(shopSize)) * .5f;
	backgroundNode = Physics::SubStandaloneEnt(Entity::MakeEntity("shop", { "shop_background" }, FVector2::Zero, shopSize, true, Main::RenderType::renderUnder, startPos));
	foregroundNode = Physics::SubStandaloneEnt(Entity::MakeEntity("shop", { "shop_foreground" }, FVector2::Zero, shopSize, true, Main::RenderType::normal, startPos));
	foregroundEnt = foregroundNode->value;
	if (!promptMessage.empty()) return;
	//have to assign the prompt message in the constructor instead of at compile time to make sure Main::scancode_to_char is initialized first.
	promptMessage = std::string("Press ") + Main::GetScancodeCharacter(enter_shop_key) + " to enter shop.";
	promptData = Text::TextData(promptSize, Main::halfDisplaySizeI + promptOffset, promptMessage);
	auto initTabData = tabDatas[0];
	InitShopData(&tabText, GetTabTextSize(std::get<1>(initTabData)), shopTabOffset + shopTabTextOffset, std::get<std::string>(initTabData));
	promptText = nullptr;
	backDropUINode = nullptr;
	pauseUpdateNode = nullptr;
	promptMessage = std::string();
	currentTabIndex = 0;
	for (int i = 0; i < num_tabs; i++) {
		shopItems[i] = new shopItemBucket[num_shop_items]();
	}
	shopItems[0][0] = new BloodSword();
	shopItems[0][1] = new GiftFromGods();
	shopItems[0][2] = new SpiderItem();
	currentButtonIndex = 1;
	selectedItemCellPos = IntVec2::Zero;
}
void Shop::DestroyPrompt(void) {
	if (!promptText) return;
	delete promptText;
	promptText = nullptr;
}
void Shop::DestroyCross(void) {
	if (!crossUINode) return;
	Physics::UnsubStandaloneEnt(crossUINode);
	crossUINode = nullptr;
}
void Shop::DestroyText(TextUI &text) {
	if (!text.text) return;
	delete text.text;
	text.text = nullptr;
}
Shop::~Shop(void) {
	Environment::OnShopDestroy();
	Physics::UnsubStandaloneEnt(backgroundNode);
	Physics::UnsubStandaloneEnt(foregroundNode);
	if (backDropUINode) {
		Physics::UnsubStandaloneEnt(backDropUINode);
		backDropUINode = nullptr;
		DestroyCross();
		Physics::UnsubStandaloneEnt(tabUINode);
		if (buttonUINode) Physics::UnsubStandaloneEnt(buttonUINode);
		DestroyText(tabText);
		DestroyText(confirmButtonText);
		DestroyText(cancelButtonText);
		for (int i = 0; i < num_shop_items; i++) {
			if (!shopItemNodes[i]) continue;
			Physics::UnsubStandaloneEnt(shopItemNodes[i]);
		}
	}
	if (itemNameText.text) {
		DestroyText(itemDescText);
		DestroyText(itemNameText);
	}
	if (itemUINode) {
		Physics::UnsubStandaloneEnt(itemUINode);
		itemUINode = nullptr;
	}
	DestroyPrompt();
	if (!pauseUpdateNode) return;
	Main::PauseUpdates -= pauseUpdateNode;
	pauseUpdateNode = nullptr;
	DestroyText(shopTitle);
}
Node<Entity*>* Shop::CreateShopUINode(const char* basePaths, CCList animPaths, FVector2 offset, IntVec2 size) {
	size = static_cast<FVector2>(size) * shop_ui_scale;
	offset *= shop_ui_scale;
	return Physics::SubStandaloneEnt(Entity::MakeEntity(basePaths, animPaths, size * -.5f + offset, size, false, Main::RenderType::renderWhenPaused), true);
}
void Shop::SetHorizontalDifference(Entity* entity, IntVec2 offset, IntVec2 size, int index, int difference) {
	size *= shop_ui_scale;
	offset *= shop_ui_scale;
	entity->SetRectPosition(offset + size / -2 + Main::defaultPlrPos + IntVec2::GetRight() * index * difference);
}
void Shop::SetHorizontalDifference(Entity* entity, IntVec2 offset, IntVec2 size, IntVec2 cellPosition, IntVec2 difference) {
	size *= shop_ui_scale;
	offset *= shop_ui_scale;
	entity->SetRectPosition(offset + size / -2 + Main::defaultPlrPos + cellPosition * difference);
}
void Shop::SetButtonDifference(void) {
	static_cast<IntVec2>(buttonSize) *= shop_ui_scale;
	static_cast<IntVec2>(selectedButtonOffset) *= shop_ui_scale;
	SetHorizontalDifference(buttonUIEnt, selectedButtonOffset, buttonSize, currentButtonIndex, buttonDifference);
}
//scraps all existing shop items in the page and re-instantiates every shop item entity.
void Shop::RenderItemPage(void) {
	for (int i = 0; i < num_shop_items; i++) {
		auto currentItem = shopItems[currentTabIndex][i];
		auto x = i % num_item_col;
		auto y = i / num_item_col;
		if (shopItemNodes[i]) {
			Physics::UnsubStandaloneEnt(shopItemNodes[i]);
		}
		if (!currentItem) {
			shopItemNodes[i] = nullptr;
			continue;
		}
		shopItemNodes[i] = CreateShopUINode(item_icons_path, { currentItem->GetTexPath() }, static_cast<FVector2>(firstItemOffset) + static_cast<FVector2>(itemDifference) * FVector2(x, y), currentItem->GetSize());
	}
}
ShopItem *Shop::GetSelectedShopItem(void) {
	return shopItems[currentTabIndex][selectedItemCellPos.x + selectedItemCellPos.y * num_item_col];
}
void Shop::PauseUpdate(void) {
	bool initialUpdate = !backDropUINode;
	Main::rawMousePosition.PrintVec();
	if (initialUpdate) {
		backDropUINode = CreateShopUINode(shop_ui_path, { "shop UI" }, backDropOffset, backDropSize);
		tabUINode = CreateShopUINode(shop_ui_path, { "selected tab" }, static_cast<IntVec2>(shopTabOffset), shopTabSize);
		CreateShopText(shopTitle);
		CreateShopText(tabText);
		CreateShopText(confirmButtonText);
		CreateShopText(cancelButtonText);
		tabUIEnt = tabUINode->value;
	}
	if (!itemUINode) {
		currentTabIndex = std::clamp(currentTabIndex + Main::iInputVecOnFrame.x, 0, num_tabs - 1);
		SetHorizontalDifference(tabUIEnt, shopTabOffset, shopTabSize, currentTabIndex, shopTabDifference);
		auto currentTabData = tabDatas[currentTabIndex];
		tabText.text->SetText(std::get<std::string>(currentTabData), GetTabTextSize(std::get<1>(currentTabData)));
		tabText.text->SetPosition(tabUIEnt->GetRectPosition() + shopTabTextOffset + std::get<2>(currentTabData));
	}
	if (Main::iInputVecOnFrame.x || initialUpdate) {
		RenderItemPage();
	}
//#define TEMP_CODE
#ifdef TEMP_CODE
	static int temp4 = 0;
	temp4++;
	IntVec2 temp = IntVec2(-Main::KeyHeld(SDL_SCANCODE_J) + Main::KeyHeld(SDL_SCANCODE_L), Main::KeyHeld(SDL_SCANCODE_K) - Main::KeyHeld(SDL_SCANCODE_I)) * 2;
	static IntVec2 temp2 = IntVec2::Zero;
	constexpr int temp3 = 4;
	if ((temp4 & (temp3 - 1)) == 0) temp2 += temp;
	auto temp5 = itemDescText;
	if (temp5.text) temp5.text->SetPosition(temp5.data.position + temp2 - temp5.data.GetSize() * .5f);
#endif
	auto pressEnterOnFrame = Main::KeyPressed(SDL_SCANCODE_RETURN);
	auto mouseHoverCross = Physics::PointInBounds(Main::rawMousePosition, cross_exit_bounds);
	if (mouseHoverCross) {
		if (!crossUINode) crossUINode = CreateShopUINode(shop_ui_path, { "cross" }, crossOffset, crossSize);
	}
	else DestroyCross();
	if (!itemUINode) {
		if (pressEnterOnFrame) {
			tabUIEnt->SetSize(IntVec2::Zero);
			itemUINode = CreateShopUINode(shop_ui_path, { "selected item" }, static_cast<IntVec2>(selectedItemOffset), selectedItemSize);
			itemUIEnt = itemUINode->value;
			RenderItemPage();
		}
	}
	else {
		if (!buttonUINode) {
			if (Main::iInputVecOnFrame.x || Main::iInputVecOnFrame.y || !itemNameText.text) {
				selectedItemCellPos = IntVec2::Clamp(selectedItemCellPos + IntVec2(Main::iInputVecOnFrame.x, Main::iInputVecOnFrame.y), IntVec2::Zero, IntVec2(num_item_col, num_item_row) - IntVec2::GetOne());
				auto selectedItem = GetSelectedShopItem();
				const char *selectedName = Main::empty_cc;
				const char *selectedDesc = Main::empty_cc;
				if (selectedItem) {
					selectedName = selectedItem->GetName();
					selectedDesc = selectedItem->GetDescription();
				}
				if (!itemNameText.text) {
					itemNameText.data.SetText(selectedName);
					itemDescText.data.SetText(selectedDesc);
					CreateShopText(itemNameText);
					CreateShopText(itemDescText);
				}
				else {
					itemNameText.text->SetText(selectedName);
					itemDescText.text->SetText(selectedDesc);
				}
			}
			SetHorizontalDifference(itemUIEnt, selectedItemOffset, selectedItemSize, selectedItemCellPos, itemDifference);
			if (pressEnterOnFrame && GetSelectedShopItem() != nullptr) {
				itemUIEnt->SetSize(IntVec2::Zero);
				buttonUINode = CreateShopUINode(shop_ui_path, { "selected button" }, static_cast<IntVec2>(selectedButtonOffset), buttonSize);
				buttonUIEnt = buttonUINode->value;
				SetButtonDifference();
			}
		}
		else {
			currentButtonIndex = std::clamp(currentButtonIndex + Main::iInputVecOnFrame.x, 0, num_button_slots - 1);
			SetButtonDifference();
			if (pressEnterOnFrame) {
				if (currentButtonIndex == confirm_button_index) {
					auto currentShopItem = GetSelectedShopItem();
					if (Player::GetCoins() >= currentShopItem->price) {
						currentShopItem->OnPurchase();
						goto resume;
					}
					purchaseAttemptTime.Reset(.0f, false);
				}
				else {
					Physics::UnsubStandaloneEnt(buttonUINode);
					buttonUINode = nullptr;
					itemUIEnt->SetSize(selectedItemSize);
				}
			}
			if (buttonUINode) {
				auto denyEffectTime = confirm_button_size_dilation_add - (std::min(purchaseAttemptTime.GetElapsedSeconds(), purchase_attempt_max_time) / purchase_attempt_max_time) * confirm_button_size_dilation_add;
				buttonUIEnt->SetSize(buttonSize * (1.f + denyEffectTime));
				SetButtonDifference();
				buttonUIEnt->SetRectPosition(buttonUIEnt->GetRectPosition() + buttonDenyDifference * denyEffectTime + IntVec2(std::sinf(denyEffectTime / confirm_button_size_dilation_add * confirm_button_sin_scale) * confirm_button_jiggle, .0f));
			}
		}
	}
	if (!GetShopKey() && !Main::KeyPressed(SDL_SCANCODE_ESCAPE) && (!mouseHoverCross || !Main::leftClickOnFrame)) return;
resume:
	Main::SetPauseState(false);
	delete this;
}
void Shop::Update(void) {
	if ((Player::GetPosition() - (static_cast<FVector2>(foregroundEnt->GetRenderOffset()) + FVector2(static_cast<IntVec2>(shopSize)) * .5f + shopFrontOffset)).SqrMagnitude() < player_prompt_dst_sqr) {
		if (!promptText) promptText = new Text(&promptData);
		if (GetShopKey()) {
#ifdef DEBUG_BUILD
			if (Main::IsPaused()) throw new exception("timescale was zero when e was pressed");
#endif
			Main::SetBackgroundColor(shopRenderDrawColor);
			Main::SetPauseState(true);
			pauseUpdateNode = (Main::PauseUpdates += [this]() {PauseUpdate();});
		}
		return;
	}
	DestroyPrompt();
}