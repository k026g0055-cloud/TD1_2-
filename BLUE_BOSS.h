#pragma once
#include "Boss.h"
#include "Camera.h"

class Blue_Boss : public Boss
{
public:
    static const int kTornadoPerSet = 5;
    static const int kTornadoSetCount = 2;
    static const int kMaxGimmick_GreatTechnique_WaterTornado =
        kTornadoPerSet * kTornadoSetCount;
    static const int kTornadoSpawnInterval = 60 * 4; // 4秒

    Blue_Boss();
    void Update(Vector2 playerPosition);
    void Draw(const Camera& camera);

    bool IsPlayerCaptured() const { return isPlayerCaptured_; }
    Vector2 GetCagePosition() const { return waterCage_.position; }
    bool TryInterceptCageBullet(
       Vector2 attackCenter,
       Vector2 attackHalfSize
    );

    bool CheckCageBulletHit(
        Vector2 playerPosition,
        Vector2 playerHalfSize
    );

    bool IsStunned() const;

    bool IsWaterTornadoHit(
        Vector2 playerPosition,
        Vector2 playerHalfSize
    ) const;

    bool TryBreakBubble(
        Vector2 attackCenter,
        Vector2 attackHalfSize
    );

    bool IsBubbleActive() const;


    bool IsBubbleExplosionHit(
        Vector2 playerPosition,
        Vector2 playerHalfSize
    ) const;

protected:
    // ボス本体の描画
    void DrawBody(Vector2 screen, int drawRadius) const override;

private:

    // アニメーション
    static const int kAnimationFrameCount = 4;
    static const int kAnimationInterval = 8;

    int animationFrame_ = 0;
    int animationTimer_ = 0;

    void UpdateAnimation();

    static const int kMaxCageBullets = 100;
    struct CageBullet
    {
        Vector2 position;
        Vector2 velocity;
        float radius;
        bool isActive;
    };
    CageBullet cageBullets_[kMaxCageBullets]{};

    static constexpr int kWaterCageAttackTime = 60 * 10;
    static constexpr int kCageEnemyCount = 6;
    static constexpr int kCageShotInterval = 40;
    static constexpr int kCageCaptureTime = 60 * 2;
    struct Gimmick_GreatTechnique_WaterCage
    {
        Vector2 position;
        float radius;
        float alpha;
        bool isActive;
    };
    struct CageEnemy
    {
        Vector2 position;
        float radius;
        bool isActive;
    };
    Gimmick_GreatTechnique_WaterCage waterCage_{};
    CageEnemy cageEnemies_[kCageEnemyCount]{};
    int cageShotTimer_ = 0;
    int cageCaptureTimer_ = 0;
    bool isPlayerCaptured_ = false;
    void InitWaterCage(Vector2 playerPosition);
    void UpdateWaterCage();
    void DrawWaterCage(const Camera& camera) const;
    void FireCageBullet(Vector2 start, Vector2 target);
    void UpdateCageBullets();

    static const int kMaxGimmick_GreatTechnique_Bubble = 4;
    struct Gimmick_GreatTechnique_Bubble
    {
        Vector2 position;
        Vector2 velocity;
        float radius;
        bool isActive;
        int hp;
    };
    struct Gimmick_GreatTechnique_WaterTornado
    {
        Vector2 position;
        float width;
        float height;
        float angle;
        float angleSpeed;
        float orbitRadius;
        float orbitExpandSpeed;
        float alpha;
        bool isActive;
    };
    // 通常戦闘時間
    static constexpr int kWaitTime = 60 * 5;

    // 攻撃準備時間
    static constexpr int kChargeTime = 60 * 2;

    // バブル攻撃時間
    static constexpr int kAttackTime = 60 * 20;

    // 竜巻攻撃時間
    static constexpr int kWaterTornadoAttackTime = 60 * 12;

    // 攻撃後の休憩時間
    static constexpr int kCoolDownTime = 60 * 3;

    int randomIndex;

    enum class AttackState
    {
        WAIT,
        CHARGE,
        ATTACK,
        COOL_DOWN,
        STUNNED,
        EXPLOSION
    };

    AttackState attackState;
    enum class AttackType { BUBBLE, WaterTornado, WaterCage };
    AttackType attackType;
    int specialAttackTimer;
    void UpdateSpecialAttack(Vector2 playerPosition);
    void Draw_UpdateSpecialAttack(const Camera& camera) const;
    void Draw_UpdateSpecialAttack_2(const Camera& camera) const;
    Gimmick_GreatTechnique_Bubble gimmick_greatTechnique_Bubble[kMaxGimmick_GreatTechnique_Bubble];
    Gimmick_GreatTechnique_WaterTornado gimmick_greatTechnique_WaterTornado[kMaxGimmick_GreatTechnique_WaterTornado];
    // 迎撃成功に必要な弾の数
    static constexpr int kRequiredInterceptCount = 10;

    // 現在の迎撃成功数
    int interceptCount_ = 0;

    void BreakWaterCage();

    static constexpr int kStunnedTime = 180;

    void BreakBubbleAttack();

    int previousAttackNumber_ = -1;

    static constexpr float kBubbleMinRadius = 50.0f;
    static constexpr float kBubbleMaxRadius = 150.0f;
    static constexpr float kBubbleExplosionRadius = 350.0f;

    static constexpr int kBubbleWarningTime = 60 * 3;
    static constexpr int kBubbleExplosionTime = 30;

    // 水の弾のアニメーション
    int cageBulletAnimationTimer_ = 0;
    int cageBulletAnimationFrame_ = 0;
    static constexpr int kCageBulletAnimationInterval = 6;

    // 小タコのアニメーション
    int cageEnemyAnimationTimer_ = 0;
    int cageEnemyAnimationFrame_ = 0;
    static constexpr int kCageEnemyAnimationInterval = 8;


};
