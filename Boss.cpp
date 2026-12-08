#include "Boss.h"
#include "Camera.h"
#include "Collision.h"

#include <Novice.h>
#include <cmath>
#include <cstdlib>

namespace {
	const float kPi = 3.14f;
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

Boss::Boss() {
	position_ = { 640.0f,150.0f };
	radius_ = 30.0f;

	warpTimer_ = 180;	// ワープタイマー
	attackTimer_ = 120;	// 攻撃タイマー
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
void Boss::Update() {

	//ワープまでの時間を減らす
	warpTimer_--;
	if (warpTimer_ <= 0) {
		Warp();
		warpTimer_ = 180;
	}

	//全方位弾発射の時間を減らす
	attackTimer_--;
	if (attackTimer_ <= 0) {
		FireRadialBullets();
		attackTimer_ = 120;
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
	} else if (isWarpWarning_) {
		//特殊攻撃が始まったら、次の待機時に予告を最初から出す
		warpTimer_.Start(kWarpWanringFrames + 1);
		isWarpWarning_ = false;
	}
	if (canWalk && !isWarpWarning_ && !warpedThisFrame && 
		warpArrivalTimer_.IsFinished()) {
		UpdateMovement();
	}

	//弾の移動
	for (int i = 0;i < kMaxBullets;i++) {
		if (!bullets_[i].isActive) {
			continue;
		}
		bullets_[i].position.x += bullets_[i].velocity.x;
		bullets_[i].position.y += bullets_[i].velocity.y;

		//画面外に出たら弾を消す
		if (bullets_[i].position.x<-bullets_[i].radius ||
			bullets_[i].position.x>kScreenWidth + bullets_[i].radius ||
			bullets_[i].position.y<-bullets_[i].radius ||
			bullets_[i].position.y>kScreenHeight + bullets_[i].radius) {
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

void Boss::Warp() {
	//画面端に寄りすぎない範囲へランダムワープ
	position_.x = static_cast<float>(100 + rand() % 1080);
	position_.y = static_cast<float>(80 + rand() % 300);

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

void Boss::Draw() {
	//ボス
	Novice::DrawEllipse(
		static_cast<int>(position_.x),
		static_cast<int>(position_.y),
		static_cast<int>(radius_),
		static_cast<int>(radius_),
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

	const float kSmallScale = 0.3f;
	float scale = 1.0f;

	if (isWarpWarning_) {
		const float t = static_cast<float>(warpTimer_.GetRemaining())
			/ kWarpWanringFrames;
		scale = kSmallScale + (1.0f - kSmallScale) * t;
	} else if (!warpArrivalTimer_.IsFinished()) {
		const float t = static_cast<float>(warpArrivalTimer_.GetElapsed())
			/ kWarpArrivalFrames;
		scale = kSmallScale + (1.0f - kSmallScale) * t;
	}
	const int drawRadius = static_cast<int>(radius_ * scale);

	Novice::DrawEllipse(
		static_cast<int>(bossScreenPosition.x),
		static_cast<int>(bossScreenPosition.y),
		drawRadius,drawRadius,
		0.0f,
		RED,
		kFillModeSolid
	);

	//弾
	for (int i = 0;i < kMaxBullets;i++) {
		if (bullets_[i].isActive) {
			Novice::DrawEllipse(
				static_cast<int>(bullets_[i].position.x),
				static_cast<int>(bullets_[i].position.y),
				static_cast<int>(bullets_[i].radius),
				static_cast<int>(bullets_[i].radius),
				0.0f,
				WHITE,
				kFillModeSolid
			);
		}
	}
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
	const int margin = 100;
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