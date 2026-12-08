#pragma once

#include "Boss.h"
#include "GameTimer.h"

class Camera;

class Green :public Boss
{
public:
	Green();

	void Update(Vector2 playerPosition);
	void Draw(const Camera& camera);
	void TakeDamage(int damage);
	bool IsAttackHit(Vector2 playerPosition, Vector2 playerHalfSize) const;
	bool TryHitBody(Vector2 attackCenter, Vector2 attackHalfSize, int damage);

private:
	enum class State
	{
		Hover,
		WindShot,
		Tornado,
		Dash,
		WindBlade,
		RootWarning,
		RootSpike,
		VineWarning,
		VineBind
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
	static constexpr int kMaxHp = 10;
	static const int kPlantCount = 3;

	int hp_ = kMaxHp;
	bool hasHealedAtHalf_ = false;
	bool hasHealedAtQuarter_ = false;
	bool hasSummonedPlant_ = false;
	int nextAttack_ = 0;
	Vector2 vinePosition_ = {};
	Vector2 rootPosition_ = {};
	Vector2 PlantPositions_[kPlantCount] = {};
	Vector2 GetWindPosition(float speed, float angle) const;
	Vector2 GetDashPosition(float distance) const;
	int GetWindBladeFrame()const;
	bool IsWindBladeActive()const;
	Vector2 GetWindBladePosition(float sideOffset)const;

	void DrawVine(const Camera& camera)const;
	void UpdateWindBladeTrail();
	void SummonPlants();
	void MoveDash();
	void StartDash();
	void DrawRoot(const Camera& camera)const;
	void DrawTornado(const Camera& camera)const;
	void DrawPlants(const Camera& camera) const;

	State state_ = State::Hover;
	GameTimer timer_;
	DashPath dashPath_;
	float windAngle_ = 0.0f;
};
