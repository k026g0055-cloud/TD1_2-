#pragma once
#include "Vector2.h"
#include "GameConfig.h"
#include "GameTimer.h"

class Camera;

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

	Boss();
	void Update(bool canUseCommonAttack=true, bool canWalk=true);
	void Draw(const Camera& camera);
	bool IsRadialBulletHit(Vector2 playerPosition, Vector2 playerHalfSize) const;
	bool CheckBulletHit(
		Vector2 playerPosition,
		Vector2 playerSize);

protected:
	void ClearBullets();
	Vector2 GetPosition() const;

	static float TurnToward(
		float currentAngle,
		Vector2 origin,
		Vector2 target,
		float maxTurn
	);

	void SetPosition(Vector2 positoin);

private:
	void Warp();
	void FireRadialBullets();

	void UpdateMovement();
	void SelectMoveTarget();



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

