#include "Title.h"

void Title::Initialize()
{
	selectMenu_ = SELECT_TUTORIAL;
	isTutorial_ = false;
	isStart_ = false;
	isExit_ = false;
}

void Title::Update(const InputManager& input)
{
	// 上入力
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP) ||
		input.IsKeyTrigger(DIK_W))
	{
		switch (selectMenu_)
		{
		case SELECT_TUTORIAL:
			selectMenu_ = SELECT_EXIT;
			break;

		case SELECT_START:
			selectMenu_ = SELECT_TUTORIAL;
			break;

		case SELECT_EXIT:
			selectMenu_ = SELECT_START;
			break;
		}
	}

	// 下入力
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN) ||
		input.IsKeyTrigger(DIK_S))
	{
		switch (selectMenu_)
		{
		case SELECT_TUTORIAL:
			selectMenu_ = SELECT_START;
			break;

		case SELECT_START:
			selectMenu_ = SELECT_EXIT;
			break;

		case SELECT_EXIT:
			selectMenu_ = SELECT_TUTORIAL;
			break;
		}
	}

	// 決定入力
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_A) ||
		input.IsKeyTrigger(DIK_SPACE))
	{
		switch (selectMenu_)
		{
		case SELECT_TUTORIAL:
			isTutorial_ = true;
			break;

		case SELECT_START:
			isStart_ = true;
			break;

		case SELECT_EXIT:
			isExit_ = true;
			break;
		}
	}
}

void Title::Draw() const
{
	int cursorY = 0;

	switch (selectMenu_)
	{
	case SELECT_TUTORIAL:
		cursorY = 300;
		break;

	case SELECT_START:
		cursorY = 350;
		break;

	case SELECT_EXIT:
		cursorY = 400;
		break;
	}

	Novice::DrawBox(
		580, cursorY,
		10, 10,
		0.0f, WHITE, kFillModeSolid
	);

	Novice::ScreenPrintf(600, 150, "GAME TITLE");

	Novice::ScreenPrintf(600, 300, "HOW TO PLAY");
	Novice::ScreenPrintf(600, 350, "GAME START");
	Novice::ScreenPrintf(600, 400, "EXIT");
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
QTEMode Title::GetMode() const
{
	return selectedMode_;
}