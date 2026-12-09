#pragma once

#include "Boss.h"
#include "GameTimer.h"
#include "SoundManager.h"

class Camera;

class Green :public Boss
{
public:
	Green();

	void Update(Vector2 playerPosition);
	void Draw(const Camera& camera);
	void TakeDamage(int damage);
	bool IsDefeated() const;
	bool IsAttackHit(Vector2 playerPosition, Vector2 playerHalfSize) const;
	bool TryHitBody(Vector2 attackCenter, Vector2 attackHalfSize, int damage);
	bool FinishDashGimmick(bool hit);

// 植物への攻撃判定
	bool TryBreakPlant(
		Vector2 attackCenter,
		Vector2 attackHalfSize,
		SoundManager& sound
	);

	// 植物ギミックが発生しているか
	bool IsPlantActive() const;

	// ブレイク状態か
	bool IsStunned() const;

	bool IsDashing() const;

protected:
	void DrawBody(Vector2 screen, int drawRadius) const override;


private:
	enum class State
	{
		Hover,
		WindShot,
		Tornado,
		Dash,
		WindBlade,
		WaitForWindBlades,
		RootWarning,
		RootSpike,
		VineWarning,
		VineBind,
		Stunned
	};

	struct DashPath {
		Vector2 start = {};
		Vector2 direction = {};
		Vector2 reflectedDirection = {};
		float distanceToWall = 0.0f;
		float totalDistance = 0.0f;
		int frames = 0;
	};

	struct WindBladeMark {
		Vector2 position = {};
		Vector2 side = {};
		GameTimer life;
	};

	static const int kMaxWindBladeMarks = 48;
	WindBladeMark windBladeMarks_[kMaxWindBladeMarks] = {};
	int nextWindBladeMark_ = 0;
	static constexpr int kPlantCount = 6;

	bool hasHealedAtHalf_ = false;
	bool hasHealedAtQuarter_ = false;
	bool hasSummonedPlant_ = false;
	int nextAttack_ = 0;
	Vector2 vinePosition_ = {};
	Vector2 rootPosition_ = {};
	Vector2 PlantPositions_[kPlantCount] = {};
	Vector2 plantDirections_[kPlantCount] = {};
	Vector2 GetWindPosition(float speed, float angle) const;
	Vector2 GetDashPosition(float distance) const;
	int GetWindBladeFrame()const;
	bool IsWindBladeActive()const;
	Vector2 GetWindBladePosition(float sideOffset)const;

	int remainingDashes_ = 0;
	bool wasHitDuringDashGimmick_ = false;;

	void DrawVine(const Camera& camera)const;
	void UpdateWindBladeTrail();
	void SummonPlants();
	void UpdatePlants(Vector2 playerPosition);
	void MoveDash();
	void StartDash();
	void DrawRoot(const Camera& camera)const;
	void DrawTornado(const Camera& camera)const;
	void DrawPlants(const Camera& camera) const;

	State state_ = State::Hover;
	GameTimer timer_;
	DashPath dashPath_;
	float windAngle_ = 0.0f;

	static constexpr int kPlantMaxHp = 2;
	static constexpr float kPlantRadius = 24.0f;
	static constexpr int kStunnedTime = 180;

	int plantHp_[kPlantCount] = {};
	int plantAnimationFrame_ = 0;
	bool isPlantActive_ = false;

	void BreakPlants();

	// アニメーション
	static const int kAnimationFrameCount = 5;
	static const int kAnimationInterval = 8;

	int animationFrame_ = 0;
	int animationTimer_ = 0;

	void UpdateAnimation();
};
