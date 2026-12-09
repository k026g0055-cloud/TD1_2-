#pragma once

#include <cmath>
#include <Novice.h>
#include "Vector2.h"

namespace GameSprites {
	struct Sprite {
		const char* path;
		int frameWidth;
		int frameHeight;
		int frameCount = 1;
		int texture = -1;

		void Draw(
			Vector2 center, Vector2 size, float angle = 0.0f,
			int frame = 0, unsigned int color = WHITE
		) const {
			const float halfWidth = size.x * 0.5f;
			const float halfHeight = size.y * 0.5f;
			const float cosAngle = std::cos(angle);
			const float sinAngle = std::sin(angle);
			const Vector2 right = { halfWidth * cosAngle, halfWidth * sinAngle };
			const Vector2 down = { -halfHeight * sinAngle, halfHeight * cosAngle };

			Novice::DrawQuad(
				static_cast<int>(center.x - right.x - down.x),
				static_cast<int>(center.y - right.y - down.y),
				static_cast<int>(center.x + right.x - down.x),
				static_cast<int>(center.y + right.y - down.y),
				static_cast<int>(center.x - right.x + down.x),
				static_cast<int>(center.y - right.y + down.y),
				static_cast<int>(center.x + right.x + down.x),
				static_cast<int>(center.y + right.y + down.y),
				(frame % frameCount) * frameWidth, 0,
				frameWidth, frameHeight, texture, color
			);
		}
	};

	inline Sprite rock{ "./Resources/Images/rock.png", 32, 32 };
	inline Sprite playMap{ "./Resources/Images/PlayMap.png", 1280, 720 };
	inline Sprite pinkEntrance{ "./Resources/Images/pinkEntrance.png", 128, 128 };
	inline Sprite pinkEntranceCleared{ "./Resources/Images/pinkclearAfter.png", 128, 128 };
	inline Sprite blueEntrance{ "./Resources/Images/BlueEntrance.png", 128, 128 };
	inline Sprite blueEntranceCleared{ "./Resources/Images/BlueClaerAfter.png", 128, 128 };
	inline Sprite greenEntrance{ "./Resources/Images/Greenentrance.png", 128, 128 };
	inline Sprite greenEntranceCleared{ "./Resources/Images/GreenClearAfter.png", 128, 128 };
	inline Sprite pauseMenu{ "./Resources/Images/menu.png", 1280, 720 };
	inline Sprite bossClear{ "./Resources/Images/-0011.png", 1280, 720 };
	inline Sprite gameClearRetry{ "./Resources/Images/GameClear_Retry.png", 1280, 720 };
	inline Sprite gameClearTitle{ "./Resources/Images/GameClear_Title.png", 1280, 720 };
	inline Sprite gameOverRetry{ "./Resources/Images/GameOver_RETRY.png", 1280, 720 };
	inline Sprite gameOverTitle{ "./Resources/Images/GameOver_Title.png", 1280, 720 };
	inline Sprite fire{ "./Resources/Images/fire.png", 64, 64, 3 };
	inline Sprite flyMagma{ "./Resources/Images/flyMagma.png", 32, 32, 2 };
	inline Sprite landingMagma{ "./Resources/Images/landingMagma.png", 32, 32, 2 };
	inline Sprite barrierObject{ "./Resources/Images/barrierObject.png", 48, 48 };
	inline Sprite mandragora{ "./Resources/Images/Mandragora.png", 64, 64, 2 };
	inline Sprite mandragoraRight{ "./Resources/Images/MandragoraRight.png", 64, 64, 2 };
	inline Sprite mandragoraBehind{ "./Resources/Images/MandragoraBehind.png", 64, 64, 2 };
	inline Sprite windBullet{ "./Resources/Images/WindBullet.png", 32, 32 };
	inline Sprite windBlade{ "./Resources/Images/WindBlade.png", 32, 32 };
	inline Sprite tornado{ "./Resources/Images/tornado.png", 64, 64, 2 };
	inline Sprite foam{ "./Resources/Images/foam.png", 128, 128, 3 };
	inline Sprite foamExplosion{ "./Resources/Images/foamexplosion.png", 128, 128, 5 };
	inline Sprite waterCage{ "./Resources/Images/waterCage.png", 128, 128 };
	inline Sprite bambooSpike{ "./Resources/Images/bamboo.png", 64, 64, 6 };
	inline Sprite bindingRoots{ "./Resources/Images/root.png", 64, 64, 6 };
	inline Sprite bambooSpikeFinish{ "./Resources/Images/banbooFinish.png", 64, 64 };
	inline Sprite bindingRootsFinish{ "./Resources/Images/rootFinish.png", 64, 64 };
	inline Sprite enemyBullet{ "./Resources/Images/enemyBullett.png", 32, 32 };
	inline Sprite playerIdle{ "./Resources/Images/player_front1.png", 96, 96 };
	inline Sprite playerBullet{ "./Resources/Images/hadoukent.png", 32, 32 };
	inline Sprite practiceDummy{ "./Resources/Images/kakasi.png", 64, 64 };
	inline Sprite attackMethod{ "./Resources/Images/AttackMethod.png", 320, 128 };
	inline Sprite tutorialCompletion{ "./Resources/Images/tutorialCompletion.png", 320, 180 };
	inline Sprite qtePanel{ "./Resources/Images/Qte.png", 350, 175 };
	inline Sprite commandArrow{ "./Resources/Images/commandArrow.png", 32, 32 };
	inline Sprite buttonA{ "./Resources/Images/button_A.png", 32, 32 };
	inline Sprite buttonB{ "./Resources/Images/button_B.png", 32, 32 };
	inline Sprite buttonX{ "./Resources/Images/button_X.png", 32, 32 };
	inline Sprite buttonY{ "./Resources/Images/button_Y.png", 32, 32 };
	inline Sprite keyI{ "./Resources/Images/keyboard_I.png", 32, 32 };
	inline Sprite keyJ{ "./Resources/Images/keyboard_J.png", 32, 32 };
	inline Sprite keyK{ "./Resources/Images/keyboard_K.png", 32, 32 };
	inline Sprite keyL{ "./Resources/Images/keyboard_L.png", 32, 32 };

	// 攻撃アイコン
	inline Sprite attackAIcon{
		"./Resources/Images/attackAIcon.png", 128, 128
	};

	inline Sprite attackBIcon{
		"./Resources/Images/attackBIcon.png", 128, 128
	};
	// キーボード用攻撃アイコン
	inline Sprite attackKIcon{
		"./Resources/Images/attackKIcon.png", 128, 128
	};

	inline Sprite attackLIcon{
		"./Resources/Images/attackLIcon.png", 128, 128
	};


	// プレイヤーのHPアイコン
	inline Sprite heartFull{
		"./Resources/Images/heartFull.png", 64, 64
	};

	inline Sprite heartEmpty{
		"./Resources/Images/heartEmpty.png", 64, 64
	};

	// ボスのHPゲージ
	inline Sprite bossHpFrame{
		"./Resources/Images/bossHpFrame.png", 640, 64
	};

	inline Sprite bossHpPink{
		"./Resources/Images/bossHpPink.png", 640, 64
	};

	inline Sprite bossHpGreen{
		"./Resources/Images/bossHpGreen.png", 640, 64
	};

	inline Sprite bossHpBlue{
		"./Resources/Images/bossHpBlue.png", 640, 64
	};

	// プレイヤー正面
	inline Sprite playerFront[4] = {
		{ "./Resources/Images/player_front1.png", 96, 96 },
		{ "./Resources/Images/player_front2.png", 96, 96 },
		{ "./Resources/Images/player_front3.png", 96, 96 },
		{ "./Resources/Images/player_front4.png", 96, 96 }
	};

	// プレイヤー後ろ
	inline Sprite playerBack[4] = {
		{ "./Resources/Images/player_back1.png", 96, 96 },
		{ "./Resources/Images/player_back2.png", 96, 96 },
		{ "./Resources/Images/player_back3.png", 96, 96 },
		{ "./Resources/Images/player_back4.png", 96, 96 }
	};

	// プレイヤー右向き
	inline Sprite playerSide[4] = {
		{ "./Resources/Images/player_side1.png", 96, 96 },
		{ "./Resources/Images/player_side2.png", 96, 96 },
		{ "./Resources/Images/player_side3.png", 96, 96 },
		{ "./Resources/Images/player_side4.png", 96, 96 }
	};

	// ピンクボスのアニメーション
	inline Sprite pinkBoss[6] = {
		{ "./Resources/Images/BossReD1.png", 256, 256 },
		{ "./Resources/Images/BossReD2.png", 256, 256 },
		{ "./Resources/Images/BossReD3.png", 256, 256 },
		{ "./Resources/Images/BossReD4.png", 256, 256 },
		{ "./Resources/Images/BossReD5.png", 256, 256 },
		{ "./Resources/Images/BossReD6.png", 256, 256 }
	};

	// 緑ボスのアニメーション
	inline Sprite greenBoss[5] = {
		{ "./Resources/Images/bossGreen1.png", 192, 192 },
		{ "./Resources/Images/bossGreen2.png", 192, 192 },
		{ "./Resources/Images/bossGreen3.png", 192, 192 },
		{ "./Resources/Images/bossGreen4.png", 192, 192 },
		{ "./Resources/Images/bossGreen5.png", 192, 192 }
	};


	inline Sprite blueBoss[4] = {
		{ "./Resources/Images/bossBlue1.png", 192,192 },
		{ "./Resources/Images/bossBlue2.png", 192,192 },
		{ "./Resources/Images/bossBlue3.png", 192,192 },
		{ "./Resources/Images/bossBlue4.png", 192,192 }
	};

	inline Sprite waterTornado[] = {
		{ "./Resources/Images/WatorTtornado1.png", 32, 160 },
		{ "./Resources/Images/WatorTtornado2.png", 32, 160 },
		{ "./Resources/Images/WatorTtornado3.png", 32, 160 },
		{ "./Resources/Images/WatorTtornado4.png", 32, 160 }
	};

	// 近接攻撃エフェクト
	inline Sprite attackEffect[4] = {
		{ "./Resources/Images/attackEffect1.png", 128, 128 },
		{ "./Resources/Images/attackEffect2.png", 128, 128 },
		{ "./Resources/Images/attackEffect3.png", 128, 128 },
		{ "./Resources/Images/attackEffect4.png", 128, 128 }
	};

	// 水の檻の弾
	inline Sprite cageBullet[4] = {
		{ "./Resources/Images/cageBullet1.png", 48,48 },
		{ "./Resources/Images/cageBullet2.png", 48,48 },
		{ "./Resources/Images/cageBullet3.png", 48,48 },
		{ "./Resources/Images/cageBullet4.png", 48,48 }
	};

	// 水の檻の周囲の敵
	inline Sprite cageEnemy[4] = {
		{ "./Resources/Images/cageEnemy1.png", 64,64 },
		{ "./Resources/Images/cageEnemy2.png", 64,64 },
		{ "./Resources/Images/cageEnemy3.png", 64,64 },
		{ "./Resources/Images/cageEnemy4.png", 64,64 }
	};


	inline void Load() {
		Sprite* sprites[] = {
			&rock, &fire, &flyMagma, &landingMagma, &barrierObject,
			&mandragora, &mandragoraRight, &mandragoraBehind,
			&windBullet, &windBlade, &tornado, &foam, &foamExplosion, &waterCage, &bambooSpike, &bindingRoots,
			&bambooSpikeFinish, &bindingRootsFinish, &enemyBullet, &playerIdle, &playerBullet,
			&practiceDummy, &attackMethod, &tutorialCompletion, &qtePanel, &commandArrow, &buttonA, &buttonB, &buttonX, &buttonY,
			&keyI, &keyJ, &keyK, &keyL,
			&playMap, &pinkEntrance, &pinkEntranceCleared, &blueEntrance, &blueEntranceCleared,
			&greenEntrance, &greenEntranceCleared, &gameOverRetry, &gameOverTitle,
			&bossClear, &gameClearRetry, &gameClearTitle, &pauseMenu,
			&attackAIcon, &attackBIcon, &heartFull, &heartEmpty,
			// 攻撃アイコン
			& attackAIcon,& attackBIcon,
			& attackKIcon,& attackLIcon,
			
			// プレイヤーのHP
			& heartFull,& heartEmpty,
			
			// ボスのHPゲージ
			& bossHpFrame,& bossHpPink,& bossHpGreen,& bossHpBlue,

		};

		for (Sprite* sprite : sprites) {
			sprite->texture = Novice::LoadTexture(sprite->path);
		}

		for (Sprite& frame : waterTornado) {
			frame.texture = Novice::LoadTexture(frame.path);
		}
		for (Sprite& frame : attackEffect)
		{
			frame.texture = Novice::LoadTexture(frame.path);
		}

		/// プレイヤーの画像読み込み
		for (int i = 0; i < 4; i++)
		{
			playerFront[i].texture =
				Novice::LoadTexture(playerFront[i].path);

			playerBack[i].texture =
				Novice::LoadTexture(playerBack[i].path);

			playerSide[i].texture =
				Novice::LoadTexture(playerSide[i].path);
		}

		// ピンクボスの画像読み込み
		for (int i = 0; i < 6; i++)
		{
			pinkBoss[i].texture =
				Novice::LoadTexture(pinkBoss[i].path);
		}
		// あおボスの画像読み込み
		for (int i = 0; i < 4; i++)
		{
			blueBoss[i].texture =
				Novice::LoadTexture(blueBoss[i].path);
		}

		// 緑ボスの画像読み込み
		for (int i = 0; i < 5; i++)
		{
			greenBoss[i].texture =
				Novice::LoadTexture(greenBoss[i].path);
		}

		// 水の檻の弾の画像読み込み	
		for (Sprite& frame : cageBullet)
		{
			frame.texture = Novice::LoadTexture(frame.path);
		}

		// 小タコの画像読み込み
		for (Sprite& frame : cageEnemy)
		{
			frame.texture = Novice::LoadTexture(frame.path);
		}
	}
}
