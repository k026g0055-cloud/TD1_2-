#include "Title.h"

void Title::LoadResources() {
	backgroundTextuer_ = Novice::LoadTexture("./Resources/Images/Title.png");
	modeTexture_ = Novice::LoadTexture("./Resources/Images/SelectMode.png");
	menuTextures_[SELECT_TUTORIAL] =
		Novice::LoadTexture("./Resources/Images/PinkMap.png");
}

void Title::Initialize()
{
	state_ = MAIN_MENU;
	selectedMode_ = QTE_BEGINNER;


	selectMenu_ = SELECT_START;
	isTutorial_ = false;
	isStart_ = false;
	isExit_ = false;
}

void Title::UpdateMainMenu(
	const InputManager& input,
	SoundManager& sound)
{
	// 上入力
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP) ||
		input.IsKeyTrigger(DIK_W))
	{
		sound.PlaySE(SE_SELECT);

		switch (selectMenu_)
		{
		case SELECT_START:
			selectMenu_ = SELECT_EXIT;
			break;

		case SELECT_TUTORIAL:
			selectMenu_ = SELECT_START;
			break;

		case SELECT_EXIT:
			selectMenu_ = SELECT_TUTORIAL;
			break;
		}
	}

	// 下入力
	else if (input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN) ||
		input.IsKeyTrigger(DIK_S))
	{
		sound.PlaySE(SE_SELECT);

		switch (selectMenu_)
		{
		case SELECT_START:
			selectMenu_ = SELECT_TUTORIAL;
			break;

		case SELECT_TUTORIAL:
			selectMenu_ = SELECT_EXIT;
			break;

		case SELECT_EXIT:
			selectMenu_ = SELECT_START;
			break;
		}
	}

	// 決定入力
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_A) ||
		input.IsKeyTrigger(DIK_SPACE))
	{
		sound.PlaySE(SE_DECISION);

		switch (selectMenu_)
		{
		case SELECT_START:
			state_ = MODE_SELECT;
			break;

		case SELECT_TUTORIAL:
			isTutorial_ = true;
			break;

		case SELECT_EXIT:
			isExit_ = true;
			break;
		}
	}
}

void Title::Update(
	const InputManager& input,
	SoundManager& sound)
{
	switch (state_)
	{
	case MAIN_MENU:
		UpdateMainMenu(input, sound);
		break;

	case MODE_SELECT:
		UpdateModeSelect(input, sound);
		break;
	}
}





void Title::UpdateModeSelect(
	const InputManager& input,
	SoundManager& sound)
{
	// 初心者を選択
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP) ||
		input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_LEFT) ||
		input.IsKeyTrigger(DIK_UP) ||
		input.IsKeyTrigger(DIK_W) ||
		input.IsKeyTrigger(DIK_A))
	{
		if (selectedMode_ != QTE_BEGINNER)
		{
			selectedMode_ = QTE_BEGINNER;
			sound.PlaySE(SE_SELECT);
		}
	}

	// 上級者を選択
	else if (input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN) ||
		input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_RIGHT) ||
		input.IsKeyTrigger(DIK_DOWN) ||
		input.IsKeyTrigger(DIK_S) ||
		input.IsKeyTrigger(DIK_D))
	{
		if (selectedMode_ != QTE_ADVANCED)
		{
			selectedMode_ = QTE_ADVANCED;
			sound.PlaySE(SE_SELECT);
		}
	}

	// 決定入力
	else if (input.IsButtonTrigger(XINPUT_GAMEPAD_A) ||
		input.IsKeyTrigger(DIK_SPACE))
	{
		sound.PlaySE(SE_DECISION);
		isStart_ = true;
	}

	// 戻る入力
	else if (input.IsButtonTrigger(XINPUT_GAMEPAD_B) ||
		input.IsKeyTrigger(DIK_ESCAPE))
	{
		sound.PlaySE(SE_CANCEL);
		state_ = MAIN_MENU;
	}
}

void Title::DrawMainMenu() const
{
	int cursorY = 363;

	switch (selectMenu_)
	{
	case SELECT_START:
		cursorY = 363;
		break;

	case SELECT_TUTORIAL:
		cursorY = 435;
		break;

	case SELECT_EXIT:
		cursorY = 511;
		break;
	}

	Novice::DrawBox(
		105, cursorY,
		10, 10,
		0.0f, WHITE, kFillModeSolid
	);
}

void Title::DrawModeSelect() const
{
	const int cursorY =
		selectedMode_ == QTE_BEGINNER ? 232 : 600;

	Novice::DrawBox(
		288, cursorY,
		16, 16,
		0.0f, WHITE, kFillModeSolid
	);
}




void Title::Draw() const
{
	if (state_ == MODE_SELECT && modeTexture_ >= 0) {
		Novice::DrawSprite(0, 0, modeTexture_, 1.0f, 1.0f, 0.0f, WHITE);
	} else if (backgroundTextuer_ >= 0) {
		Novice::DrawSprite(0, 0, backgroundTextuer_, 1.0f, 1.0f, 0.0f, WHITE);
	}
	switch (state_)
	{
	case MAIN_MENU:
		DrawMainMenu();
		break;

	case MODE_SELECT:
		DrawModeSelect();
		break;
	}
}

void Title::DrawTutorialBackground() const
{
	const int texture = menuTextures_[SELECT_TUTORIAL];
	if (texture >= 0) {
		Novice::DrawSprite(0, 0, texture, 1.0f, 1.0f, 0.0f, WHITE);
	}
}

bool Title::isTutorial()const
{
	return isTutorial_;
}

bool Title::isStart()const
{
	return isStart_;
}

bool Title::isExit()const
{
	return isExit_;
}

QTEMode Title::GetMode()const
{
	return selectedMode_;
}