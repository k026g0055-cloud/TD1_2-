#include "BLUE_BOSS.h"
#include "Boss.h"
#include "Player.h"
#include "Camera.h"
#include "Map.h"
#include "GameConfig.h"
#include <Novice.h>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include "Collision.h"
#include "GameSprites.h"

namespace
{
	const float kPi = 3.14159265f;
}


//========================================================
// ボス初期化関数
//========================================================
Blue_Boss::Blue_Boss() :Boss(96.0f)
{
	// 大技の初期化
	attackState = AttackState::WAIT;
	attackType = AttackType::BUBBLE;
	specialAttackTimer = kWaitTime;

	randomIndex = 0;


	// 水の檻の弾の初期化
	for (int i = 0; i < kMaxCageBullets; i++)
	{
		cageBullets_[i].position = {};
		cageBullets_[i].velocity = {};
		cageBullets_[i].radius = 6.0f;
		cageBullets_[i].isActive = false;
	}

	// 大技の泡の初期化
	for (int i = 0; i < kMaxGimmick_GreatTechnique_Bubble; i++)
	{
		gimmick_greatTechnique_Bubble[i].position = {};
		gimmick_greatTechnique_Bubble[i].velocity = {};
		gimmick_greatTechnique_Bubble[i].radius = 100.0f;
		gimmick_greatTechnique_Bubble[i].isActive = false;
		gimmick_greatTechnique_Bubble[i].hp = 0;
	}

	// 大技の竜巻の初期化
	for (int i = 0; i < kMaxGimmick_GreatTechnique_WaterTornado; i++)
	{
		gimmick_greatTechnique_WaterTornado[i].position = {};
		gimmick_greatTechnique_WaterTornado[i].width = 80.0f;
		gimmick_greatTechnique_WaterTornado[i].height = 220.0f;

		gimmick_greatTechnique_WaterTornado[i].angle = 0.0f;
		gimmick_greatTechnique_WaterTornado[i].angleSpeed = 0.0f;
		gimmick_greatTechnique_WaterTornado[i].orbitRadius = 0.0f;
		gimmick_greatTechnique_WaterTornado[i].orbitExpandSpeed = 0.0f;

		gimmick_greatTechnique_WaterTornado[i].alpha = 255.0f;
		gimmick_greatTechnique_WaterTornado[i].isActive = false;
	}
}


//========================================================
// ボス更新
//========================================================
void Blue_Boss::Update(Vector2 playerPosition)
{
	UpdateSpecialAttack(playerPosition);
	UpdateCageBullets();

	const bool isWaiting = attackState == AttackState::WAIT;
	Boss::Update(isWaiting, isWaiting);

	UpdateAnimation();
}

//========================================================
// スペシャル大技攻撃
//========================================================
void Blue_Boss::UpdateSpecialAttack(Vector2 playerPosition)
{
	specialAttackTimer--;

	switch (attackState)
	{

		//----------------------------------------------------
		// 待機
		//----------------------------------------------------
	case AttackState::WAIT:
	{
		if (specialAttackTimer <= 0)
		{
			// 前回と異なる特殊攻撃をランダムに選択する
			int attackNumber = rand() % 3;

			// 前回と同じ攻撃なら選び直す
			while (attackNumber == previousAttackNumber_)
			{
				attackNumber = rand() % 3;
			}

			// 今回の攻撃を保存
			previousAttackNumber_ = attackNumber;

			switch (attackNumber)
			{
			case 0:
				attackType = AttackType::BUBBLE;
				break;

			case 1:
				attackType = AttackType::WaterTornado;
				break;

			case 2:
				attackType = AttackType::WaterCage;
				break;
			}

			attackState = AttackState::CHARGE;
			specialAttackTimer = kChargeTime;
		}

		break;
	}

	case AttackState::STUNNED:
	{
		if (specialAttackTimer <= 0)
		{
			attackState = AttackState::WAIT;
			specialAttackTimer = kWaitTime;
		}

		break;
	}

	//----------------------------------------------------
	// 予備動作
	//----------------------------------------------------
	case AttackState::CHARGE:
	{
		if (specialAttackTimer <= 0)
		{
			attackState = AttackState::ATTACK;

			switch (attackType)
			{

				//--------------------------------------------
				// 水の檻生成
				//--------------------------------------------
			case AttackType::WaterCage:
			{
				specialAttackTimer =
					kCageCaptureTime + kWaterCageAttackTime;

				InitWaterCage(playerPosition);

				break;
			}



			//--------------------------------------------
			// バブル生成
			//--------------------------------------------
			case AttackType::BUBBLE:
			{
				specialAttackTimer = kAttackTime;


				// 特殊バブルをランダムに決定
				randomIndex =
					rand() % kMaxGimmick_GreatTechnique_Bubble;

				float mapWidth = kBossMapWidth * kTileSize;
				float mapHeight = kBossMapHeight * kTileSize;

				float margin = 150.0f;

				// 左上
				gimmick_greatTechnique_Bubble[0].position =
				{
					margin,
					margin
				};

				// 右上
				gimmick_greatTechnique_Bubble[1].position =
				{
					mapWidth - margin,
					margin
				};

				// 左下
				gimmick_greatTechnique_Bubble[2].position =
				{
					margin,
					mapHeight - margin
				};

				// 右下
				gimmick_greatTechnique_Bubble[3].position =
				{
					mapWidth - margin,
					mapHeight - margin
				};

				// バブルの有効化
				for (int i = 0;
					i < kMaxGimmick_GreatTechnique_Bubble;
					i++)
				{
					gimmick_greatTechnique_Bubble[i].isActive = true;
					gimmick_greatTechnique_Bubble[i].hp = 1;
					gimmick_greatTechnique_Bubble[i].radius =
						kBubbleMinRadius;

					// 特殊バブル
					if (i == randomIndex)
					{
						gimmick_greatTechnique_Bubble[i].hp = 5;
					}
				}


				break;
			}


			//--------------------------------------------
			// 竜巻生成
			//--------------------------------------------
			case AttackType::WaterTornado:
			{
				specialAttackTimer = kWaterTornadoAttackTime;

				for (int i = 0;
					i < kMaxGimmick_GreatTechnique_WaterTornado;
					i++)
				{
					auto& tornado =
						gimmick_greatTechnique_WaterTornado[i];

					// 1セット目だけ有効化
					tornado.isActive = (i < kTornadoPerSet);

					// セット内での番号
					int index = i % kTornadoPerSet;

					// 何セット目かを取得
					int setIndex = i / kTornadoPerSet;

					// 初期角度（セットごとに45度ずらす）
					tornado.angle =
						(2.0f * kPi / kTornadoPerSet) * index
						+ (kPi / 4.0f) * setIndex;
					// 回転速度
					tornado.angleSpeed = 0.03f;

					// ボスからの初期距離
					tornado.orbitRadius = 100.0f;

					// 外側へ広がる速度
					tornado.orbitExpandSpeed = 1.0f;

					// 初期透明度
					tornado.alpha = 255.0f;

					// 初期座標
					tornado.position.x =
						GetPosition().x +
						cosf(tornado.angle) * tornado.orbitRadius;

					tornado.position.y =
						GetPosition().y +
						sinf(tornado.angle) * tornado.orbitRadius;
				}

				break;
			}

			} // switch(attackType) 終了
		}

		break;
	}


	//----------------------------------------------------
	// 大技発動
	//----------------------------------------------------
	case AttackState::ATTACK:
	{
		switch (attackType)
		{

			//--------------------------------------------
// 水の檻の更新
//--------------------------------------------
		case AttackType::WaterCage:
		{
			UpdateWaterCage();

			// 大技終了
			if (specialAttackTimer <= 0)
			{
				waterCage_.isActive = false;
				isPlayerCaptured_ = false;

				// 周囲の敵を消す
				for (int i = 0; i < kCageEnemyCount; i++)
				{
					cageEnemies_[i].isActive = false;
				}

				// 弾を消す
				for (int i = 0; i < kMaxCageBullets; i++)
				{
					cageBullets_[i].isActive = false;
				}

				attackState = AttackState::COOL_DOWN;
				specialAttackTimer = kCoolDownTime;
			}

			break;
		}


		//--------------------------------------------
		// バブル攻撃の更新
		//--------------------------------------------
		case AttackType::BUBBLE:
		{

			// バブル攻撃の進行度（0.0～1.0）
			float t = 1.0f -
				static_cast<float>(specialAttackTimer) /
				static_cast<float>(kAttackTime);

			if (t < 0.0f)
			{
				t = 0.0f;
			}
			else if (t > 1.0f)
			{
				t = 1.0f;
			}

			for (int i = 0;
				i < kMaxGimmick_GreatTechnique_Bubble;
				i++)
			{
				auto& bubble =
					gimmick_greatTechnique_Bubble[i];

				if (!bubble.isActive)
				{
					continue;
				}

				// 線形補間で徐々に大きくする
				bubble.radius =
					(1.0f - t) * kBubbleMinRadius +
					t * kBubbleMaxRadius;
			}

			if (specialAttackTimer <= 0)
			{
				// 爆発状態に移行
				attackState = AttackState::EXPLOSION;
				specialAttackTimer = kBubbleExplosionTime;
			}

			break;
		}


		//--------------------------------------------
		// 竜巻攻撃の更新
		//--------------------------------------------
		case AttackType::WaterTornado:
		{
			for (int i = 0;
				i < kMaxGimmick_GreatTechnique_WaterTornado;
				i++)
			{
				auto& tornado =
					gimmick_greatTechnique_WaterTornado[i];

				if (!tornado.isActive)
				{
					// 大技開始からの経過フレーム
					int elapsedTime =
						kWaterTornadoAttackTime - specialAttackTimer;

					// 何セット目かを取得
					int setIndex = i / kTornadoPerSet;

					// セットごとの出現時間
					int spawnTime = kTornadoSpawnInterval * setIndex;

					// 出現時間に達したら有効化
					if (elapsedTime >= spawnTime)
					{
						tornado.isActive = true;
					}
					else
					{
						continue;
					}
				}

				// ① 角度を増やす
				tornado.angle += tornado.angleSpeed;

				// ② 回転半径を増やす
				tornado.orbitRadius += tornado.orbitExpandSpeed;

				// ③ X座標を更新
				tornado.position.x =
					GetPosition().x +
					cosf(tornado.angle) * tornado.orbitRadius;

				// ④ Y座標を更新
				tornado.position.y =
					GetPosition().y +
					sinf(tornado.angle) * tornado.orbitRadius;

				// ⑤ 徐々に透明にする
				tornado.alpha -=
					(255.0f / kWaterTornadoAttackTime) * 0.7f;

				// 最低限の不透明度を維持する
				if (tornado.alpha < 80.0f)
				{
					tornado.alpha = 80.0f;
				}
				// ⑥ マップの大きさを取得
				float mapWidth = kBossMapWidth * kTileSize;
				float mapHeight = kBossMapHeight * kTileSize;

				// ⑦ 画面外に出たか判定
				bool isOutside =
					tornado.position.x < -tornado.width / 2.0f ||
					tornado.position.x > mapWidth + tornado.width / 2.0f ||
					tornado.position.y < -tornado.height / 2.0f ||
					tornado.position.y > mapHeight + tornado.height / 2.0f;

				// 画面外に出たら再生成
				if (isOutside)
				{
					tornado.alpha = 255.0f;
					tornado.orbitRadius = 100.0f;

					// セット内での番号
					int index = i % kTornadoPerSet;

					// 何セット目かを取得
					int setIndex = i / kTornadoPerSet;

					// 生成角度をずらす
					tornado.angle =
						(2.0f * kPi / kTornadoPerSet) * index
						+ (kPi / 4.0f) * setIndex;
					// 座標を再設定
					tornado.position.x =
						GetPosition().x + cosf(tornado.angle) * tornado.orbitRadius;

					tornado.position.y =
						GetPosition().y + sinf(tornado.angle) * tornado.orbitRadius;
				}


			}

			// 大技終了
			if (specialAttackTimer <= 0)
			{
				for (int i = 0;
					i < kMaxGimmick_GreatTechnique_WaterTornado;
					i++)
				{
					gimmick_greatTechnique_WaterTornado[i].isActive = false;
				}

				attackState = AttackState::COOL_DOWN;
				specialAttackTimer = kCoolDownTime;
			}

			break;
		}

		} // switch(attackType) 終了

		break;
	}
	case AttackState::EXPLOSION:
	{
		if (specialAttackTimer <= 0)
		{
			// 爆発が終了したバブルを消す
			for (int i = 0;
				i < kMaxGimmick_GreatTechnique_Bubble;
				i++)
			{
				gimmick_greatTechnique_Bubble[i].isActive = false;
			}

			// 攻撃後の硬直に移行
			attackState = AttackState::COOL_DOWN;
			specialAttackTimer = kCoolDownTime;
		}

		break;
	}


	//----------------------------------------------------
	// 攻撃後の硬直
	//----------------------------------------------------

	case AttackState::COOL_DOWN:
	{
		if (specialAttackTimer <= 0)
		{
			attackState = AttackState::WAIT;
			specialAttackTimer = kWaitTime;
		}

		break;
	}

	} // switch(attackState) 終了
}


//========================================================
// 【描画】バブル攻撃
//========================================================
void Blue_Boss::Draw_UpdateSpecialAttack(const Camera& camera) const
{
	const bool isExploding = attackState == AttackState::EXPLOSION;
	if (!isExploding && !IsBubbleActive()) {
		return;
	}

	const bool isWarning = !isExploding && specialAttackTimer <= kBubbleWarningTime;
	constexpr int kFoamFramesPerPose = 8;
	constexpr float kFoamDiameterScale = 128.0f / 98.0f;
	const int foamFrame = (kAttackTime - specialAttackTimer) / kFoamFramesPerPose;
	const int explosionFrame = (kBubbleExplosionTime - specialAttackTimer)
		* GameSprites::foamExplosion.frameCount / kBubbleExplosionTime;
	const unsigned int foamTint = isWarning && specialAttackTimer % 20 < 10
		? 0xFF9999FF : WHITE;

	for (const auto& bubble : gimmick_greatTechnique_Bubble) {
		if (!bubble.isActive) {
			continue;
		}

		const Vector2 screen = camera.WorldToScreen(bubble.position);
		if (isWarning || isExploding) {
			const int radius = static_cast<int>(kBubbleExplosionRadius);
			Novice::DrawEllipse(
				static_cast<int>(screen.x), static_cast<int>(screen.y),
				radius, radius, 0.0f, 0xFF000040, kFillModeSolid
			);
		}

		const float foamDiameter = bubble.radius * 2.0f * kFoamDiameterScale;
		if (isExploding) {
			const float explosionDiameter = explosionFrame == 0
				? foamDiameter : kBubbleExplosionRadius * 2.0f;
			GameSprites::foamExplosion.Draw(screen, { explosionDiameter, explosionDiameter },
				0.0f, explosionFrame);
		} else {
			GameSprites::foam.Draw(screen, { foamDiameter, foamDiameter }, 0.0f, foamFrame, foamTint);
		}
	}
}


//========================================================
// 【描画】竜巻攻撃
//========================================================
void Blue_Boss::Draw_UpdateSpecialAttack_2(
	const Camera& camera) const
{
	for (int i = 0;
		i < kMaxGimmick_GreatTechnique_WaterTornado;
		i++)
	{
		const auto& tornado =
			gimmick_greatTechnique_WaterTornado[i];

		if (!tornado.isActive)
		{
			continue;
		}

		const Vector2 screen = camera.WorldToScreen(tornado.position);
		constexpr int kFramesPerPose = 6;
		const int spawnTime = kTornadoSpawnInterval * (i / kTornadoPerSet);
		const int elapsed = kWaterTornadoAttackTime - specialAttackTimer - spawnTime;
		const int pose = (elapsed / kFramesPerPose)
			% static_cast<int>(std::size(GameSprites::waterTornado));
		const unsigned int color = 0xFFFFFF00u | static_cast<unsigned int>(tornado.alpha);
		GameSprites::waterTornado[pose].Draw(screen, { tornado.width, tornado.height }, 0.0f, 0, color);
	}
}


//========================================================
// ボス描画
//========================================================
void Blue_Boss::Draw(const Camera& camera)
{
	// 共通の本体・全方位弾・ワープ演出
	Boss::Draw(camera);

	// 水の檻の弾
	for (int i = 0; i < kMaxCageBullets; i++)
	{
		if (cageBullets_[i].isActive)
		{
			Vector2 bulletScreenPosition =
				camera.WorldToScreen(cageBullets_[i].position);

			Novice::DrawEllipse(
				static_cast<int>(bulletScreenPosition.x),
				static_cast<int>(bulletScreenPosition.y),
				static_cast<int>(cageBullets_[i].radius),
				static_cast<int>(cageBullets_[i].radius),
				0.0f,
				WHITE,
				kFillModeSolid
			);
		}
	}

	// バブル攻撃描画
	Draw_UpdateSpecialAttack(camera);

	// 竜巻攻撃描画
	Draw_UpdateSpecialAttack_2(camera);

	// 水の檻描画
	DrawWaterCage(camera);


	// デバッグ表示
	Novice::ScreenPrintf(
		10, 30,
		"Timer : %d",
		specialAttackTimer
	);

	Novice::ScreenPrintf(
		10, 50,
		"State : %d",
		static_cast<int>(attackState)
	);

	Novice::ScreenPrintf(
		10, 70,
		"AttackType : %d",
		static_cast<int>(attackType)
	);

	Novice::ScreenPrintf(
		10, 90, "Tornado Active : %d",
		gimmick_greatTechnique_WaterTornado[0].isActive
	);

	Novice::ScreenPrintf(
		10, 110, "Tornado Alpha : %.1f",
		gimmick_greatTechnique_WaterTornado[0].alpha
	);
}

//========================================================
// 水の檻の生成
//========================================================
void Blue_Boss::InitWaterCage(Vector2 playerPosition)
{
	waterCage_.position = playerPosition;
	// 敵がマップの外に出ないための余白
	const float margin = 280.0f;

	const float mapWidth =
		kBossMapWidth * kTileSize;

	const float mapHeight =
		kBossMapHeight * kTileSize;

	// X座標の制限
	if (waterCage_.position.x < margin)
	{
		waterCage_.position.x = margin;
	}
	else if (waterCage_.position.x > mapWidth - margin)
	{
		waterCage_.position.x = mapWidth - margin;
	}

	// Y座標の制限
	if (waterCage_.position.y < margin)
	{
		waterCage_.position.y = margin;
	}
	else if (waterCage_.position.y > mapHeight - margin)
	{
		waterCage_.position.y = mapHeight - margin;
	}

	waterCage_.radius = 180.0f;
	waterCage_.alpha = 0.0f;
	interceptCount_ = 0;
	waterCage_.isActive = true;

	isPlayerCaptured_ = true;

	cageCaptureTimer_ = kCageCaptureTime;
	cageShotTimer_ = 0;

	// 周囲の敵を配置
	for (int i = 0; i < kCageEnemyCount; i++)
	{
		float angle =
			2.0f * kPi / kCageEnemyCount * i;

		float distance = 250.0f;

		cageEnemies_[i].position.x =
			waterCage_.position.x +
			cosf(angle) * distance;

		cageEnemies_[i].position.y =
			waterCage_.position.y +
			sinf(angle) * distance;

		cageEnemies_[i].radius = 20.0f;
		cageEnemies_[i].isActive = false;
	}
}


//========================================================
// 水の檻の更新
//========================================================
void Blue_Boss::UpdateWaterCage()
{
	if (!waterCage_.isActive)
	{
		return;
	}

	// 捕獲演出
	if (cageCaptureTimer_ > 0)
	{
		cageCaptureTimer_--;

		// 徐々に檻を小さくする
		waterCage_.radius -=
			110.0f / kCageCaptureTime;

		// 徐々に不透明にする
		waterCage_.alpha +=
			180.0f / kCageCaptureTime;

		return;
	}

	// 檻のサイズを固定
	waterCage_.radius = 70.0f;
	waterCage_.alpha = 180.0f;

	// 周囲の敵を有効化
	for (int i = 0; i < kCageEnemyCount; i++)
	{
		cageEnemies_[i].isActive = true;
	}

	// 弾の発射タイマー
	cageShotTimer_--;

	if (cageShotTimer_ <= 0)
	{
		cageShotTimer_ = kCageShotInterval;

		// 全ての敵からプレイヤーへ弾を発射
		// 発射する敵をランダムに選択
		int index = rand() % kCageEnemyCount;

		// 選択された敵から弾を発射
		FireCageBullet(
			cageEnemies_[index].position,
			waterCage_.position
		);
	}
}


//========================================================
// 弾の生成
//========================================================
void Blue_Boss::FireCageBullet(
	Vector2 start,
	Vector2 target)
{
	for (int i = 0; i < kMaxCageBullets; i++)
	{
		if (cageBullets_[i].isActive)
		{
			continue;
		}

		Vector2 direction =
		{
			target.x - start.x,
			target.y - start.y
		};

		float length = sqrtf(
			direction.x * direction.x +
			direction.y * direction.y
		);

		if (length <= 0.0f)
		{
			return;
		}

		// 正規化
		direction.x /= length;
		direction.y /= length;

		float speed = 5.0f;

		cageBullets_[i].position = start;

		cageBullets_[i].velocity =
		{
			direction.x * speed,
			direction.y * speed
		};

		cageBullets_[i].radius = 8.0f;
		cageBullets_[i].isActive = true;

		break;
	}
}


//========================================================
// 弾の更新
//========================================================
void Blue_Boss::UpdateCageBullets()
{
	if (!waterCage_.isActive)
	{
		return;
	}

	for (int i = 0; i < kMaxCageBullets; i++)
	{
		auto& bullet = cageBullets_[i];

		if (!bullet.isActive)
		{
			continue;
		}

		bullet.position.x += bullet.velocity.x;
		bullet.position.y += bullet.velocity.y;

		// 檻の中心までの距離
		float dx =
			bullet.position.x - waterCage_.position.x;

		float dy =
			bullet.position.y - waterCage_.position.y;

		float distance = sqrtf(dx * dx + dy * dy);

		// 中心に到達したら弾を消す
		if (distance <= 10.0f)
		{
			bullet.isActive = false;
		}
	}
}


//========================================================
// 水の檻の描画
//========================================================
void Blue_Boss::DrawWaterCage(
	const Camera& camera) const
{
	if (!waterCage_.isActive)
	{
		return;
	}

	Vector2 screenPosition =
		camera.WorldToScreen(waterCage_.position);

	unsigned int color =
		0x00AAFF00u |
		static_cast<unsigned int>(waterCage_.alpha);

	// 水の檻の内部
	Novice::DrawEllipse(
		static_cast<int>(screenPosition.x),
		static_cast<int>(screenPosition.y),
		static_cast<int>(waterCage_.radius),
		static_cast<int>(waterCage_.radius),
		0.0f,
		0x00AAFF30,
		kFillModeSolid
	);

	// 水の檻の外枠
	Novice::DrawEllipse(
		static_cast<int>(screenPosition.x),
		static_cast<int>(screenPosition.y),
		static_cast<int>(waterCage_.radius),
		static_cast<int>(waterCage_.radius),
		0.0f,
		color,
		kFillModeWireFrame
	);

	// 周囲の敵の描画
	for (int i = 0; i < kCageEnemyCount; i++)
	{
		if (!cageEnemies_[i].isActive)
		{
			continue;
		}

		Vector2 enemyScreenPosition =
			camera.WorldToScreen(
				cageEnemies_[i].position
			);

		Novice::DrawEllipse(
			static_cast<int>(enemyScreenPosition.x),
			static_cast<int>(enemyScreenPosition.y),
			static_cast<int>(cageEnemies_[i].radius),
			static_cast<int>(cageEnemies_[i].radius),
			0.0f,
			0x0088FFFF,
			kFillModeSolid
		);
	}
}
bool Blue_Boss::TryInterceptCageBullet(
	Vector2 attackCenter,
	Vector2 attackHalfSize)
{
	// 拘束中でなければ迎撃しない
	if (!isPlayerCaptured_)
	{
		return false;
	}

	for (int i = 0; i < kMaxCageBullets; i++)
	{
		// 使用していない弾は無視
		if (!cageBullets_[i].isActive)
		{
			continue;
		}

		// プレイヤーの攻撃と弾の当たり判定
		if (collision::IntersectsBoxEllipse(
			attackCenter,
			attackHalfSize,
			cageBullets_[i].position,
			{
				cageBullets_[i].radius,
				cageBullets_[i].radius
			}))
		{
			cageBullets_[i].isActive = false;

			interceptCount_++;

			// 必要な迎撃数に到達した場合
			if (interceptCount_ >= kRequiredInterceptCount)
			{
				BreakWaterCage();
			}

			return true;
		}
	}

	return false;
}

bool Blue_Boss::CheckCageBulletHit(
	Vector2 playerPosition,
	Vector2 playerHalfSize)
{
	if (!isPlayerCaptured_)
	{
		return false;
	}

	for (int i = 0; i < kMaxCageBullets; i++)
	{
		// 無効な弾は無視
		if (!cageBullets_[i].isActive)
		{
			continue;
		}

		// プレイヤーと弾の当たり判定
		if (collision::IntersectsBoxEllipse(
			playerPosition,
			playerHalfSize,
			cageBullets_[i].position,
			{
				cageBullets_[i].radius,
				cageBullets_[i].radius
			}))
		{
			// 当たった弾を消す
			cageBullets_[i].isActive = false;

			return true;
		}
	}

	return false;
}

void Blue_Boss::BreakWaterCage()
{
	// 檻を解除
	waterCage_.isActive = false;
	isPlayerCaptured_ = false;

	// 周囲の敵を消す
	for (int i = 0; i < kCageEnemyCount; i++)
	{
		cageEnemies_[i].isActive = false;
	}

	// 水の檻の弾を消す
	for (int i = 0; i < kMaxCageBullets; i++)
	{
		cageBullets_[i].isActive = false;
	}

	// 共通弾も消す
	ClearBullets();

	// ブレイク状態に変更
	attackState = AttackState::STUNNED;
	specialAttackTimer = kStunnedTime;
}

bool Blue_Boss::IsStunned() const
{
	return attackState == AttackState::STUNNED;
}

bool Blue_Boss::IsWaterTornadoHit(
	Vector2 playerPosition,
	Vector2 playerHalfSize
) const
{
	for (int i = 0;
		i < kMaxGimmick_GreatTechnique_WaterTornado;
		i++)
	{
		const auto& tornado =
			gimmick_greatTechnique_WaterTornado[i];

		// 発生していない竜巻は無視
		if (!tornado.isActive)
		{
			continue;
		}

		// 竜巻の半分のサイズ
		const float halfWidth = tornado.width / 2.0f;
		const float halfHeight = tornado.height / 2.0f;

		// 中心座標同士の距離
		const float distanceX = fabsf(
			playerPosition.x - tornado.position.x
		);

		const float distanceY = fabsf(
			playerPosition.y - tornado.position.y
		);

		// 矩形同士の当たり判定
		if (distanceX <= playerHalfSize.x + halfWidth &&
			distanceY <= playerHalfSize.y + halfHeight)
		{
			return true;
		}
	}

	return false;
}

bool Blue_Boss::IsBubbleActive() const
{
	return attackState == AttackState::ATTACK &&
		attackType == AttackType::BUBBLE;
}

bool Blue_Boss::TryBreakBubble(
	Vector2 attackCenter,
	Vector2 attackHalfSize)
{
	// バブル攻撃中でなければ判定しない
	if (!IsBubbleActive())
	{
		return false;
	}

	for (int i = 0;
		i < kMaxGimmick_GreatTechnique_Bubble;
		i++)
	{
		auto& bubble =
			gimmick_greatTechnique_Bubble[i];

		if (!bubble.isActive)
		{
			continue;
		}

		// 攻撃とバブルの当たり判定
		if (collision::IntersectsBoxEllipse(
			attackCenter,
			attackHalfSize,
			bubble.position,
			{ bubble.radius, bubble.radius }))
		{
			// 攻撃1回につきHPを1減らす
			bubble.hp--;

			if (bubble.hp <= 0)
			{
				bubble.isActive = false;
			}

			// 残っているバブルを確認
			bool isAllBroken = true;

			for (int j = 0;
				j < kMaxGimmick_GreatTechnique_Bubble;
				j++)
			{
				if (gimmick_greatTechnique_Bubble[j].isActive)
				{
					isAllBroken = false;
					break;
				}
			}

			// 全バブルを破壊した場合
			if (isAllBroken)
			{
				BreakBubbleAttack();
			}

			return true;
		}
	}

	return false;
}

void Blue_Boss::BreakBubbleAttack()
{
	ClearBullets();

	attackState = AttackState::STUNNED;
	specialAttackTimer = kStunnedTime;
}

bool Blue_Boss::IsBubbleExplosionHit(
	Vector2 playerPosition,
	Vector2 playerHalfSize
) const
{
	// 爆発中でなければ判定しない
	if (attackState != AttackState::EXPLOSION)
	{
		return false;
	}

	for (int i = 0;
		i < kMaxGimmick_GreatTechnique_Bubble;
		i++)
	{
		const auto& bubble =
			gimmick_greatTechnique_Bubble[i];

		// 破壊済みのバブルは無視
		if (!bubble.isActive)
		{
			continue;
		}

		// 爆発とプレイヤーの当たり判定
		if (collision::IntersectsBoxEllipse(
			playerPosition,
			playerHalfSize,
			bubble.position,
			{
				kBubbleExplosionRadius,
				kBubbleExplosionRadius
			}))
		{
			return true;
		}
	}

	return false;
}

void Blue_Boss::DrawBody(Vector2 screen, int drawRadius) const
{
	const float diameter = drawRadius * 2.0f;

	GameSprites::blueBoss[animationFrame_].Draw(
		screen,
		{ diameter, diameter }
	);
}
void Blue_Boss::UpdateAnimation()
{
	animationTimer_++;

	if (animationTimer_ >= kAnimationInterval)
	{
		animationTimer_ = 0;

		animationFrame_ =
			(animationFrame_ + 1) % kAnimationFrameCount;
	}
}