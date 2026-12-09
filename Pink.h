#pragma once
#include "Boss.h"
#include "GameTimer.h"
#include "SoundManager.h"

class Camera;
class Player;

class Pink : public Boss
{
public:
	Pink();

	void Update(Vector2 playerPosition);
	void Draw(const Camera& camera);
	bool TryBreakBarrierObject(
		Vector2 attackCenter,
		Vector2 attackHalfSize,
		SoundManager& sound
	);
	bool IsBarrierActive() const;
	bool IsBeamHit(
		Vector2 playerPosition,
		Vector2 playerHalfSize
	) const;

	bool IsMagmaHit(
		Vector2 playerPosition,
		Vector2 playerHalfSize
	) const;

	bool IsFlameHit(
		Vector2 playerPosition,
		Vector2 playerHalfSize
	) const;

	bool IsThrowObjectHit(
		Vector2 playerPosition,
		Vector2 playerHalfSize
	) const;

	bool IsStrikeHit(
	Vector2 playerPosition,
	Vector2 playerHalfSize
	) const;

	void ResolveBarrierCollision(Player& player) const;



private:
	enum class State
	{
		Hover,
		Magma,
		BeamWarning,
		Beam,
		FlameWarning,
		FlameThrower,
		LiftObjects,
		ThrowObjects,
		Strike,
		Stunned
	};


	//状態を管理する構造体
	struct StateData {
		State current = State::Hover;
		int timer = 0;
	};

	static const int kBarrierObjectCount = 4;
	static constexpr int kBarrierObjectMaxHp = 2;
	static const int kBarrierObjectRadius = 36;
	//バリアを管理する構造体
	struct BarrierData {
		int remainingObjects = 0;
		bool isActive = false;
		bool hasActivated = false;
		int animationTimer = 0;
		int objectHp[kBarrierObjectCount] = {};
	};

	Vector2 GetBarrierObjectPosition(int index) const;

	struct BeamData {
		Vector2 direction = { 0.0f,1.0f };
		float length = 2000.0f;
		int halfWidth = 12;
	};

	struct MagmaData {
		Vector2 position = {};
		Vector2 launchPosition = {};
		Vector2 landingPosition = {};

		float radius = 24.0f;
		int flightFrame = 0;
		GameTimer remainTimer;

		bool IsActive = false;
		bool Islanded = false;
	};

	struct FlameCircle {
		Vector2 position;
		int radius;
	};

	struct FloatingObject {
		Vector2 position = {};
		float angle = 0.0f;
	};

	void ChangeState(State nextState);
	void ActivateBarrier();
	void DrawAttack(const Camera& camera);
	void DrawBarrier(const Camera& camera);
	void PrepareBeam(Vector2 playerPosition);
	void UpdateState(Vector2 playerPosition);
	void SpawnMagma();
	void UpdateMagma();
	void DrawMagma(const Camera& camera);
	void DrawFlame(const Camera& camera, bool isWarning) const;
	void StartLiftObjects();
	void DrawFloatingObjects(const Camera& camera)const;
	void DrawBody(Vector2 screen, int drawRadius)const override;

	static const int kFramesPerPose = 8;
	static const int kObjectCount = 3;
	static const int kMaxMagma = 30;
	static constexpr float kFlameRange = 240.0f;
	static constexpr float kFlameHalfAngle = 0.4f;

	FloatingObject floatingObjects_[kObjectCount] = {};
	float flameAngle_ = 0.0f;
	int animationFrame_ = 0;
	int GetBarrierBaseRadius() const;

	FlameCircle GetFlameCircle(int row, int Iane) const;
	BeamData beam_;
	StateData state_;
	BarrierData barrier_;
	MagmaData magma_[kMaxMagma];

	// 打撃攻撃
	static constexpr float kStrikeRadius = 240.0f;
	static constexpr int kStrikeWarningTime = 30;
	static constexpr int kStrikeActiveTime = 10;
	static constexpr int kStrikeTotalTime = 60;

	// アニメーション
	static const int kAnimationFrameCount = 6;
	static const int kAnimationInterval = 8;

	int animationTimer_ = 0;

	void UpdateAnimation();
};
