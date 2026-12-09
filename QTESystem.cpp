#include "QTESystem.h"

#include <Novice.h>
#include <Xinput.h>
#include <stdlib.h>
#include <stdio.h>
#define _USE_MATH_DEFINES
#include <math.h>
#include "GameSprites.h"

namespace {
	const GameSprites::Sprite* GetButtonSprite(QTECommand command, bool useKeyboardIcons) {
		switch (command) {
		case CMD_A: return useKeyboardIcons ? &GameSprites::keyK : &GameSprites::buttonA;
		case CMD_B: return useKeyboardIcons ? &GameSprites::keyL : &GameSprites::buttonB;
		case CMD_X: return useKeyboardIcons ? &GameSprites::keyJ : &GameSprites::buttonX;
		case CMD_Y: return useKeyboardIcons ? &GameSprites::keyI : &GameSprites::buttonY;
		default: return nullptr;
		}
	}
}

// 初期化
void QTESystem::Initialize()
{
	mode_ = QTE_BEGINNER;
	state_ = QTE_IDLE;

	currentSet_ = 0;
	currentCommand_ = 0;
	timer_.Reset();
	timeLimit_ = 180;

	damage_ = 0;

	stickHoldTimer_ = 0;
	commandTimer_ = 0;

	holdingDirection_ = CMD_NONE;
	confirmedDirection_ = CMD_NONE;
	previousDirection_ = CMD_NONE;

	for (int i = 0; i < kMaxSets; i++)
	{
		commandCounts_[i] = 0;

		for (int j = 0; j < kMaxCommands; j++)
		{
			commands_[i][j] = CMD_NONE;
		}
	}

}

// QTE開始
void QTESystem::Start(QTEMode mode)
{
	Initialize();

	mode_ = mode;
	state_ = QTE_PLAYING;

	SetupCommands();
}

// コマンド設定
void QTESystem::SetupCommands()
{
	if (mode_ == QTE_BEGINNER)
	{
		// 1セット目
		const QTECommand beginnerSet1[5][2] =
		{
			{ CMD_A, CMD_B },
			{ CMD_X, CMD_Y },
			{ CMD_B, CMD_Y },
			{ CMD_A, CMD_X },
			{ CMD_Y, CMD_A }
		};

		int pattern = rand() % 5;
		commandCounts_[0] = 2;

		for (int i = 0; i < commandCounts_[0]; i++)
		{
			// advancedSet1からcommands_にコピーする
			commands_[0][i] = beginnerSet1[pattern][i];
		}

		// 2セット目
		const QTECommand beginnerSet2[5][3] =
		{
			{ CMD_A, CMD_X, CMD_B },
			{ CMD_Y, CMD_B, CMD_X },
			{ CMD_X, CMD_A, CMD_Y },
			{ CMD_B, CMD_X, CMD_A },
			{ CMD_A, CMD_Y, CMD_B }
		};
		pattern = rand() % 5;
		commandCounts_[1] = 3;

		for (int i = 0; i < commandCounts_[1]; i++)
		{
			// advancedSet1からcommands_にコピーする
			commands_[1][i] = beginnerSet2[pattern][i];
		}

		// 3セット目
		const QTECommand beginnerSet3[5][4] =
		{
			{ CMD_A, CMD_Y, CMD_X, CMD_B },
			{ CMD_X, CMD_B, CMD_X, CMD_Y },
			{ CMD_Y, CMD_A, CMD_B, CMD_A },
			{ CMD_B, CMD_X, CMD_Y, CMD_X },
			{ CMD_A, CMD_A, CMD_Y, CMD_B }
		};
		pattern = rand() % 5;
		commandCounts_[2] = 4;

		for (int i = 0; i < commandCounts_[2]; i++)
		{
			// advancedSet1からcommands_にコピーする
			commands_[2][i] = beginnerSet3[pattern][i];
		}
	}
	else
	{
		// 1セット目
		const QTECommand advancedSet1[5][3] =
		{
			{ CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT },
			{ CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT },
			{ CMD_RIGHT, CMD_DOWN, CMD_DOWN_RIGHT },
			{ CMD_LEFT, CMD_DOWN, CMD_DOWN_LEFT },
			{ CMD_DOWN_LEFT, CMD_DOWN, CMD_DOWN_RIGHT }
		};

		int pattern = rand() % 5;
		commandCounts_[0] = 3;

		for (int i = 0; i < commandCounts_[0]; i++)
		{
			// advancedSet1からcommands_にコピーする
			commands_[0][i] = advancedSet1[pattern][i];
		}
		// 1セット目終了

		// 2セット目
		const QTECommand advancedSet2[5][5] =
		{
			{ CMD_LEFT, CMD_DOWN_LEFT, CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT },
			{ CMD_RIGHT, CMD_DOWN_RIGHT, CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT },
			{ CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT, CMD_DOWN, CMD_DOWN_RIGHT },
			{ CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT, CMD_DOWN, CMD_DOWN_LEFT },
			{ CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT, CMD_DOWN_LEFT, CMD_RIGHT }
		};

		pattern = rand() % 5;
		commandCounts_[1] = 5;

		for (int i = 0; i < commandCounts_[1]; i++)
		{
			commands_[1][i] = advancedSet2[pattern][i];
		}
		// 2セット目終了


		// 3セット目
		const QTECommand advancedSet3[5][6] =
		{
			{ CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT, CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT },
			{ CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT, CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT },
			{ CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT, CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT },
			{ CMD_RIGHT, CMD_DOWN, CMD_DOWN_RIGHT, CMD_DOWN, CMD_DOWN_RIGHT, CMD_RIGHT },
			{ CMD_LEFT, CMD_DOWN, CMD_DOWN_LEFT, CMD_DOWN, CMD_DOWN_LEFT, CMD_LEFT }
		};

		pattern = rand() % 5;
		commandCounts_[2] = 6;

		for (int i = 0; i < commandCounts_[2]; i++)
		{
			commands_[2][i] = advancedSet3[pattern][i];
		}
		//３　セット目終了
	}

	timeLimit_ = 600;
	timer_.Start(600);

}


// ボタン入力
QTECommand QTESystem::GetButtonInput(
	const InputManager& input) const
{
	if (input.IsButtonTrigger(XINPUT_GAMEPAD_A) ||
		input.IsKeyTrigger(DIK_K))
	{
		return CMD_A;
	}

	if (input.IsButtonTrigger(XINPUT_GAMEPAD_B) ||
		input.IsKeyTrigger(DIK_L))
	{
		return CMD_B;
	}

	if (input.IsButtonTrigger(XINPUT_GAMEPAD_X) ||
		input.IsKeyTrigger(DIK_J))
	{
		return CMD_X;
	}

	if (input.IsButtonTrigger(XINPUT_GAMEPAD_Y) ||
		input.IsKeyTrigger(DIK_I))
	{
		return CMD_Y;
	}

	return CMD_NONE;
}

// スティック入力

QTECommand QTESystem::GetStickInput(
	const InputManager& input)
{
	Vector2 stick = input.GetMoveDirection();

	QTECommand direction = CMD_NONE;

	float lengthSquared =
		stick.x * stick.x + stick.y * stick.y;

	if (lengthSquared >= 0.25f)
	{
		float x = stick.x;
		float y = stick.y;

		// 斜め方向
		if (x > 0.0f && y > 0.0f &&
			x > y * 0.3f && y > x * 0.3f)
		{
			direction = CMD_DOWN_RIGHT;
		}
		else if (x < 0.0f && y > 0.0f &&
			-x > y * 0.3f && y > -x * 0.3f)
		{
			direction = CMD_DOWN_LEFT;
		}
		else if (x > 0.0f && y < 0.0f &&
			x > -y * 0.3f && -y > x * 0.3f)
		{
			direction = CMD_UP_RIGHT;
		}
		else if (x < 0.0f && y < 0.0f &&
			-x > -y * 0.3f && -y > -x * 0.3f)
		{
			direction = CMD_UP_LEFT;
		}

		else if (x > 0.0f && x >= y && x >= -y)
		{
			direction = CMD_RIGHT;
		}
		else if (x < 0.0f && -x >= y && -x >= -y)
		{
			direction = CMD_LEFT;
		}
		else if (y > 0.0f)
		{
			direction = CMD_DOWN;
		}
		else
		{
			direction = CMD_UP;
		}
	}

	// ニュートラルならリセット
	if (direction == CMD_NONE)
	{
		holdingDirection_ = CMD_NONE;
		confirmedDirection_ = CMD_NONE;
		stickHoldTimer_ = 0;
		return CMD_NONE;
	}

	// 方向が変わったらカウントし直す
	if (direction != holdingDirection_)
	{
		holdingDirection_ = direction;
		stickHoldTimer_ = 0;
	}

	// 同じ方向を維持している間カウント
	stickHoldTimer_++;

	// 一定フレーム維持したら入力確定
	if (stickHoldTimer_ >= kStickHoldFrames)
	{
		// すでに確定済みの方向は繰り返さない
		if (direction != confirmedDirection_)
		{
			confirmedDirection_ = direction;
			return direction;
		}
	}

	return CMD_NONE;
}

// QTE更新
void QTESystem::Update(
	const InputManager& input,
	SoundManager& sound)
{
	useKeyboardIcons_ = !input.IsControllerConnected();

	if (state_ != QTE_PLAYING)
	{
		return;
	}

	timer_.Update();

	// 時間切れ
	if (timer_.IsFinished())
	{
		state_ = QTE_FAILED;

		// QTE失敗音
		sound.PlaySE(SE_QTE_FAILED);

		return;
	}

	QTECommand command = CMD_NONE;

	if (mode_ == QTE_BEGINNER)
	{
		command = GetButtonInput(input);
	}
	else
	{
		command = GetStickInput(input);
	}

	// コマンド入力猶予時間
	if (currentCommand_ > 0)
	{
		commandTimer_++;

		if (mode_ == QTE_BEGINNER)
		{
			if (commandTimer_ > kCommandBeginnerTimeLimit)
			{
				commandTimer_ = 0;
				currentCommand_ = 0;

				// 入力猶予時間切れ
				sound.PlaySE(SE_QTE_WRONG);
			}
		}
		else
		{
			if (commandTimer_ > kCommandAdvancedTimeLimit)
			{
				commandTimer_ = 0;
				currentCommand_ = 0;

				// 入力猶予時間切れ
				sound.PlaySE(SE_QTE_WRONG);
			}
		}
	}

	// 入力がなければ終了
	if (command == CMD_NONE)
	{
		return;
	}

	QTECommand correct =
		commands_[currentSet_][currentCommand_];

	// 正しいコマンド
	if (command == correct)
	{
		currentCommand_++;
		commandTimer_ = 0;

		// セット成功
		if (currentCommand_ >= commandCounts_[currentSet_])
		{
			NextSet(sound);
		}
		else
		{
			// コマンド正解音
			sound.PlaySE(SE_QTE_CORRECT);
		}
	}
	else
	{
		// コマンド不正解音
		sound.PlaySE(SE_QTE_WRONG);

		currentCommand_ = 0;
		commandTimer_ = 0;
	}
}

// 次のセット

void QTESystem::NextSet(SoundManager& sound)
{
	damage_ += 100;

	currentSet_++;
	currentCommand_ = 0;
	commandTimer_ = 0;

	// 全セット成功
	if (currentSet_ >= kMaxSets)
	{
		damage_ += 200;
		state_ = QTE_SUCCESS;

		// 全セット成功音
		sound.PlaySE(SE_QTE_COMPLETE);

		return;
	}

	// セット成功音
	sound.PlaySE(SE_QTE_SUCCESS);

	timer_.Start(timeLimit_);

	stickHoldTimer_ = 0;
	holdingDirection_ = CMD_NONE;

	// confirmedDirection_はリセットしない
}

// コマンド名
const char* QTESystem::GetCommandText(
	QTECommand command) const
{
	switch (command)
	{
	case CMD_A: return "A";
	case CMD_B: return "B";
	case CMD_X: return "X";
	case CMD_Y: return "Y";

	case CMD_UP: return "UP";
	case CMD_DOWN: return "DOWN";
	case CMD_LEFT: return "LEFT";
	case CMD_RIGHT: return "RIGHT";

	case CMD_UP_LEFT: return "UP-LEFT";
	case CMD_UP_RIGHT: return "UP-RIGHT";
	case CMD_DOWN_LEFT: return "DOWN-LEFT";
	case CMD_DOWN_RIGHT: return "DOWN-RIGHT";

	default: return "";
	}
}


void QTESystem::DrawCommandArrow(
	QTECommand command, int centerX, int centerY, unsigned int color
) const
{
	GameSprites::commandArrow.Draw(
		{ static_cast<float>(centerX), static_cast<float>(centerY) },
		{ 64.0f, 64.0f }, GetCommandAngle(command), 0, color
	);
}


void QTESystem::Debug()
{
	Novice::ScreenPrintf(1100, 10, "commandTimer %d", commandTimer_);
}

void QTESystem::DrawXboxButtons() const
{
	const QTECommand correct = commands_[currentSet_][currentCommand_];
	const float diameter = static_cast<float>(buttonRadius_ * 2);
	const auto drawButton = [&](QTECommand command, Vector2 center) {
		const unsigned int color = command == correct ? WHITE : 0x777777FF;
		GetButtonSprite(command, useKeyboardIcons_)->Draw(
			center, { diameter, diameter }, 0.0f, 0, color
		);
	};

	drawButton(CMD_A, { buttonCenterX_, buttonCenterY_ + buttonDistance_ });
	drawButton(CMD_B, { buttonCenterX_ + buttonDistance_, buttonCenterY_ });
	drawButton(CMD_X, { buttonCenterX_ - buttonDistance_, buttonCenterY_ });
	drawButton(CMD_Y, { buttonCenterX_, buttonCenterY_ - buttonDistance_ });
}

// 描画
void QTESystem::Draw() const
{
	if (state_ == QTE_IDLE)
	{
		return;
	}

	// 背景の色を抑えて、コマンドを読みやすくする。
	Novice::DrawBox(290, 150, 700, 350, 0.0f, 0x101A2A80, kFillModeSolid);
	GameSprites::qtePanel.Draw({ 640.0f, 325.0f }, { 700.0f, 350.0f });

	if (state_ == QTE_SUCCESS)
	{
		Novice::ScreenPrintf(
			530, 280,
			"QTE SUCCESS!"
		);

		Novice::ScreenPrintf(
			530, 310,
			"DAMAGE : %d", damage_
		);

		return;
	}

	if (state_ == QTE_FAILED)
	{
		Novice::ScreenPrintf(
			530, 280,
			"QTE FAILED"
		);

		Novice::ScreenPrintf(
			530, 310,
			"DAMAGE : %d", damage_
		);

		return;
	}

	Novice::ScreenPrintf(
		500, 220,
		"SET : %d / 3",
		currentSet_ + 1
	);

	int commandCount = commandCounts_[currentSet_];
	int boxWidth = 80;
	int boxHeight = 80;
	int gap = 16;
	int centerX = 640;

	int totalWidth = boxWidth * commandCount
		+ gap * (commandCount - 1);

	int startX = centerX - totalWidth / 2;

	// コマンド表示
	for (int i = 0;
		i < commandCounts_[currentSet_];
		i++)
	{
		int x = startX + i * (boxWidth + gap);
		int y = 280;

		unsigned int color = 0x555555FF;

		if (i < currentCommand_)
		{
			color = 0x33AA66FF;
		}
		else if (i == currentCommand_)
		{
			color = 0x4488FFFF;
		}

		Novice::DrawBox(
			x, y, boxWidth, boxHeight,
			0.0f, color,
			kFillModeSolid
		);

		QTECommand command = commands_[currentSet_][i];

		if (mode_ == QTE_ADVANCED)
		{
			// 上級者は矢印で表示
			DrawCommandArrow(
				command,
				x + boxWidth / 2,
				y + boxHeight / 2,
				WHITE
			);
		}
		else if (const GameSprites::Sprite* button = GetButtonSprite(command, useKeyboardIcons_))
		{
			button->Draw(
				{ static_cast<float>(x + boxWidth / 2), static_cast<float>(y + boxHeight / 2) },
				{ 56.0f, 56.0f }
			);
		}
		else
		{
			Novice::ScreenPrintf(
				x + boxWidth / 2 - 4,
				y + boxHeight / 2 - 8,
				"%s",
				GetCommandText(command)
			);
		}
	}

	// 制限時間ゲージ
	float rate =
		static_cast<float>(timer_.GetRemaining()) /
		static_cast<float>(timeLimit_);

	Novice::DrawBox(
		390, 400, 500, 20,
		0.0f, 0x444444FF,
		kFillModeSolid
	);

	Novice::DrawBox(
		390, 400,
		static_cast<int>(500 * rate),
		20,
		0.0f, 0xFFCC44FF,
		kFillModeSolid
	);

	Novice::ScreenPrintf(
		500, 440,
		"DAMAGE : %d",
		damage_
	);

	if (mode_ == QTE_BEGINNER && state_ == QTE_PLAYING)
	{
		DrawXboxButtons();
	}

}





// リセット
void QTESystem::Reset()
{
	Initialize();
}

// QTE実行中か
bool QTESystem::IsPlaying() const
{
	return state_ == QTE_PLAYING;
}

// QTE成功したか
bool QTESystem::IsSuccess() const
{
	return state_ == QTE_SUCCESS;
}

// QTE失敗したか
bool QTESystem::IsFailed() const
{
	return state_ == QTE_FAILED;
}

// 操作方式取得
QTEMode QTESystem::GetMode() const
{
	return mode_;
}

// ダメージ取得
int QTESystem::GetDamage() const
{
	return damage_;
}

float QTESystem::GetCommandAngle(QTECommand command)const
{
	switch (command)
	{
	case CMD_UP:
		return 0.0f;
	case CMD_DOWN:
		return static_cast<float>(M_PI);
	case CMD_LEFT:
		return static_cast<float>(M_PI) * 3.0f / 2.0f;
	case CMD_RIGHT:
		return static_cast<float>(M_PI) / 2.0f;
	case CMD_UP_LEFT:
		return static_cast<float>(M_PI) * 7.0f / 4.0f;
	case CMD_UP_RIGHT:
		return static_cast<float>(M_PI) / 4.0f;
	case CMD_DOWN_LEFT:
		return static_cast<float>(M_PI) * 5.0f / 4.0f;
	case CMD_DOWN_RIGHT:
		return static_cast<float>(M_PI) * 3.0f / 4.0f;
	default:
		return 0.0f;
	}
}
