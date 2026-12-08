#include <Novice.h>
#include <Xinput.h>
#include <cstdlib>
#include <ctime>

#include "InputManager.h"
#include "Player.h"
#include "Boss.h"
#include "GameConfig.h"
#include "Map.h"
#include "Camera.h"
#include "Pink.h"
#include "BLUE_BOSS.h"
#include "Green_BOSS.h"
#include "QTESystem.h"
#include "Title.h"

#pragma comment(lib, "Xinput.lib")

enum Scene
{
	TITLE,
	PLAY,
	BOSS,
	MENU
};

enum class BossType {
	Test,
	Tutorial,
	Pink,
	Green,
	Blue
};

const char kWindowTitle[] = "LC1C_09_シミズ_イツキ";

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, kWindowWidth, kWindowHeight);

	bool isFullScreen = false;

	srand(static_cast<unsigned int>(time(nullptr)));

	// 入力管理
	InputManager input;
	input.Initialize();

	// プレイヤー
	Player player;
	player.Initialize();

	// ボス
	Boss boss;
	Pink pink;
	Blue_Boss blue_boss;
	Green green;

	// マップ
	static Map map;
	map.Initialize();

	// カメラ
	Camera camera;
	camera.Initialize(
		static_cast<float>(map.GetWidth()),
		static_cast<float>(map.GetHeight())
	);

	QTESystem qte;
	qte.Initialize();

	Title title;
	title.Initialize();

	QTEMode selectedMode = QTE_BEGINNER;

	int currentSceen = TITLE;
	BossType currentBoss = BossType::Test;

	//ゲームループ中かどうかのフラグ
	bool isRunning = true;

	// ウィンドウの×ボタンが押されるまでループ
	while (Novice::ProcessMessage() == 0 && isRunning) {
		// フレームの開始
		Novice::BeginFrame();

		//毎フレーム入力を受け取る
		input.Update();
		input.DrawDebug();

		//フルスクリーン
		if (input.IsKeyTrigger(DIK_F11) ||
			input.IsButtonTrigger(XINPUT_GAMEPAD_START))
		{
			isFullScreen = !isFullScreen;

			if (isFullScreen)
			{
				Novice::SetWindowMode(kFullscreen);
			}
			else
			{
				Novice::SetWindowMode(kWindowed);
			}
		}



		if ((input.IsKeyTrigger(DIK_ESCAPE) || input.IsButtonTrigger(XINPUT_GAMEPAD_BACK)) &&
			(currentSceen == PLAY || currentSceen == BOSS)) {
			currentSceen = MENU;
		}


		switch (currentSceen)
		{
		case TITLE:
		{
			//SPACEかAボタンを押したら
			title.Update(input);
			/*	if (title.isTutorial())
				{

				}
				else*/ if (title.isStart())
				{
					selectedMode = title.GetMode();
					player.Initialize();
					qte.Reset();
					camera.Initialize(
						static_cast<float>(map.GetWidth()),
						static_cast<float>(map.GetHeight())
					);

					currentSceen = PLAY;
				}
				else if (title.isExit())
				{
					isRunning = false;
				}

				title.Draw();
				break;

		}
		case PLAY:
		{
			//デバック用
			if (input.IsButtonTrigger(XINPUT_GAMEPAD_RIGHT_THUMB) ||
				input.IsKeyTrigger(DIK_1))
			{
				currentBoss = BossType::Test;
				currentSceen = BOSS;
				break;
			}

			Novice::ScreenPrintf(10, 10, "play");
			player.Update(input, map);
			Vector2 PlayerPosition = player.GetPosition();

			int playerTileX = static_cast<int>(PlayerPosition.x) / kTileSize;
			int playerTileY = static_cast<int>(PlayerPosition.y) / kTileSize;

			Novice::ScreenPrintf(
				10, 50,
				"Tile X:%d Y:%d",
				playerTileX, playerTileY
			);


			if (playerTileX >= kMapWidth - 4 &&
				playerTileY <= 4) {
				camera.Initialize(
					static_cast<float>(kBossMapWidth * kTileSize),
					static_cast<float>(kBossMapHeight * kTileSize)
				);

				// ボスマップの中央下へ配置
				player.SetPosition({
					kBossMapWidth * kTileSize / 2.0f,
					kBossMapHeight * kTileSize - 100.0f
					});
				pink = Pink{};
				currentBoss = BossType::Pink;
				currentSceen = BOSS;
				break;

			}
			if (playerTileX >= kMapWidth - 4 &&
				playerTileY >= kMapHeight - 4) {
				camera.Initialize(
					static_cast<float>(kBossMapWidth * kTileSize),
					static_cast<float>(kBossMapHeight * kTileSize)
				);


				// ボスマップの中央下へ配置
				player.SetPosition({
					kBossMapWidth * kTileSize / 2.0f,
					kBossMapHeight * kTileSize - 100.0f
					});
				blue_boss = Blue_Boss{};
				currentBoss = BossType::Blue;
				currentSceen = BOSS;
				break;

			}

			if (playerTileX <= 4 &&
				playerTileY >= kMapHeight - 4) {
				camera.Initialize(
					static_cast<float>(kBossMapWidth * kTileSize),
					static_cast<float>(kBossMapHeight * kTileSize)
				);

				// ボスマップの中央下へ配置
				player.SetPosition({
					kBossMapWidth * kTileSize / 2.0f,
					kBossMapHeight * kTileSize - 100.0f
					});
				green = Green{};
				currentBoss = BossType::Green;
				currentSceen = BOSS;
				break;

			}
			camera.Update(player.GetPosition());

			player.Debug();
			map.Debug(camera);
			player.Draw(camera);

			break;
		}

		case BOSS:
		{
			switch (currentBoss) {
			case BossType::Test:
			{
				Novice::ScreenPrintf(10, 10, "boss");

				qte.Debug();

				bool qteStarted = false;

				// QTE開始
				if (!qte.IsPlaying())
				{
					if (input.IsKeyTrigger(DIK_1) ||
						input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_LEFT))
					{
						qte.Start(QTE_BEGINNER);
						qteStarted = true;
					}
					else if (input.IsKeyTrigger(DIK_2) ||
					 input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_RIGHT))
					{
						qte.Start(QTE_ADVANCED);
						qteStarted = true;
					}
				}

				// QTE更新
				if (qte.IsPlaying() && !qteStarted)
				{
					qte.Update(input);
				}

				// プレイヤー更新
				if (!qte.IsPlaying())
				{
					player.Update(input, map);
				}
				else if (qte.GetMode() == QTE_BEGINNER)
				{
					player.UpdateMove(input, map);
				}

				// ボス専用フィールドから出ないようにする
				player.ClampToArea(
					static_cast<float>(kBossMapWidth * kTileSize),
					static_cast<float>(kBossMapHeight * kTileSize)
				);

				// カメラ更新
				camera.Update(player.GetPosition());

				// ボス更新
				boss.Update();

				// 描画
				map.DebugBoss(camera);
				boss.Draw(camera);
				player.Draw(camera);

				// 操作説明
				Novice::ScreenPrintf(
					10, 200,
					"DPAD LEFT : BEGINNER"
				);

				Novice::ScreenPrintf(
					10, 220,
					"DPAD RIGHT : ADVANCED"
				);

				// QTEは一番手前に描画
				qte.Draw();

				break;
			}
			case BossType::Pink:
			{
				// QTE中
				if (qte.IsPlaying())
				{
					qte.Update(input);

					if (qte.IsSuccess() || qte.IsFailed())
					{
						// TODO：QTEのダメージをボスに与える

						qte.Reset();
					}
				}
				// 通常戦闘中
				else
				{
					// プレイヤー更新
					player.Update(input, map);

					// 移動範囲の制限
					player.ClampToArea(
						static_cast<float>(Map::GetBossWidth()),
						static_cast<float>(Map::GetBossHeight())
					);

					// プレイヤーの情報を取得
					const Vector2 playerPosition = player.GetPosition();
					const Vector2 playerSize = player.GetSize();

					const Vector2 playerHalfSize = {
						playerSize.x / 2.0f,
						playerSize.y / 2.0f
					};

					// ボス更新
					pink.Update(playerPosition);

					//==============================
					// ボスからプレイヤーへの攻撃判定
					//==============================

					// 共通弾
					if (pink.CheckBulletHit(
						playerPosition,
						playerSize))
					{
						player.TakeDamage(1);
					}

					// マグマ
					if (pink.IsMagmaHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1);
					}

					// 火炎放射
					if (pink.IsFlameHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1);
					}

					// ビーム
					if (pink.IsBeamHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1);
					}

					// 攻撃前のバリア状態を保存
					const bool wasBarrierActive =
						pink.IsBarrierActive();

			// 拘束されていない場合のみプレイヤーを更新
			if (!blue_boss.IsPlayerCaptured())
			{
				player.Update(input, map);
			}

			// ボスマップの外に出ないようにする
			player.ClampToArea(
				static_cast<float>(kBossMapWidth * kTileSize),
				static_cast<float>(kBossMapHeight * kTileSize)
			);

			// 青ボスの更新
			blue_boss.Update(player.GetPosition());

			// 拘束中は水の檻の中心に固定する
			if (blue_boss.IsPlayerCaptured())
			{
				player.SetPosition(
					blue_boss.GetCagePosition()
				);
			}

			// カメラ更新
			camera.Update(player.GetPosition());

			// 描画処理
			map.DebugBoss(camera);
			blue_boss.Draw(camera);
			player.Draw(camera);
					//==============================
					// プレイヤーからボスへの攻撃判定
					//==============================

					// A攻撃
					if (player.IsAttackActive() &&
						!player.HasAttackHit())
					{
						const Vector2 size =
							player.GetAttackSize();

						const Vector2 halfSize = {
							size.x / 2.0f,
							size.y / 2.0f
						};

			// デバッグ表示
			if (blue_boss.IsPlayerCaptured())
			{
				Novice::ScreenPrintf(
					10, 150, "CAPTURED"
				);
			}

			Novice::ScreenPrintf(
				10, 200,
				"DPAD LEFT : BEGINNER"
			);
						if (pink.TryBreakBarrierObject(
							player.GetAttackPosition(),
							halfSize))
						{
							player.SetAttackHit();
						}
					}

					// B攻撃
					for (int i = 0; i < player.GetMaxBullets(); i++)
					{
						if (!player.IsBulletActive(i))
						{
							continue;
						}

						const float radius =
							player.GetBulletRadius(i);

						if (pink.TryBreakBarrierObject(
							player.GetBulletPosition(i),
							{ radius, radius }))
						{
							player.DeactivateBullet(i);
						}
					}

					// バリアが破壊されたらQTE開始
					if (wasBarrierActive &&
						!pink.IsBarrierActive())
					{
						qte.Start(selectedMode);
					}
				}

				// カメラ更新
				camera.Update(player.GetPosition());

				// 描画処理
				map.DrawPinkBoss(camera);
				pink.Draw(camera);
				player.Draw(camera);
				qte.Draw();

				// デバッグ表示
				Novice::ScreenPrintf(10, 10, "PINK");
				Novice::ScreenPrintf(
					10, 120, "HP : %d", player.GetHp()
				);

				break;
			}

			case BossType::Green:
			{
				// プレイヤー更新
				player.Update(input, map);

				// 移動範囲の制限
				player.ClampToArea(
					static_cast<float>(Map::GetBossWidth()),
					static_cast<float>(Map::GetBossHeight())
				);

				const Vector2 playerPosition = player.GetPosition();
				const Vector2 playerSize = player.GetSize();
				const Vector2 playerHalfSize = {
					playerSize.x / 2.0f,
					playerSize.y / 2.0f
				};

				// ボス更新
				green.Update(playerPosition);

				// プレイヤーのA攻撃
				if (player.IsAttackActive() &&
					!player.HasAttackHit())
				{
					const Vector2 size = player.GetAttackSize();

					const Vector2 halfSize = {
						size.x / 2.0f,
						size.y / 2.0f
					};

					if (green.TryHitBody(
						player.GetAttackPosition(),
						halfSize,
						player.GetAttackDamage()))
					{
						player.SetAttackHit();
					}
				}

				// Greenの固有攻撃判定
				if (green.IsAttackHit(
					playerPosition,
					playerHalfSize))
				{
					Novice::ScreenPrintf(500, 100, "GREEN HIT");
				}

				// 共通弾の当たり判定
				if (green.IsRadialBulletHit(
					playerPosition,
					playerHalfSize))
				{
					Novice::ScreenPrintf(500, 200, "RADIAL HIT");
				}
				// カメラ更新
				camera.Update(playerPosition);

				// 描画処理
				map.DebugBoss(camera);
				green.Draw(camera);
				player.Draw(camera);

				Novice::ScreenPrintf(10, 10, "GREEN");

				break;
			}

			case BossType::Blue:
			{

				Novice::ScreenPrintf(10, 10, "blue boss");

				// 拘束されていない場合のみプレイヤーを更新
				if (!blue_boss.IsPlayerCaptured())
				{
					player.Update(input, map);
				}

				// ボスマップの外に出ないようにする
				player.ClampToArea(
					static_cast<float>(kBossMapWidth * kTileSize),
					static_cast<float>(kBossMapHeight * kTileSize)
				);

				// 青ボスの更新
				blue_boss.Update(player.GetPosition());

				// 拘束中は水の檻の中心に固定する
				if (blue_boss.IsPlayerCaptured())
				{
					player.SetPosition(
						blue_boss.GetCagePosition()
					);
				}

				// カメラ更新
				camera.Update(player.GetPosition());

				// 描画処理
				map.DebugBoss(camera);
				blue_boss.Draw(camera);
				player.Draw(camera);

				// QTEは最後に描画
				qte.Draw();

				// デバッグ表示
				if (blue_boss.IsPlayerCaptured())
				{
					Novice::ScreenPrintf(
						10, 150, "CAPTURED"
					);
				}

				Novice::ScreenPrintf(
					10, 200,
					"DPAD LEFT : BEGINNER"
				);
			break;
			}

			case BossType::Tutorial:
			{
				// TODO：チュートリアルの実装
				break;
			}
			}
			break;
		}
		case MENU:
		{
			Novice::ScreenPrintf(540, 300, "MENU");
			Novice::ScreenPrintf(500, 350, "> Return to Title");
			Novice::ScreenPrintf(480, 390, "SPACE or A : Select");

			if (input.IsKeyTrigger(DIK_SPACE) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_A)) {
				title.Initialize();
				currentSceen = TITLE;
			}
			break;
		}
		}

		// フレームの終了
		Novice::EndFrame();
	}

	// ライブラリの終了
	Novice::Finalize();
	return 0;
}
