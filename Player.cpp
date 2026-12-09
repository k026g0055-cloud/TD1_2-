#include "Player.h"
#include "Camera.h"
#include "Map.h"
#include "GameSprites.h"

#include <Novice.h>
#include <math.h>

#include<Xinput.h>
#pragma comment(lib, "Xinput.lib")

void Player::Initialize()
{
	position_ = { 640.0f, 360.0f };
	direction_ = { 0.0f, 1.0f };
	hp_ = kMaxHp;
	state_ = NORMAL;
	attackTimer_.Reset();
	attackDamage_ = 0;
	isAttackActive = false;
	hasAttackHit_ = false;
	attackSize = { 0.0f,0.0f };
	attackPosition = { 0.0f,0.0f };
	isInvincible_ = false;
	invincibleTimer_.Reset();
	// 歩行アニメーションの初期化
	walkFrame_ = 0;
	walkTimer_ = 0;
	isMoving_ = false;

	for (int i = 0; i < kMaxBullets; i++)
	{
		bullets_[i] = {};
	}
}

void Player::Update(
	const InputManager& input,
	const Map& map,
	SoundManager& sound,
	bool canMove
)
{
	isMoving_ = false;

	switch (state_)
	{
	case Player::NORMAL:
	{
		if (canMove)
		{
			UpdateMove(input, map);
		}
		else
		{
			// 拘束中は方向転換だけ行う
			Vector2 move = input.GetMoveDirection();

			float length = sqrtf(
				move.x * move.x +
				move.y * move.y
			);

			if (length > 0.01f)
			{
				direction_.x = move.x / length;
				direction_.y = move.y / length;
			}
		}

		if (input.IsButtonTrigger(XINPUT_GAMEPAD_A) ||
			input.IsKeyTrigger(DIK_K))
		{
			state_ = ATTACK_A;
			attackTimer_.Start(15);

			attackDamage_ = 30;
			attackSize = { 120.0f,120.0f };
			isAttackActive = false;
			hasAttackHit_ = false;
		}
		else if (canMove &&
		(input.IsButtonTrigger(XINPUT_GAMEPAD_B) ||
		 input.IsKeyTrigger(DIK_L)))
		{
			state_ = ATTACK_B;
			attackTimer_.Start(35);

			attackDamage_ = 10;

			isAttackActive = false;
			hasAttackHit_ = false;
		}
		break;
	}
	case Player::ATTACK_A:
	{
		UpdateAttackA(sound);
		break;
	}

	case Player::ATTACK_B:
	{
		UpdateAttackB(sound);
		break;
	}
	}

	UpdateBullets();
	UpdateInvincible();
	UpdateAnimation();

}



void Player::UpdateMove(const InputManager& input, const Map& map)
{
	Vector2 previousPosition = position_;

	// 移動方向
	Vector2 move = input.GetMoveDirection();

	float halfWidth = size_.x / 2.0f;
	float halfHeight = size_.y / 2.0f;

	// X方向の移動
	float nextX = position_.x + move.x * speed_;

	// マップ外に出ないように制限
	if (nextX < halfWidth)
	{
		nextX = halfWidth;
	}

	if (nextX > map.GetWidth() - halfWidth)
	{
		nextX = map.GetWidth() - halfWidth;
	}

	// X方向の壁判定
	if (!map.IsWallAt(nextX - halfWidth, position_.y - halfHeight) &&
		!map.IsWallAt(nextX + halfWidth - 1.0f, position_.y - halfHeight) &&
		!map.IsWallAt(nextX - halfWidth, position_.y + halfHeight - 1.0f) &&
		!map.IsWallAt(nextX + halfWidth - 1.0f, position_.y + halfHeight - 1.0f))
	{
		position_.x = nextX;
	}

	// Y方向の移動
	float nextY = position_.y + move.y * speed_;

	if (nextY < halfHeight)
	{
		nextY = halfHeight;
	}

	if (nextY > map.GetHeight() - halfHeight)
	{
		nextY = map.GetHeight() - halfHeight;
	}

	// Y方向の壁判定
	if (!map.IsWallAt(position_.x - halfWidth, nextY - halfHeight) &&
		!map.IsWallAt(position_.x + halfWidth - 1.0f, nextY - halfHeight) &&
		!map.IsWallAt(position_.x - halfWidth, nextY + halfHeight - 1.0f) &&
		!map.IsWallAt(position_.x + halfWidth - 1.0f, nextY + halfHeight - 1.0f))
	{
		position_.y = nextY;
	}

	float moveLength = sqrtf(
		move.x * move.x + move.y * move.y
	);

	if (moveLength > 0.01f)
	{
		direction_.x = move.x / moveLength;
		direction_.y = move.y / moveLength;
	}

	// 実際に移動したか判定
	isMoving_ =
		position_.x != previousPosition.x ||
		position_.y != previousPosition.y;

}

void Player::ClampToArea(float areaWidth, float areaHeight)
{
	const float halfWidth = size_.x / 2.0f;
	const float halfHeight = size_.y / 2.0f;

	if (position_.x < halfWidth)
	{
		position_.x = halfWidth;
	}
	else if (position_.x > areaWidth - halfWidth)
	{
		position_.x = areaWidth - halfWidth;
	}

	if (position_.y < halfHeight)
	{
		position_.y = halfHeight;
	}
	else if (position_.y > areaHeight - halfHeight)
	{
		position_.y = areaHeight - halfHeight;
	}
}


void Player::Draw(const Camera& camera) const
{
	Vector2 screenPosition =
		camera.WorldToScreen(position_);

	// プレイヤー描画
	if (!isInvincible_ ||
		invincibleTimer_.GetElapsed() % 10 < 5)
	{
		DrawPlayer(screenPosition);
	}

	// 近接攻撃エフェクト
	DrawAttackEffect(camera);

	// 弾の描画
	DrawBullets(camera);
}

void Player::UpdateAttackA(SoundManager& sound)
{
	attackTimer_.Update();

	int elapsed = attackTimer_.GetElapsed();

	// 攻撃判定が発生した瞬間
	if (elapsed == 3)
	{
		sound.PlaySE(SE_ATTACK_A);
	}

	if (elapsed >= 3 && elapsed < 8)
	{
		isAttackActive = true;
		UpdateAttackPosition();
	}
	else
	{
		isAttackActive = false;
	}

	if (attackTimer_.IsFinished())
	{
		state_ = NORMAL;
		isAttackActive = false;
	}
}


void Player::UpdateAttackB(SoundManager& sound)
{
	attackTimer_.Update();

	int elapsed = attackTimer_.GetElapsed();

	if (elapsed == 10)
	{
		SpawnBullet(sound);
	}

	if (attackTimer_.IsFinished())
	{
		state_ = NORMAL;
		isAttackActive = false;
	}
}

Vector2 Player::GetPosition() const
{
	return position_;
}

void Player::UpdateAttackPosition()
{
	float distance = size_.x / 2.0f + attackSize.x / 2.0f;

	attackPosition.x = position_.x + direction_.x * distance;
	attackPosition.y = position_.y + direction_.y * distance;

}

void Player::SpawnBullet(SoundManager& sound)
{
	for (int i = 0; i < kMaxBullets; i++)
	{
		if (!bullets_[i].isActive)
		{
			bullets_[i].radius = 24.0f;

			float distance =
				size_.x / 2.0f + bullets_[i].radius;

			bullets_[i].position.x =
				position_.x + direction_.x * distance;

			bullets_[i].position.y =
				position_.y + direction_.y * distance;

			bullets_[i].velocity.x =
				direction_.x * bulletSpeed_;

			bullets_[i].velocity.y =
				direction_.y * bulletSpeed_;

			bullets_[i].lifeTime = 60;
			bullets_[i].isActive = true;
			bullets_[i].damage = attackDamage_;

			// 発射音の再生
			sound.PlaySE(SE_ATTACK_B);

			break;
		}
	}
}

void Player::UpdateBullets()
{
	for (int i = 0;i < kMaxBullets;i++)
	{
		if (bullets_[i].isActive)
		{
			bullets_[i].position.x += bullets_[i].velocity.x;
			bullets_[i].position.y += bullets_[i].velocity.y;

			bullets_[i].lifeTime--;
			if (bullets_[i].lifeTime <= 0)
			{
				bullets_[i].isActive = false;
			}
		}
	}
}

void Player::DrawBullets(const Camera& camera)const
{
	for (int i = 0;i < kMaxBullets;i++)
	{
		if (bullets_[i].isActive)
		{
			const Bullet& bullet = bullets_[i];
			const Vector2 screen = camera.WorldToScreen(bullet.position);
			const float diameter = bullet.radius * 2.0f;
			const float angle = std::atan2(bullet.velocity.y, bullet.velocity.x);
			GameSprites::playerBullet.Draw(screen, { diameter, diameter }, angle);
		}

	}

}



void Player::SetPosition(Vector2 position) {
	position_ = position;
}

void Player::Debug()
{
	Novice::ScreenPrintf(10, 30, "position {%.2f : %.2f}", position_.x, position_.y);
	Novice::ScreenPrintf(10, 70, "State : %d", static_cast<int>(state_));
	Novice::ScreenPrintf(10, 90, "AttackTimer : %d", attackTimer_.GetElapsed());
}



//プレイヤの当たり判定とカ
bool Player::IsAttackActive()const
{
	return isAttackActive;
}

bool Player::HasAttackHit()const
{
	return hasAttackHit_;
}

Vector2 Player::GetAttackPosition()const
{
	return attackPosition;
}

Vector2 Player::GetAttackSize()const
{
	return attackSize;
}

int Player::GetAttackDamage()const
{
	return attackDamage_;
}

void Player::SetAttackHit()
{
	hasAttackHit_ = true;
}



//弾
int Player::GetMaxBullets()const
{
	return kMaxBullets;
}

bool Player::IsBulletActive(int index)const
{
	return bullets_[index].isActive;
}

Vector2 Player::GetBulletPosition(int index)const
{
	return bullets_[index].position;
}

float Player::GetBulletRadius(int index)const
{
	return bullets_[index].radius;
}

int Player::GetBulletDamage(int index)const
{
	return bullets_[index].damage;
}

void Player::DeactivateBullet(int index)
{
	bullets_[index].isActive = false;
}

Vector2 Player::GetSize()const
{
	return size_;
}

int Player::GetHp()const
{
	return hp_;
}

void Player::TakeDamage(int damage, SoundManager& sound)
{
	// 無敵時間中は処理しない
	if (isInvincible_)
	{
		return;
	}

	// HPを減らす
	hp_ -= damage;

	if (hp_ <= 0)
	{
		hp_ = 0;
	}

	// 被弾音の再生
	sound.PlaySE(SE_PLAYER_DAMAGE);

	// 無敵時間の開始
	isInvincible_ = true;
	invincibleTimer_.Start(60);
}

void Player::UpdateInvincible()
{
	if (isInvincible_)
	{
		invincibleTimer_.Update();
		if (invincibleTimer_.IsFinished())
		{
			isInvincible_ = false;
		}
	}
}

void Player::UpdateAnimation()
{
	if (isMoving_)
	{
		walkTimer_++;

		if (walkTimer_ >= kWalkFrameInterval)
		{
			walkTimer_ = 0;

			walkFrame_++;
			walkFrame_ %= kWalkFrameCount;
		}
	}
	else
	{
		walkTimer_ = 0;
		walkFrame_ = 0;
	}
}

void Player::DrawPlayer(Vector2 screenPosition) const
{
	// 描画サイズ
	Vector2 drawSize = size_;

	// 横方向の入力が大きい場合
	if (fabsf(direction_.x) > fabsf(direction_.y))
	{
		// 左向きの場合は左右反転
		if (direction_.x < 0.0f)
		{
			drawSize.x *= -1.0f;
		}

		GameSprites::playerSide[walkFrame_].Draw(
			screenPosition,
			drawSize
		);
	}
	// 後ろ向き
	else if (direction_.y < 0.0f)
	{
		GameSprites::playerBack[walkFrame_].Draw(
			screenPosition,
			drawSize
		);
	}
	// 正面向き
	else
	{
		const GameSprites::Sprite& sprite = isMoving_
			? GameSprites::playerFront[walkFrame_] : GameSprites::playerIdle;
		sprite.Draw(screenPosition, drawSize);
	}
}

void Player::ResolveCircleCollision(
	Vector2 center,
	float radius)
{
	const float halfWidth = size_.x / 2.0f;
	const float halfHeight = size_.y / 2.0f;

	const float areaWidth =
		static_cast<float>(Map::GetBossWidth());

	const float areaHeight =
		static_cast<float>(Map::GetBossHeight());

	// 外周の壁タイルの厚さ
	const float wallMargin = static_cast<float>(kTileSize);

	// プレイヤーの矩形範囲
	const float left = position_.x - halfWidth;
	const float right = position_.x + halfWidth;
	const float top = position_.y - halfHeight;
	const float bottom = position_.y + halfHeight;

	// 円の中心に最も近い座標
	Vector2 closest = center;

	if (closest.x < left)
	{
		closest.x = left;
	}
	else if (closest.x > right)
	{
		closest.x = right;
	}

	if (closest.y < top)
	{
		closest.y = top;
	}
	else if (closest.y > bottom)
	{
		closest.y = bottom;
	}

	Vector2 difference = {
		closest.x - center.x,
		closest.y - center.y
	};

	float distanceSquared =
		difference.x * difference.x +
		difference.y * difference.y;

	// 重なっていなければ終了
	if (distanceSquared >= radius * radius)
	{
		return;
	}

	// 押し出し先の候補
	Vector2 candidates[5] = {};

	float distance = sqrtf(distanceSquared);

	// 通常の押し出し方向
	if (distance > 0.001f)
	{
		float overlap = radius - distance + 0.1f;

		candidates[0] = {
			position_.x + difference.x / distance * overlap,
			position_.y + difference.y / distance * overlap
		};
	}
	else
	{
		candidates[0] = position_;
	}

	// 左方向
	candidates[1] = {
		center.x - radius - halfWidth - 0.1f,
		position_.y
	};

	// 右方向
	candidates[2] = {
		center.x + radius + halfWidth + 0.1f,
		position_.y
	};

	// 上方向
	candidates[3] = {
		position_.x,
		center.y - radius - halfHeight - 0.1f
	};

	// 下方向
	candidates[4] = {
		position_.x,
		center.y + radius + halfHeight + 0.1f
	};

	bool isFound = false;
	float minDistanceSquared = 0.0f;
	Vector2 bestPosition = position_;

	// 移動可能な押し出し先を探す
	for (int i = 0; i < 5; i++)
	{
		Vector2 candidate = candidates[i];

		// 移動範囲外なら候補から除外
		if (candidate.x - halfWidth < wallMargin ||
			candidate.x + halfWidth > areaWidth - wallMargin ||
			candidate.y - halfHeight < wallMargin ||
			candidate.y + halfHeight > areaHeight - wallMargin)
		{
			continue;
		}

		// 重なったままの候補は使用しない
		if (i == 0 && distance <= 0.001f)
		{
			continue;
		}

		// 現在位置から候補までの距離
		float dx = candidate.x - position_.x;
		float dy = candidate.y - position_.y;

		float moveDistanceSquared =
			dx * dx + dy * dy;

		// 最も移動距離が短い候補を保存
		if (!isFound ||
			moveDistanceSquared < minDistanceSquared)
		{
			isFound = true;
			minDistanceSquared = moveDistanceSquared;
			bestPosition = candidate;
		}
	}

	// 移動可能な候補があれば押し出す
	if (isFound)
	{
		position_ = bestPosition;
	}
}

void Player::DrawHp() const
{
	// ハートの描画サイズ
	const Vector2 heartSize = { 48.0f, 48.0f };

	// 最初のハートの中心座標
	const Vector2 startPosition = { 56.0f, 48.0f };

	// ハート同士の間隔
	const float spacing = 8.0f;

	for (int i = 0; i < kMaxHp; i++)
	{
		Vector2 drawPosition = {
			startPosition.x + i * (heartSize.x + spacing),
			startPosition.y
		};

		if (i < hp_)
		{
			// HPが残っているハート
			GameSprites::heartFull.Draw(
				drawPosition,
				heartSize
			);
		}
		else
		{
			// HPが減ったハート
			GameSprites::heartEmpty.Draw(
				drawPosition,
				heartSize
			);
		}
	}
}

void Player::DrawAttackEffect(const Camera& camera) const
{
	// 近接攻撃中以外は描画しない
	if (state_ != ATTACK_A)
	{
		return;
	}

	// 攻撃の経過フレーム
	int elapsed = attackTimer_.GetElapsed();

	// エフェクトの表示期間
	if (elapsed < 3 || elapsed >= 11)
	{
		return;
	}

	// アニメーション番号
	int frame = (elapsed - 3) / 2;

	// スクリーン座標に変換
	Vector2 screenPosition =
		camera.WorldToScreen(attackPosition);

	// プレイヤーの向きから回転角度を求める
	float angle = atan2f(direction_.y, direction_.x);

	// エフェクトの描画
	GameSprites::attackEffect[frame].Draw(
		screenPosition,
		attackSize,
		angle
	);
}

void Player::DrawUI() const
{
	// アイコンの表示サイズ
	const Vector2 iconSize = { 80.0f, 80.0f };

	// A攻撃の中心座標
	const Vector2 attackAPosition = { 1100.0f, 640.0f };

	// B攻撃の中心座標
	const Vector2 attackBPosition = { 1200.0f, 640.0f };

	// A攻撃アイコン
	GameSprites::attackAIcon.Draw(
		attackAPosition,
		iconSize
	);

	// B攻撃アイコン
	GameSprites::attackBIcon.Draw(
		attackBPosition,
		iconSize
	);
}