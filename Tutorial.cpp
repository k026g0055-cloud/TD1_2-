#include "Tutorial.h"
#include "Collision.h"
#include "GameSprites.h"
#include "inputManager.h"
#include "Player.h"
#include "QTESystem.h"

#include <Novice.h>

namespace {
	constexpr Vector2 kDummyPosition{ 760.0f, 560.0f };
	constexpr Vector2 kPlayerStart{ kDummyPosition.x, kDummyPosition.y - 140.0f };
	constexpr Vector2 kDummySize{ 80.0f, 80.0f };
	constexpr float kDummyRadius = 30.0f;
	constexpr int kQteResultFrames = 120;
	constexpr float kPracticeWidth = static_cast<float>(kWindowWidth);
	constexpr float kPracticeHeight = static_cast<float>(kWindowHeight);
}

void Tutorial::Initialize(Player& player, QTESystem& qte) {
	hasHitPracticeDummy_ = false;
	isComplete_ = false;
	returnToTitleSelected_ = true;
	qteResultTimer_.Reset();
	qte.Reset();
	player.Initialize();
	player.SetPosition(kPlayerStart);
	camera_.Initialize(kPracticeWidth, kPracticeHeight);
}

bool Tutorial::Update(
    const InputManager& input,
    const Map& map,
    Player& player,
    QTESystem& qte,
    SoundManager& sound)
{
    const bool confirmPressed =
        input.IsKeyTrigger(DIK_SPACE) ||
        input.IsButtonTrigger(XINPUT_GAMEPAD_A);

    // チュートリアル終了画面
    if (isComplete_)
    {
        if (input.IsKeyTrigger(DIK_UP) ||
            input.IsKeyTrigger(DIK_W) ||
            input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_UP))
        {
            if (!returnToTitleSelected_)
            {
                returnToTitleSelected_ = true;
                sound.PlaySE(SE_SELECT);
            }
        }
        else if (input.IsKeyTrigger(DIK_DOWN) ||
                 input.IsKeyTrigger(DIK_S) ||
                 input.IsButtonTrigger(XINPUT_GAMEPAD_DPAD_DOWN))
        {
            if (returnToTitleSelected_)
            {
                returnToTitleSelected_ = false;
                sound.PlaySE(SE_SELECT);
            }
        }

        if (!confirmPressed)
        {
            return false;
        }

        // 決定音
        sound.PlaySE(SE_DECISION);

        if (returnToTitleSelected_)
        {
            return true;
        }

        Initialize(player, qte);
        return false;
    }

    if (qte.IsPlaying())
    {
        qte.Update(input, sound);
        if (qte.IsSuccess() || qte.IsFailed())
        {
            qteResultTimer_.Start(kQteResultFrames);
        }
        return false;
    }

    if (qte.IsSuccess() || qte.IsFailed())
    {
        qteResultTimer_.Update();
        if (!qteResultTimer_.IsFinished())
        {
            return false;
        }

        if (qte.GetMode() == QTE_ADVANCED)
        {
            isComplete_ = true;
        }
        else
        {
            qte.Start(qte.IsSuccess() ? QTE_ADVANCED : QTE_BEGINNER);
        }
        return false;
    }

    // プレイヤー更新
    player.Update(input, map, sound);
    player.ResolveCircleCollision(kDummyPosition, kDummyRadius);
    player.ClampToArea(kPracticeWidth, kPracticeHeight);
    if (player.IsAttackActive()) {
        player.UpdateAttackPosition();
    }

    const bool hadHitPracticeDummy = hasHitPracticeDummy_;
    for (int i = 0; i < player.GetMaxBullets(); ++i) {
        if (!player.IsBulletActive(i)) {
            continue;
        }
        const float radius = player.GetBulletRadius(i);
        if (collision::IntersectsBoxEllipse(
            player.GetBulletPosition(i), { radius, radius },
            kDummyPosition, { kDummyRadius, kDummyRadius })) {
            player.DeactivateBullet(i);
            hasHitPracticeDummy_ = true;
            sound.PlaySE(SE_BOSS_DAMAGE);
        }
    }

    if (hasHitPracticeDummy_)
    {
        // 命中したフレームを描画し、近接攻撃の判定が終わってからQTEへ進む。
        if (hadHitPracticeDummy && !player.IsAttackActive())
        {
            qte.Start(QTE_BEGINNER);
        }

        return false;
    }

    if (!player.IsAttackActive() || player.HasAttackHit())
    {
        return false;
    }

    const Vector2 attackSize = player.GetAttackSize();

    const Vector2 attackHalfSize = {
        attackSize.x * 0.5f,
        attackSize.y * 0.5f
    };

    // 練習用の敵との当たり判定
    if (collision::IntersectsBoxEllipse(
        player.GetAttackPosition(),
        attackHalfSize,
        kDummyPosition,
        { kDummyRadius, kDummyRadius }))
    {
        player.SetAttackHit();
        hasHitPracticeDummy_ = true;

        // 攻撃が当たった音
        sound.PlaySE(SE_BOSS_DAMAGE);
    }

    return false;
}

void Tutorial::Draw(const Player& player, const QTESystem& qte) const {
	GameSprites::practiceDummy.Draw(camera_.WorldToScreen(kDummyPosition), kDummySize);
	player.Draw(camera_);

	if (isComplete_) {
		GameSprites::tutorialCompletion.Draw(
			{ kPracticeWidth * 0.5f, kPracticeHeight * 0.5f },
			{ kPracticeWidth, kPracticeHeight }
		);
		const int cursorY = returnToTitleSelected_ ? 394 : 574;
		Novice::DrawBox(370, cursorY, 16, 16, 0.0f, WHITE, kFillModeSolid);
		return;
	}

	if (qte.IsPlaying() || qte.IsSuccess() || qte.IsFailed()) {
		qte.Draw();
		return;
	}

	GameSprites::attackMethod.Draw({ 208.0f, 100.0f }, { 320.0f, 128.0f });
}
