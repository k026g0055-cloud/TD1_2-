#include "Player.h"
#include "Camera.h"
#include "Map.h"

#include <Novice.h>
#include <math.h>

#include<Xinput.h>
#pragma comment(lib, "Xinput.lib")

void Player::Initialize()
{
	position_ = { 640.0f, 360.0f };
	direction_ = { 0.0f, 1.0f };
	hp_ = 5;
	state_ = NORMAL;
	attackTimer_.Reset();
	attackDamage_ = 0;
	isAttackActive = false;
	hasAttackHit_ = false;
	attackSize = { 0.0f,0.0f };
	attackPosition = { 0.0f,0.0f };
	isInvincible_ = false;
	invincibleTimer_.Reset();

	for (int i = 0; i < kMaxBullets; i++)
	{
		bullets_[i] = {};
	}
}

void Player::Update(const InputManager& input, const Map& map)
{
	switch (state_)
	{
	case Player::NORMAL:
	{
		UpdateMove(input, map);

		if (input.IsButtonTrigger(XINPUT_GAMEPAD_A) ||
			input.IsKeyTrigger(DIK_K))
		{
			state_ = ATTACK_A;
			attackTimer_.Start(15);

			attackDamage_ = 20;
			attackSize = { 60.0f,60.0f };
			isAttackActive = false;
			hasAttackHit_ = false;
		}
		else if (input.IsButtonTrigger(XINPUT_GAMEPAD_B) ||
				input.IsKeyTrigger(DIK_L))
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
		UpdateAttackA();
		break;
	}

	case Player::ATTACK_B:
	{
		UpdateAttackB();
		break;
	}
	}

	UpdateBullets();
	UpdateInvincible();

}



void Player::UpdateMove(const InputManager& input, const Map& map)
{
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
	// ワールド座標からスクリーン座標へ
	Vector2 screenPosition = camera.WorldToScreen(position_);

	float drawX = screenPosition.x - size_.x / 2.0f;
	float drawY = screenPosition.y - size_.y / 2.0f;

	// プレイヤー描画
	if (invincibleTimer_.GetElapsed() % 10 < 5)
	{
		Novice::DrawBox(
		static_cast<int>(drawX),
		static_cast<int>(drawY),
		static_cast<int>(size_.x),
		static_cast<int>(size_.y),
		0.0f, BLUE, kFillModeSolid
		);

		// 向き表示
		Novice::DrawLine(
			static_cast<int>(screenPosition.x),
			static_cast<int>(screenPosition.y),
			static_cast<int>(screenPosition.x + direction_.x * 40.0f),
			static_cast<int>(screenPosition.y + direction_.y * 40.0f),
			WHITE
		);
	}
	

	if (isAttackActive)
	{
		Vector2 screenAttackPosition =
			camera.WorldToScreen(attackPosition);

		// 攻撃判定の左上の座標を計算

		float attackDrawX = screenAttackPosition.x - attackSize.x / 2.0f;
		float attackDrawY = screenAttackPosition.y - attackSize.y / 2.0f;

		// DrawBoxで攻撃判定を描画
		Novice::DrawBox(
			static_cast<int>(attackDrawX),
			static_cast<int>(attackDrawY),
			static_cast<int>(attackSize.x),
			static_cast<int>(attackSize.y),
			0.0f, RED, kFillModeWireFrame
		);

	}

	DrawBullets(camera);

}

void Player::UpdateAttackA()
{
	attackTimer_.Update();

	int elapsed = attackTimer_.GetElapsed();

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

void Player::UpdateAttackB()
{
	attackTimer_.Update();

	int elapsed = attackTimer_.GetElapsed();

	if (elapsed == 10)
	{
		SpawnBullet();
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

void Player::SpawnBullet()
{
	for (int i = 0;i < kMaxBullets;i++)
	{
		if (!bullets_[i].isActive)
		{
			bullets_[i].radius = 10.0f;
			float distance = size_.x / 2.0f + bullets_[i].radius;

			bullets_[i].position.x = position_.x + direction_.x * distance;
			bullets_[i].position.y = position_.y + direction_.y * distance;

			bullets_[i].velocity.x = direction_.x * bulletSpeed_;
			bullets_[i].velocity.y = direction_.y * bulletSpeed_;

			bullets_[i].lifeTime = 60;
			bullets_[i].isActive = true;
			bullets_[i].damage = attackDamage_;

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
			Vector2 screenPosition = camera.WorldToScreen(bullets_[i].position);

			Novice::DrawEllipse(
				static_cast<int>(screenPosition.x),
				static_cast<int>(screenPosition.y),
				static_cast<int>(bullets_[i].radius),
				static_cast<int>(bullets_[i].radius),
				0.0f, RED, kFillModeSolid
			);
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

void Player::TakeDamage(int damage)
{
	if (isInvincible_)
	{
		return;
	}
	else
	{
		// HPから受けたダメージを引く
		hp_ -= damage;
		// HPが0未満になったら0にする
		if (hp_ <= 0)
		{
			hp_ = 0;
		}

		//無敵
		isInvincible_ = true;
		invincibleTimer_.Start(60);

	}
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