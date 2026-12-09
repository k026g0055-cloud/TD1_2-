#include <Novice.h>
#include <Xinput.h>
#include <cstdlib>
#include <ctime>

#include "InputManager.h"
#include "Player.h"
#include "Boss.h"
#include "GameConfig.h"
#include "GameSprites.h"
#include "Map.h"
#include "Camera.h"
#include "Pink.h"
#include "BLUE_BOSS.h"
#include "Green_BOSS.h"
#include "QTESystem.h"
#include "Title.h"
#include "Tutorial.h"
#include "SoundManager.h"
#include "GameTimer.h"

#pragma comment(lib, "Xinput.lib")

enum Scene
{
	TITLE,
	PLAY,
	BOSS,
	BOSS_DEFEATED,
	MENU,
	GAME_CLEAR,
	GAME_OVER
};


enum class BossType {
	Test,
	Tutorial,
	Pink,
	Green,
	Blue
};

const char kWindowTitle[] = "1245_バブルタコ";

int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, kWindowWidth, kWindowHeight);
	GameSprites::Load();

	bool isFullScreen = false;
	const auto setFullScreen = [&](bool enabled) {
		isFullScreen = enabled;
		Novice::SetWindowMode(enabled ? kFullscreen : kWindowed);
	};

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

	Tutorial tutorial;

	Title title;
	title.LoadResources();
	title.Initialize();

	QTEMode selectedMode = QTE_BEGINNER;

	int currentSceen = TITLE;
	int previousScene = TITLE;
	enum PauseMenuItem { ReturnToTitle, Resume, FullScreen, PauseMenuItemCount };
	int pauseSelection = Resume;

	// サウンド管理
	SoundManager sound;
	sound.Initialize();

	// タイトルBGMを再生
	sound.PlayBGM(BGM_TITLE);

	// BGM切り替え用のシーン保存
	int previousBGMScene = TITLE;


	BossType currentBoss = BossType::Test;

	//ゲームループ中かどうかのフラグ
	bool isRunning = true;

	bool isPinkDefeated = false;
	bool isGreenDefeated = false;
	bool isBlueDefeated = false;
	bool retrySelected = true;
	bool clearRetrySelected = false;


	const auto startBossBattle = [&](BossType bossType)
		{
			switch (bossType) {
			case BossType::Pink:
				pink = Pink{};
				break;
			case BossType::Blue:
				blue_boss = Blue_Boss{};
				break;
			case BossType::Green:
				green = Green{};
				break;
			case BossType::Test:
				boss = Boss{};
				break;
			case BossType::Tutorial:
				return;
			}

			// プレイヤーの初期化（追加）
			player.Initialize();

			const float bossWidth = static_cast<float>(Map::GetBossWidth());
			const float bossHeight = static_cast<float>(Map::GetBossHeight());

			player.SetPosition({ bossWidth * 0.5f, bossHeight - 100.0f });
			camera.Initialize(bossWidth, bossHeight);
			currentBoss = bossType;
			currentSceen = BOSS;
		};

	const auto startNewGame = [&]() {
		isPinkDefeated = false;
		isBlueDefeated = false;
		isGreenDefeated = false;
		player.Initialize();
		qte.Reset();
		camera.Initialize(static_cast<float>(Map::GetWidth()), static_cast<float>(Map::GetHeight()));
		currentSceen = PLAY;
	};

	const auto returnToPlay = [&]() {
		qte.Reset();
		const float mapWidth = static_cast<float>(Map::GetWidth());
		const float mapHeight = static_cast<float>(Map::GetHeight());
		player.SetPosition({ mapWidth * 0.5f, mapHeight * 0.5f });
		camera.Initialize(mapWidth, mapHeight);
		currentSceen = PLAY;
		};

	// ボス撃破演出の開始
	const auto startBossDefeated = [&]()
		{
			// QTEのリセット
			qte.Reset();

			// 撃破演出シーンへ遷移
			currentSceen = BOSS_DEFEATED;
		};


	// ウィンドウの×ボタンが押されるまでループ
	while (Novice::ProcessMessage() == 0 && isRunning) {
		// フレームの開始
		Novice::BeginFrame();

		//毎フレーム入力を受け取る
		input.Update();

		//フルスクリーン
		if (input.IsKeyTrigger(DIK_F11) ||
			input.IsButtonTrigger(XINPUT_GAMEPAD_START))
		{
			setFullScreen(!isFullScreen);
		}



		if (input.IsKeyTrigger(DIK_ESCAPE) ||
		input.IsButtonTrigger(XINPUT_GAMEPAD_BACK))
		{
			if (currentSceen == PLAY || currentSceen == BOSS)
			{
				sound.PlaySE(SE_MENU_OPEN);

				previousScene = currentSceen;
				pauseSelection = Resume;
				currentSceen = MENU;
			}
			else if (currentSceen == MENU)
			{
				sound.PlaySE(SE_CANCEL);

				currentSceen = previousScene;
			}
		}


		if (currentSceen != GAME_OVER && currentSceen != GAME_CLEAR && currentSceen != MENU) {
			input.DrawDebug();
		}

		switch (currentSceen)
		{
		case TITLE:
		{
			//SPACEかAボタンを押したら
			title.Update(input, sound);
			if (title.isTutorial())
			{
				tutorial.Initialize(player, qte);
				currentBoss = BossType::Tutorial;
				currentSceen = BOSS;
				break;
			}
			else if (title.isStart())
			{
				selectedMode = title.GetMode();
				startNewGame();
			} else if (title.isExit())
			{
				isRunning = false;
			}

			title.Draw();
			break;

		}
		case PLAY:
		{

			player.Update(input, map, sound);
			Vector2 PlayerPosition = player.GetPosition();

			int playerTileX = static_cast<int>(PlayerPosition.x) / kTileSize;
			int playerTileY = static_cast<int>(PlayerPosition.y) / kTileSize;

			if (!isPinkDefeated && map.IsAtPinkEntrance(PlayerPosition)) {
				startBossBattle(BossType::Pink);
				break;
			}
			if (!isBlueDefeated && map.IsAtBlueEntrance(PlayerPosition)) {
				startBossBattle(BossType::Blue);
				break;
			}

			if (!isGreenDefeated && map.IsAtGreenEntrance(PlayerPosition)) {
				startBossBattle(BossType::Green);
				break;
			}
			camera.Update(player.GetPosition());

			player.Debug();
			map.DrawPlay(camera, isPinkDefeated, isBlueDefeated, isGreenDefeated);
			player.Draw(camera);
			player.DrawHp();

			// QTE中は攻撃アイコンを表示しない
			if (!qte.IsPlaying())
			{
				player.DrawUI();
			}


			break;
		}

		case BOSS:
		{
			switch (currentBoss) {
			case BossType::Test:
			{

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
					qte.Update(input, sound);
				}

				// プレイヤー更新
				if (!qte.IsPlaying())
				{
					player.Update(input, map, sound);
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
				player.DrawHp();

				// QTE中は攻撃アイコンを表示しない
				if (!qte.IsPlaying())
				{
					player.DrawUI();
				}

				// QTEは一番手前に描画
				qte.Draw();

				break;
			}
			case BossType::Pink:
			{
#pragma region PinkBoss
				// QTE中
				if (qte.IsPlaying())
				{
					qte.Update(input, sound);

					if (qte.IsSuccess() || qte.IsFailed())
					{
						if (qte.GetDamage() > 0)
						{
							pink.TakeDamage(qte.GetDamage());

							sound.PlaySE(SE_CRITICAL_HIT);
						}

						qte.Reset();
					}
				}
				// 通常戦闘中
				else
				{
					// プレイヤー更新
					player.Update(input, map, sound);

					// ボスの更新
					pink.Update(player.GetPosition());

					// ボス本体との衝突
					player.ResolveCircleCollision(
						pink.GetPosition(),
						pink.GetRadius()
					);

					// バリアオブジェクトとの衝突
					pink.ResolveBarrierCollision(player);

					// 移動範囲の制限
					player.ClampToArea(
						static_cast<float>(Map::GetBossWidth()),
						static_cast<float>(Map::GetBossHeight())
					);

					// 攻撃位置も更新する
					if (player.IsAttackActive())
					{
						player.UpdateAttackPosition();
					}

					// 押し戻し後の座標を取得
					const Vector2 playerPosition = player.GetPosition();

					//==============================
					// ボスからプレイヤーへの攻撃判定
					//==============================

					const Vector2 playerSize = player.GetSize();

					const Vector2 playerHalfSize = {
						playerSize.x / 2.0f,
						playerSize.y / 2.0f
					};

					// 共通弾
					if (pink.CheckBulletHit(
						playerPosition,
						playerSize))
					{
						player.TakeDamage(1, sound);
					}

					// マグマ
					if (pink.IsMagmaHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					// 火炎放射
					if (pink.IsFlameHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					// ビーム
					if (pink.IsBeamHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					// 物体投げ
					if (pink.IsThrowObjectHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					// 打撃攻撃
					if (pink.IsStrikeHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					// 攻撃前のバリア状態を保存
					const bool wasBarrierActive =
						pink.IsBarrierActive();
					//==============================
					// プレイヤーからボスへの
					// 攻撃判定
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

						// バリアオブジェクトへの攻撃
						if (pink.TryBreakBarrierObject(
							player.GetAttackPosition(),
							halfSize,
							sound))
						{
							player.SetAttackHit();
						}
						// ボス本体への攻撃（追加）
						else if (!pink.IsBarrierActive() &&
								pink.IsMeleeHit(
									player.GetAttackPosition(),
									halfSize))
						{
							pink.TakeDamage(player.GetAttackDamage());

							sound.PlaySE(SE_BOSS_DAMAGE);

							player.SetAttackHit();
						}
					}

					// B攻撃
					for (int i = 0; i < player.GetMaxBullets(); i++)
					{
						// 使用していない弾は無視
						if (!player.IsBulletActive(i))
						{
							continue;
						}

						const Vector2 bulletPosition =
							player.GetBulletPosition(i);

						const float radius =
							player.GetBulletRadius(i);

						// バリア発生中
						if (pink.IsBarrierActive())
						{
							if (pink.TryBreakBarrierObject(
								bulletPosition,
								{ radius, radius },
								sound))
							{
								player.DeactivateBullet(i);
							}
							else if (pink.IsBulletHit(
								bulletPosition, radius))
							{
								// バリア中は本体にダメージを与えない
								player.DeactivateBullet(i);
							}
						}
						// バリアが発生していない場合
						else
						{
							if (pink.IsBulletHit(
								bulletPosition,
								radius))
							{
								pink.TakeDamage(
									player.GetBulletDamage(i)
								);

								sound.PlaySE(SE_BOSS_DAMAGE);

								player.DeactivateBullet(i);
							}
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
				player.DrawHp();

				// QTE中は攻撃アイコンを表示しない
				if (!qte.IsPlaying())
				{
					player.DrawUI();
				}
				pink.DrawHpGauge(GameSprites::bossHpPink);
				qte.Draw();

				if (player.GetHp() <= 0)
				{
					retrySelected = true;
					currentSceen = GAME_OVER;
				}
				else if (pink.IsDead())
				{
					isPinkDefeated = true;
					startBossDefeated();
				}



				break;
#pragma endregion
			}

			case BossType::Green:
			{
				if (qte.IsPlaying())
				{
					qte.Update(input, sound);

					if (qte.IsSuccess() || qte.IsFailed())
					{
						if (qte.GetDamage() > 0)
						{
							green.TakeDamage(qte.GetDamage());
							sound.PlaySE(SE_CRITICAL_HIT);
						}

						qte.Reset();
					}
				}
				else
				{
					player.Update(input, map, sound);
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

					// ダッシュの接触は、ボス本体から押し戻す前に判定する。
					green.Update(playerPosition);
					const bool greenHit = green.IsAttackHit(playerPosition, playerHalfSize);

					player.ResolveCircleCollision(
						green.GetPosition(),
						green.GetRadius()
					);
					player.ClampToArea(
						static_cast<float>(Map::GetBossWidth()),
						static_cast<float>(Map::GetBossHeight())
					);

					const bool bulletHit = green.CheckBulletHit(player.GetPosition(), playerSize);
					if (greenHit || bulletHit) {
						player.TakeDamage(1,sound);
					}


					// 攻撃前の植物の状態を保存
					const bool wasPlantActive = green.IsPlantActive();

					//==============================
					// プレイヤーのA攻撃
					//==============================
					if (player.IsAttackActive() &&
						!player.HasAttackHit())
					{
						player.UpdateAttackPosition();
						const Vector2 size = player.GetAttackSize();

						const Vector2 halfSize = {
							size.x / 2.0f,
							size.y / 2.0f
						};

						const Vector2 attackPosition = player.GetAttackPosition();

						// 植物への攻撃
						if (green.TryBreakPlant(
							attackPosition, halfSize, sound))
						{
							player.SetAttackHit();
						}
						// ボス本体への攻撃
						else if (!green.IsPlantActive() &&
							green.TryHitBody(
								attackPosition,
								halfSize,
								player.GetAttackDamage()))
						{
							sound.PlaySE(SE_BOSS_DAMAGE);
							player.SetAttackHit();
						}

					}

					// B攻撃も召喚植物のHPを1減らし、命中した弾は消す。
				// B攻撃の当たり判定
					for (int i = 0; i < player.GetMaxBullets(); i++)
					{
						// 使用していない弾は無視
						if (!player.IsBulletActive(i))
						{
							continue;
						}

						const Vector2 bulletPosition =
							player.GetBulletPosition(i);

						const float radius =
							player.GetBulletRadius(i);

						// 召喚植物への攻撃
						if (green.TryBreakPlant(
							bulletPosition,
							{ radius, radius },
							sound))
						{
							player.DeactivateBullet(i);
						}
						// ボス本体への攻撃
						else if (green.IsBulletHit(
							bulletPosition,
							radius))
						{
							// 植物が存在しない場合のみダメージ
							if (!green.IsPlantActive())
							{
								green.TakeDamage(
									player.GetBulletDamage(i)
								);

								sound.PlaySE(SE_BOSS_DAMAGE);
							}

							// 命中した弾を消す
							player.DeactivateBullet(i);
						}
					}

					// 植物をすべて破壊したか
					const bool isPlantBroken =
						wasPlantActive && !green.IsPlantActive();

					// ダッシュギミックに成功したか
					const bool isDashSuccess =
						green.FinishDashGimmick(greenHit);

					// QTE開始
					if (player.GetHp() > 0 &&
						!green.IsDefeated() &&
						(isPlantBroken || isDashSuccess))
					{
						sound.PlaySE(SE_BREAK);
						qte.Start(selectedMode);
					}
				}


				// カメラ更新
				camera.Update(player.GetPosition());

				// 描画処理
				green.Draw(camera);
				player.Draw(camera);
				player.DrawHp();

				// QTE中は攻撃アイコンを表示しない
				if (!qte.IsPlaying())
				{
					player.DrawUI();
				}
				green.DrawHpGauge(GameSprites::bossHpGreen);
				qte.Draw();


				if (player.GetHp() <= 0) {
					retrySelected = true;
					currentSceen = GAME_OVER;
				} else if (green.IsDefeated()) {
					isGreenDefeated = true;
					startBossDefeated();
				}

				break;
#pragma endregion
			}

			case BossType::Blue:
			{
#pragma region BlueBoss
				//==============================
				// QTE中
				//==============================
				if (qte.IsPlaying())
				{
					qte.Update(input, sound);

					if (qte.IsSuccess() || qte.IsFailed())
					{
						if (qte.GetDamage() > 0)
						{
							blue_boss.TakeDamage(qte.GetDamage());

							sound.PlaySE(SE_CRITICAL_HIT);
						}

						qte.Reset();
					}
				}
				//==============================
				// 通常戦闘中
				//==============================
				else
				{
					// プレイヤー更新
					player.Update(
						input,
						map,
						sound,
						!blue_boss.IsPlayerCaptured()
					);

					// 移動範囲の制限
					player.ClampToArea(
						static_cast<float>(kBossMapWidth * kTileSize),
						static_cast<float>(kBossMapHeight * kTileSize)
					);

					// 青ボスの更新
					blue_boss.Update(player.GetPosition());

					if (!blue_boss.IsPlayerCaptured())
					{
						player.ResolveCircleCollision(
							blue_boss.GetPosition(),
							blue_boss.GetRadius()
						);
					}
					// 拘束中は水の檻の中心に固定
					if (blue_boss.IsPlayerCaptured())
					{
						player.SetPosition(
							blue_boss.GetCagePosition()
						);
					}

					// プレイヤーの情報を取得
					const Vector2 playerPosition =
						player.GetPosition();

					const Vector2 playerSize =
						player.GetSize();

					const Vector2 playerHalfSize = {
						playerSize.x / 2.0f,
						playerSize.y / 2.0f
					};

					// 迎撃前のブレイク状態を保存
					const bool wasStunned =
						blue_boss.IsStunned();

					//==============================
					// 水の檻の迎撃判定
					//==============================
					if (blue_boss.IsPlayerCaptured())
					{
						if (player.IsAttackActive() &&
							!player.HasAttackHit())
						{
							const Vector2 size =
								player.GetAttackSize();

							const Vector2 halfSize = {
								size.x / 2.0f,
								size.y / 2.0f
							};

							if (blue_boss.TryInterceptCageBullet(
								player.GetAttackPosition(),
								halfSize))
							{
								player.SetAttackHit();
							}
						}
					}

					//==============================
					// 水の檻の被弾判定
					//==============================
					if (blue_boss.CheckCageBulletHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					//==============================
					// 共通弾の被弾判定
					//==============================
					if (blue_boss.CheckBulletHit(
						playerPosition,
						playerSize))
					{
						player.TakeDamage(1, sound);
					}

					// 竜巻の被弾判定
					if (blue_boss.IsWaterTornadoHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(1, sound);
					}

					// バブルの爆発による被弾
					if (blue_boss.IsBubbleExplosionHit(
						playerPosition,
						playerHalfSize))
					{
						player.TakeDamage(2, sound);
					}

					// 拘束されていない場合のA攻撃
					if (!blue_boss.IsPlayerCaptured())
					{
						if (player.IsAttackActive() &&
							!player.HasAttackHit())
						{
							const Vector2 size = player.GetAttackSize();

							const Vector2 halfSize = {
								size.x / 2.0f,
								size.y / 2.0f
							};

							// バブルへの攻撃
							if (blue_boss.TryBreakBubble(
								player.GetAttackPosition(),
								halfSize))
							{
								player.SetAttackHit();
							}
							// ボス本体への攻撃
							else if (blue_boss.IsMeleeHit(
								player.GetAttackPosition(),
								halfSize))
							{
								blue_boss.TakeDamage(
									player.GetAttackDamage()
								);

								sound.PlaySE(SE_BOSS_DAMAGE);

								player.SetAttackHit();
							}
						}
					}

					// B攻撃の当たり判定
					if (!blue_boss.IsPlayerCaptured())
					{
						for (int i = 0; i < player.GetMaxBullets(); i++)
						{
							// 使用していない弾は無視
							if (!player.IsBulletActive(i))
							{
								continue;
							}

							const Vector2 bulletPosition =
								player.GetBulletPosition(i);

							const float radius =
								player.GetBulletRadius(i);

							// 弾とボス本体の当たり判定
							// バブルへの攻撃
							if (blue_boss.TryBreakBubble(
								bulletPosition,
								{ radius, radius }))
							{
								player.DeactivateBullet(i);
							}
							// ボス本体への攻撃
							else if (blue_boss.IsBulletHit(
								bulletPosition,
								radius))
							{
								blue_boss.TakeDamage(
									player.GetBulletDamage(i)
								);

								sound.PlaySE(SE_BOSS_DAMAGE);

								player.DeactivateBullet(i);
							}
						}
					}

					//==============================
					// ブレイクした瞬間にQTE開始
					//==============================
					if (!wasStunned &&
						blue_boss.IsStunned() &&
						!blue_boss.IsDead() &&
						player.GetHp() > 0)
					{
						sound.PlaySE(SE_BREAK);

						qte.Start(selectedMode);
					}
				}
				//==============================
				// カメラ更新
				//==============================
				camera.Update(player.GetPosition());

				//==============================
				// 描画処理
				//==============================
				blue_boss.Draw(camera);
				player.Draw(camera);
				player.DrawHp();

				// QTE中は攻撃アイコンを表示しない
				if (!qte.IsPlaying())
				{
					player.DrawUI();
				}
				// ボスのHPゲージ
				blue_boss.DrawHpGauge(GameSprites::bossHpBlue);

				// QTEは一番手前に描画
				qte.Draw();

				//==============================
				// ゲームオーバー判定
				//==============================
				if (player.GetHp() <= 0)
				{
					retrySelected = true;
					qte.Reset();
					currentSceen = GAME_OVER;
				}
				else if (blue_boss.IsDead())
				{
					isBlueDefeated = true;
					startBossDefeated();
				}

				break;
#pragma endregion
			}

			case BossType::Tutorial:
			{
				if (tutorial.Update(input, map, player, qte, sound)) {
					qte.Reset();
					title.Initialize();
					currentSceen = TITLE;
					break;
				}

				title.DrawTutorialBackground();
				tutorial.Draw(player, qte);
				break;
			}
			}

			break;
		}
		case BOSS_DEFEATED:
		{

			// 撃破したボスに応じてマップを描画
			switch (currentBoss)
			{
			case BossType::Pink:
				map.DrawPinkBoss(camera);
				break;

			case BossType::Blue:
				break;

			case BossType::Green:
				map.DebugBoss(camera);
				break;

			default:
				break;
			}

			// プレイヤーの描画
			player.Draw(camera);
			player.DrawHp();

			// QTE中は攻撃アイコンを表示しない
			if (!qte.IsPlaying())
			{
				player.DrawUI();
			}

			// 撃破演出の終了
			if (!sound.IsBGMPlaying())
			{
				// 全ボス撃破判定
				if (isPinkDefeated &&
					isGreenDefeated &&
					isBlueDefeated)
				{
					currentSceen = GAME_CLEAR;
				}
				else
				{
					returnToPlay();
				}
			}

			break;
		}




		case MENU:
		{
			if (input.IsKeyTrigger(DIK_UP) || input.IsKeyTrigger(DIK_W) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP)) {
				pauseSelection = (pauseSelection + PauseMenuItemCount - 1) % PauseMenuItemCount;
			} else if (input.IsKeyTrigger(DIK_DOWN) || input.IsKeyTrigger(DIK_S) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN)) {
				pauseSelection = (pauseSelection + 1) % PauseMenuItemCount;
			}

			if (input.IsKeyTrigger(DIK_SPACE) || input.IsButtonTrigger(XINPUT_GAMEPAD_A)) {
				switch (pauseSelection) {
				case ReturnToTitle:
					title.Initialize();
					currentSceen = TITLE;
					break;
				case Resume:
					currentSceen = previousScene;
					break;
				case FullScreen:
					setFullScreen(!isFullScreen);
					break;
				}
			}

			Novice::DrawSprite(0, 0, GameSprites::pauseMenu.texture, 1.0f, 1.0f, 0.0f, WHITE);
			constexpr int kCursorX[] = { 215, 416, 47 };
			constexpr int kCursorY[] = { 260, 400, 587 };
			const int x = kCursorX[pauseSelection];
			const int y = kCursorY[pauseSelection];
			Novice::DrawTriangle(x, y - 10, x + 16, y, x, y + 10, WHITE, kFillModeSolid);
			Novice::DrawBox(850, isFullScreen ? 496 : 622, 16, 16, 0.0f, WHITE, kFillModeSolid);

			break;
		}

		case GAME_CLEAR:
		{
			if (input.IsKeyTrigger(DIK_UP) || input.IsKeyTrigger(DIK_W) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP)) {
				clearRetrySelected = true;
			} else if (input.IsKeyTrigger(DIK_DOWN) || input.IsKeyTrigger(DIK_S) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN)) {
				clearRetrySelected = false;
			}

			const GameSprites::Sprite& background = clearRetrySelected
				? GameSprites::gameClearRetry : GameSprites::gameClearTitle;
			Novice::DrawSprite(0, 0, background.texture, 1.0f, 1.0f, 0.0f, WHITE);

			if (clearRetrySelected) {
				// 現在の画像は両方ともTITLE選択状態。ボタンの枠を入れ替えて文字を戻す。
				constexpr int kButtonX = 410;
				constexpr int kRetryY = 450;
				constexpr int kTitleY = 554;
				const auto drawStrip = [&](int x, int destY, int srcY, int width, int height) {
					Novice::DrawQuad(
						x, destY, x + width, destY,
						x, destY + height, x + width, destY + height,
						x, srcY, width, height, background.texture, WHITE
					);
				};
				drawStrip(kButtonX, kRetryY, kTitleY, 432, 92);
				drawStrip(kButtonX, kTitleY, kRetryY, 432, 92);

				constexpr int kLabelX = 520;
				constexpr int kLabelOffset = 24;
				drawStrip(kLabelX, kRetryY + kLabelOffset, kRetryY + kLabelOffset, 250, 46);
				drawStrip(kLabelX, kTitleY + kLabelOffset, kTitleY + kLabelOffset, 250, 46);
			}

			if (input.IsKeyTrigger(DIK_SPACE) || input.IsButtonTrigger(XINPUT_GAMEPAD_A)) {
				if (clearRetrySelected) {
					startNewGame();
				} else {
					title.Initialize();
					currentSceen = TITLE;
				}
			}
			break;
		}

		case GAME_OVER:
		{
			if (input.IsKeyTrigger(DIK_UP) ||
				input.IsKeyTrigger(DIK_W) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP))
			{
				if (!retrySelected)
				{
					retrySelected = true;
					sound.PlaySE(SE_SELECT);
				}
			}
			else if (input.IsKeyTrigger(DIK_DOWN) ||
					 input.IsKeyTrigger(DIK_S) ||
					 input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN))
			{
				if (retrySelected)
				{
					retrySelected = false;
					sound.PlaySE(SE_SELECT);
				}
			}

			const GameSprites::Sprite& background = retrySelected
				? GameSprites::gameOverRetry : GameSprites::gameOverTitle;
			const Vector2 size = {
				static_cast<float>(kWindowWidth), static_cast<float>(kWindowHeight)
			};
			background.Draw({ size.x * 0.5f, size.y * 0.5f }, size);

			if (input.IsKeyTrigger(DIK_SPACE) ||
				input.IsButtonTrigger(XINPUT_GAMEPAD_A))
			{
				sound.PlaySE(SE_DECISION);

				if (retrySelected)
				{
					player.Initialize();
					qte.Reset();
					startBossBattle(currentBoss);
				}
				else
				{
					title.Initialize();
					currentSceen = TITLE;
				}
			}

			break;
		}
		}

		//==============================
		// BGMの切り替え
		//==============================
		if (currentSceen != previousBGMScene)
		{
			switch (currentSceen)
			{
			case TITLE:
				sound.PlayBGM(BGM_TITLE);
				break;

			case PLAY:
				// メニューから戻った場合は再生し直さない
				if (previousBGMScene != MENU)
				{
					sound.PlayBGM(BGM_PLAY);
				}
				break;

			case BOSS:
				// メニューから戻った場合は再生し直さない
				if (previousBGMScene != MENU)
				{
					switch (currentBoss)
					{
					case BossType::Pink:
						sound.PlayBGM(BGM_PINK_BOSS);
						break;

					case BossType::Blue:
						sound.PlayBGM(BGM_BLUE_BOSS);
						break;

					case BossType::Green:
						sound.PlayBGM(BGM_GREEN_BOSS);
						break;

					case BossType::Test:
						sound.PlayBGM(BGM_PINK_BOSS);
						break;

					case BossType::Tutorial:
						sound.PlayBGM(BGM_PLAY);
						break;
					}
				}
				break;

			case BOSS_DEFEATED:
				sound.PlayBGM(BGM_BOSS_DEFEATED);
				break;

			case MENU:
				// 現在のBGMをそのまま流す
				break;

			case GAME_CLEAR:
				sound.PlayBGM(BGM_CLEAR);
				break;

			case GAME_OVER:
				sound.PlayBGM(BGM_GAME_OVER);
				break;
			}

			// 現在のシーンを保存
			previousBGMScene = currentSceen;
		}

		// フレームの終了
		Novice::EndFrame();

	}

	// BGMの停止
	sound.StopBGM();

	// ライブラリの終了
	Novice::Finalize();
	return 0;

}