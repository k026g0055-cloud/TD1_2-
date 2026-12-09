#pragma once
#include "Vector2.h"
#include "Camera.h"
#include "InputManager.h"
#include "Map.h"
#include "GameTimer.h"
#include "SoundManager.h"

struct Bullet
{
	Vector2 position;
	Vector2 velocity;

	float radius;
	int damage;
	int lifeTime;

	bool isActive;
};

class Player
{
public:
	void Initialize();
	void Update(
		const InputManager& input,
		const Map& map,
		SoundManager& sound,
		bool canMove = true
	);

	void UpdateAttackA(SoundManager& sound);
	void UpdateAttackB(SoundManager& sound);
	void SpawnBullet(SoundManager& sound);
	void TakeDamage(int damage, SoundManager& sound);

	void UpdateMove(const InputManager& input, const Map& map);
	void ClampToArea(float areaWidth, float areaHeight);
	Vector2 GetPosition() const;
	void SetPosition(Vector2 position);
	void UpdateAttackPosition();
	void UpdateBullets();
	void DrawBullets(const Camera& camera)const;

	bool IsAttackActive() const;
	bool HasAttackHit() const;
	Vector2 GetAttackPosition() const;
	Vector2 GetAttackSize() const;
	int GetAttackDamage() const;
	void SetAttackHit();

	int GetMaxBullets() const;
	bool IsBulletActive(int index) const;
	Vector2 GetBulletPosition(int index) const;
	float GetBulletRadius(int index) const;
	int GetBulletDamage(int index) const;
	void DeactivateBullet(int index);
	// 被弾関連
	Vector2 GetSize() const;
	int GetHp() const;

	void ResolveCircleCollision(
	Vector2 center,
	float radius
	);

	void Draw(const Camera& camera) const;
	void DrawHp() const;
	void DrawUI(const InputManager& input) const;

private:

	enum State
	{
		NORMAL,
		ATTACK_A,
		ATTACK_B
	};

	State state_ = NORMAL;

	Vector2 position_ = {};
	const Vector2 size_ = { 96.0f, 96.0f };
	const float drawScale_ = 1.0f;
	Vector2 direction_ = { 0.0f, 1.0f };

	GameTimer attackTimer_;
	int attackDamage_ = 0;
	bool isAttackActive = false;
	bool hasAttackHit_ = false;

	Vector2 attackPosition = {};
	Vector2 attackSize = {};

	// HP管理
	static const int kMaxHp = 6;
	int hp_ = kMaxHp;

	// 無敵時間管理
	GameTimer invincibleTimer_;
	bool isInvincible_ = false;


	const float speed_ = 8.0f;

	//弾
	static const int kMaxBullets = 10;

	Bullet bullets_[kMaxBullets];

	const float bulletSpeed_ = 12.0f;

	void UpdateInvincible();

	// 歩行アニメーション
	static const int kWalkFrameCount = 4;
	static const int kWalkFrameInterval = 8;

	int walkFrame_ = 0;
	int walkTimer_ = 0;
	bool isMoving_ = false;

	// アニメーション更新
	void UpdateAnimation();

	// プレイヤー本体描画
	void DrawPlayer(Vector2 screenPosition) const;
	// 近接攻撃エフェクト描画
	void DrawAttackEffect(const Camera& camera) const;

};