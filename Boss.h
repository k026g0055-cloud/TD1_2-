#pragma once
#include "Vector2.h"
#include "GameConfig.h"
#include "GameTimer.h"

class Camera;

namespace GameSprites
{
	struct Sprite;
}

class Boss
{
public:
	static const int kMaxBullets = 100;	// 最大弾数

	struct Bullet {
		Vector2 position;
		Vector2 velocity;
		float radius;
		bool isActive;
	};

	Boss(float radius = 80.0f);
	void Update(bool canUseCommonAttack=true, bool canWalk=true);
	void Draw(const Camera& camera);
	bool IsRadialBulletHit(Vector2 playerPosition, Vector2 playerHalfSize) const;
	bool CheckBulletHit(
		Vector2 playerPosition,
		Vector2 playerSize);

	virtual void TakeDamage(int damage);
	int GetHp() const;
	int GetMaxHp() const;
	bool IsDead() const;

	void DrawHpGauge(
	const GameSprites::Sprite& gaugeSprite
	) const;

	// 近接攻撃の当たり判定
	bool IsMeleeHit(
		Vector2 attackPosition,
		Vector2 attackHalfSize
	) const;

	// 弾の当たり判定
	bool IsBulletHit(
		Vector2 bulletPosition,
		float bulletRadius
	) const;
	Vector2 GetPosition() const;
	float GetRadius() const;

protected:
	void ClearBullets();
	void Heal(int amount);
	static float TurnToward(
		float currentAngle,
		Vector2 origin,
		Vector2 target,
		float maxTurn
	);

	void SetPosition(Vector2 positoin);
	virtual void DrawBody(Vector2 screen, int drawRadius) const;
	int GetDrawRadius() const;
	static void DrawBodyCircle(Vector2 screen, int drawRadius, unsigned int alpha);

private:
	void Warp();
	void FireRadialBullets();

	void UpdateMovement();
	void SelectMoveTarget();

	int hp_ = 1000;
	int maxHp_ = 1000;

	Vector2 position_ = {
		25.0f*kTileSize,
		5.0f * kTileSize
	};
	float radius_;

	Vector2 moveTarget_ = {};
	float moveSpeed_ = 3.0f;
	int moveTimer_ = 0;

	static const int kWarpWanringFrames = 30;
	static const int kWarpArrivalFrames = 20;
	bool isWarpWarning_ = false;

	GameTimer warpArrivalTimer_;
	GameTimer warpTimer_;
	GameTimer attackTimer_;

	Bullet bullets_[kMaxBullets];
};

