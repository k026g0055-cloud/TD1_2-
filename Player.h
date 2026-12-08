#pragma once
#include "Vector2.h"
#include "Camera.h"
#include "InputManager.h"
#include "Map.h"
#include "GameTimer.h"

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
	void Update(const InputManager& input, const Map& map);
	void UpdateMove(const InputManager& input, const Map& map);
	void ClampToArea(float areaWidth, float areaHeight);
	Vector2 GetPosition() const;
	void SetPosition(Vector2 position);
	void Draw(const Camera& camera) const;
	void Debug();
	void UpdateAttackA();
	void UpdateAttackB();
	void UpdateAttackPosition();
	void SpawnBullet();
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
	void TakeDamage(int damage);

private:

	enum State
	{
		NORMAL,
		ATTACK_A,
		ATTACK_B
	};

	State state_ = NORMAL;

	Vector2 position_ = {};
	const Vector2 size_ = { 48.0f, 48.0f };
	Vector2 direction_ = { 0.0f, 1.0f };

	GameTimer attackTimer_;
	int attackDamage_ = 0;
	bool isAttackActive = false;
	bool hasAttackHit_ = false;

	Vector2 attackPosition = {};
	Vector2 attackSize = {};

	int hp_ = 5;

	// 無敵時間管理
	GameTimer invincibleTimer_;
	bool isInvincible_ = false;


	const float speed_ = 8.0f;

	//弾
	static const int kMaxBullets = 10;

	Bullet bullets_[kMaxBullets];

	const float bulletSpeed_ = 12.0f;

	void UpdateInvincible();


};