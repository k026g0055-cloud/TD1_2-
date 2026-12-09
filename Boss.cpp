#include "Boss.h"
#include "Camera.h"
#include "Collision.h"
#include "GameSprites.h"

#include <Novice.h>
#include <cmath>
#include <cstdlib>

namespace {
	const float kPi = 3.14159265f;

	int randomFrame(int minSecond, int maxSecond) {
		int minFrame = minSecond * 60;
		int maxFrame = maxSecond * 60;

		return minFrame +
			rand() % (maxFrame - minFrame + 1);
	}

	const int kScreenWidth = 1280;
	const int kScreenHeight = 720;
}

Boss::Boss(float radius) {
	position_ = {
		kBossMapWidth * kTileSize / 2.0f,
		kBossMapHeight * kTileSize / 2.0f
	};
	radius_ = radius;

	moveTarget_ = GetPosition();
	moveSpeed_ = 1.5f;
	moveTimer_ = 0;

	warpTimer_.Start(randomFrame(5, 9));
	attackTimer_.Start(randomFrame(4, 7));

	for (int i = 0;i < kMaxBullets;i++) {
		bullets_[i].position = {};
		bullets_[i].velocity = {};
		bullets_[i].radius = 6.0f;
		bullets_[i].isActive = false;
	}
}
void Boss::Update(bool canUseCommonAttack, bool canWalk) {
	warpArrivalTimer_.Update();

	bool warpedThisFrame = false;
	if (canUseCommonAttack) {
		warpTimer_.Update();
		isWarpWarning_ = warpTimer_.GetRemaining() <= kWarpWanringFrames;

		if (warpTimer_.IsFinished()) {
			Warp();
			warpTimer_.Start(randomFrame(5, 9));
			warpArrivalTimer_.Start(kWarpArrivalFrames);
			isWarpWarning_ = false;
			warpedThisFrame = true;
		}
		if (!isWarpWarning_ && !warpedThisFrame) {
			attackTimer_.Update();
			if (attackTimer_.IsFinished()) {
				FireRadialBullets();
				attackTimer_.Start(randomFrame(4, 7));
			}
		}
	}
	else if (isWarpWarning_) {
		//特殊攻撃が始まったら、次の待機時に予告を最初から出す
		warpTimer_.Start(kWarpWanringFrames + 1);
		isWarpWarning_ = false;
	}
	if (canWalk && !isWarpWarning_ && !warpedThisFrame &&
		warpArrivalTimer_.IsFinished()) {
		UpdateMovement();
	}

	//発射済みの弾は、特殊攻撃中でも移動させる
	for (int i = 0;i < kMaxBullets;i++) {
		if (!bullets_[i].isActive) {
			continue;
		}
		bullets_[i].position.x += bullets_[i].velocity.x;
		bullets_[i].position.y += bullets_[i].velocity.y;

		//画面外に行ったら消滅
		if (bullets_[i].position.x<-bullets_[i].radius ||
			bullets_[i].position.x>
			kBossMapWidth * kTileSize + bullets_[i].radius ||
			bullets_[i].position.y<-bullets_[i].radius ||
			bullets_[i].position.y>
			kBossMapHeight * kTileSize + bullets_[i].radius) {
			bullets_[i].isActive = false;
		}
	}
}

bool Boss::IsRadialBulletHit(Vector2 playerPosition, Vector2 playerHalfSize) const {
	for (const auto& bullet : bullets_) {
		if (!bullet.isActive) {
			continue;
		}
		if (collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize,
			bullet.position, { bullet.radius,bullet.radius })) {
			return true;
		}
	}
	return false;
}

void Boss::Warp()
{
	const int margin = static_cast<int>(radius_) + 32;
	const int mapWidth = kBossMapWidth * kTileSize;
	const int mapHeight = kBossMapHeight * kTileSize;

	position_.x = static_cast<float>(
		margin + rand() % (mapWidth - margin * 2)
	);

	position_.y = static_cast<float>(
		margin + rand() % (mapHeight - margin * 2)
	);

	SelectMoveTarget();
}

void Boss::FireRadialBullets() {
	const int kBulletCount = 16;
	const float kBulletSpeed = 4.0f;

	for (int bulletNumber = 0;bulletNumber < kBulletCount;bulletNumber++) {
		//0~360度を等間隔に分割
		float angle =
			2.0f * kPi * static_cast<float>(bulletNumber) /
			static_cast<float>(kBulletCount);

		//未使用の弾を探す
		for (int i = 0;i < kMaxBullets;i++) {
			if (!bullets_[i].isActive) {
				bullets_[i].position = position_;
				bullets_[i].velocity = {
					std::cos(angle) * kBulletSpeed,
					std::sin(angle) * kBulletSpeed
				};
				bullets_[i].radius = 6.0f;
				bullets_[i].isActive = true;
				break;
			}
		}
	}
}

void Boss::ClearBullets() {
	for (int i = 0;i < kMaxBullets;i++) {
		bullets_[i].isActive = false;
		bullets_[i].position = {};
		bullets_[i].velocity = {};
	}
}

Vector2 Boss::GetPosition() const {
	return position_;
}

void Boss::SetPosition(Vector2 position) {
	position_ = position;
}

void Boss::UpdateMovement()
{

	moveTimer_--;

	Vector2 position = GetPosition();

	Vector2 difference = {
		moveTarget_.x - position.x,
		moveTarget_.y - position.y
	};

	float distance = std::sqrt(
		difference.x * difference.x +
		difference.y * difference.y
	);

	// 目的地へ到着、または移動時間切れ
	if (distance <= moveSpeed_ ||
		moveTimer_ <= 0)
	{
		SelectMoveTarget();
		return;
	}

	Vector2 velocity = {
		difference.x / distance * moveSpeed_,
		difference.y / distance * moveSpeed_
	};

	position.x += velocity.x;
	position.y += velocity.y;

	SetPosition(position);
}

void Boss::Draw(const Camera& camera)
{
	Vector2 bossScreenPosition =
		camera.WorldToScreen(position_);

	DrawBody(bossScreenPosition, GetDrawRadius());


	for (int i = 0; i < kMaxBullets; i++)
	{
		if (!bullets_[i].isActive)
		{
			continue;
		}

		const Bullet& bullet = bullets_[i];
		const Vector2 screen = camera.WorldToScreen(bullet.position);
		const float diameter = bullet.radius * 4.0f;
		const float angle = std::atan2(bullet.velocity.y, bullet.velocity.x);
		GameSprites::enemyBullet.Draw(screen, { diameter, diameter }, angle);
	}
}

int Boss::GetDrawRadius() const {
	const float kSmallScale = 0.3f;
	float scale = 1.0f;

	if (isWarpWarning_) {
		const float t = static_cast<float>(warpTimer_.GetRemaining())
			/ kWarpWanringFrames;
		scale = kSmallScale + (1.0f - kSmallScale) * t;
	}
	else if (!warpArrivalTimer_.IsFinished()) {
		const float t = static_cast<float>(warpArrivalTimer_.GetElapsed())
			/ kWarpArrivalFrames;
		scale = kSmallScale + (1.0f - kSmallScale) * t;
	}
	return static_cast<int>(radius_ * scale);
}

void Boss::DrawBody(Vector2 screen, int drawRadius) const {
	DrawBodyCircle(screen, drawRadius, 0xFFu);
}

void Boss::DrawBodyCircle(Vector2 screen, int drawRadius, unsigned int alpha) {
	Novice::DrawEllipse(
		static_cast<int>(screen.x), static_cast<int>(screen.y),
		drawRadius, drawRadius, 0.0f, (RED & 0xFFFFFF00u) | alpha, kFillModeSolid
	);
}

bool Boss::CheckBulletHit(
	Vector2 playerPosition,
	Vector2 playerSize)
{

	// プレイヤーの矩形の範囲を求める
	float left = playerPosition.x - playerSize.x / 2.0f;
	float right = playerPosition.x + playerSize.x / 2.0f;
	float top = playerPosition.y - playerSize.y / 2.0f;
	float bottom = playerPosition.y + playerSize.y / 2.0f;

	for (int i = 0; i < kMaxBullets; i++)
	{
		// 使用されていない弾は無視
		if (!bullets_[i].isActive)
		{
			continue;
		}

		// 弾の中心に最も近い座標を求める
		Vector2 closestPosition = bullets_[i].position;
		if (closestPosition.x < left)
		{
			closestPosition.x = left;
		}
		else if (closestPosition.x > right)
		{
			closestPosition.x = right;
		}

		if (closestPosition.y < top)
		{
			closestPosition.y = top;
		}
		else if (closestPosition.y > bottom)
		{
			closestPosition.y = bottom;
		}

		// 弾と最も近い座標の距離を求める
		Vector2 diff = {};

		diff.x = bullets_[i].position.x - closestPosition.x;
		diff.y = bullets_[i].position.y - closestPosition.y;
		float distanceSquared =
			diff.x * diff.x + diff.y * diff.y;

		// 当たっていたら弾を消してtrueを返す
		if (distanceSquared <= bullets_[i].radius * bullets_[i].radius)
		{
			bullets_[i].isActive = false;
			return true;
		}
	}

	return false;
}
void Boss::SelectMoveTarget()
{
	const int margin = static_cast<int>(radius_) + 32;
	const int mapWidth = kBossMapWidth * kTileSize;
	const int mapHeight = kBossMapHeight * kTileSize;

	moveTarget_.x = static_cast<float>(
		margin + rand() % (mapWidth - margin * 2)
	);

	moveTarget_.y = static_cast<float>(
		margin + rand() % (mapHeight - margin * 2)
	);

	moveTimer_ = randomFrame(2, 4);
}

float Boss::TurnToward(
	float currentAngle,
	Vector2 origin,
	Vector2 target,
	float maxTurn)
{
	// 目標への角度を計算
	float targetAngle = std::atan2(
		target.y - origin.y,
		target.x - origin.x
	);

	// 現在の角度との差
	float difference = targetAngle - currentAngle;

	// 最短方向に回転するように補正
	while (difference > kPi)
	{
		difference -= 2.0f * kPi;
	}

	while (difference < -kPi)
	{
		difference += 2.0f * kPi;
	}

	// 1フレームの回転量を制限
	if (difference > maxTurn)
	{
		difference = maxTurn;
	}
	else if (difference < -maxTurn)
	{
		difference = -maxTurn;
	}

	return currentAngle + difference;
}

void Boss::TakeDamage(int damage)
{
	// HPからダメージを引く
	hp_ -= damage;
	// HPが0以下になった場合の処理
	if (hp_ <= 0)
	{
		hp_ = 0;
		
	}
}

int Boss::GetHp()const
{
	return hp_;
}

int Boss::GetMaxHp()const
{
	return maxHp_;
}

bool Boss::IsDead()const
{
	return hp_ <= 0;
}

void Boss::DrawHpGauge(
	const GameSprites::Sprite& gaugeSprite
) const
{
	// 枠の描画位置とサイズ
	const Vector2 position = { 640.0f, 656.0f };
	const Vector2 size = { 640.0f, 64.0f };

	// 枠を描画
	GameSprites::bossHpFrame.Draw(position, size);

	// HPの割合
	const float rate =
		static_cast<float>(hp_) /
		static_cast<float>(maxHp_);

	// 残りHPに応じたバーの横幅
	const int currentWidth =
		static_cast<int>(568.0f * rate);

	// バーの描画位置（左上）
	const int drawX = 356;
	const int drawY = 648;

	if (currentWidth > 0)
	{
		Novice::DrawQuad(
			drawX, drawY,
			drawX + currentWidth, drawY,
			drawX, drawY + 16,
			drawX + currentWidth, drawY + 16,
			36, 24,
			currentWidth, 16,
			gaugeSprite.texture,
			WHITE
		);
	}
}


bool Boss::IsMeleeHit(
	Vector2 attackPosition,
	Vector2 attackHalfSize
) const
{
	return collision::IntersectsBoxEllipse(
		attackPosition,
		attackHalfSize,
		position_,
		{ radius_, radius_ }
	);
}

bool Boss::IsBulletHit(
	Vector2 bulletPosition,
	float bulletRadius
) const
{
	// ボスと弾の距離
	Vector2 difference = {
		bulletPosition.x - position_.x,
		bulletPosition.y - position_.y
	};

	// 距離の2乗
	float distanceSquared =
		difference.x * difference.x +
		difference.y * difference.y;

	// 半径の合計
	float radiusSum = radius_ + bulletRadius;

	return distanceSquared <= radiusSum * radiusSum;
}

void Boss::Heal(int amount)
{
	// 撃破済みの場合は回復しない
	if (IsDead() || amount <= 0)
	{
		return;
	}

	hp_ += amount;

	// 最大HPを超えないようにする
	if (hp_ > maxHp_)
	{
		hp_ = maxHp_;
	}
}

float Boss::GetRadius() const
{
	return radius_;
}