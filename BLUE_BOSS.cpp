#include "BLUE_BOSS.h"
#include "Boss.h"
#include "Player.h"
#include "Camera.h"
#include "Map.h"
#include "GameConfig.h"
#include <Novice.h>
#include <cmath>
#include <cstdlib>

namespace
{
    const float kPi = 3.14159265f;
}


//========================================================
// ボス初期化関数
//========================================================
Blue_Boss::Blue_Boss()
{
    // ボス最初の位置
    position_ = { kBossMapWidth * kTileSize / 2.0f,  kBossMapHeight * kTileSize / 2.0f };
    radius_ = 30.0f;

    // 大技の初期化
    attackState = AttackState::WAIT;
    attackType = AttackType::BUBBLE;
    specialAttackTimer = kWaitTime;

    randomIndex = 0;

    warpTimer_ = 0;
    attackTimer_ = 0;

    // ボス通常弾の初期化
    for (int i = 0; i < kMaxBullets; i++)
    {
        bullets_[i].position = {};
        bullets_[i].velocity = {};
        bullets_[i].radius = 6.0f;
        bullets_[i].isActive = false;
    }

    // 大技の泡の初期化
    for (int i = 0; i < kMaxGimmick_GreatTechnique_Bubble; i++)
    {
        gimmick_greatTechnique_Bubble[i].position = {};
        gimmick_greatTechnique_Bubble[i].velocity = {};
        gimmick_greatTechnique_Bubble[i].radius = 100.0f;
        gimmick_greatTechnique_Bubble[i].isActive = false;
        gimmick_greatTechnique_Bubble[i].hp = 0;
    }

    // 大技の竜巻の初期化
    for (int i = 0; i < kMaxGimmick_GreatTechnique_WaterTornado; i++)
    {
        gimmick_greatTechnique_WaterTornado[i].position = {};
        gimmick_greatTechnique_WaterTornado[i].width = 100.0f;
        gimmick_greatTechnique_WaterTornado[i].height = 500.0f;

        gimmick_greatTechnique_WaterTornado[i].angle = 0.0f;
        gimmick_greatTechnique_WaterTornado[i].angleSpeed = 0.0f;
        gimmick_greatTechnique_WaterTornado[i].orbitRadius = 0.0f;
        gimmick_greatTechnique_WaterTornado[i].orbitExpandSpeed = 0.0f;

        gimmick_greatTechnique_WaterTornado[i].alpha = 255.0f;
        gimmick_greatTechnique_WaterTornado[i].isActive = false;
    }
}


//========================================================
// ボス更新
//========================================================
void Blue_Boss::Update(Vector2 playerPosition)
{
    UpdateSpecialAttack(playerPosition);
    UpdateCageBullets();
}

//========================================================
// スペシャル大技攻撃
//========================================================
void Blue_Boss::UpdateSpecialAttack(Vector2 playerPosition)
{
    specialAttackTimer--;

    switch (attackState)
    {

        //----------------------------------------------------
        // 待機
        //----------------------------------------------------
    case AttackState::WAIT:
    {
        if (specialAttackTimer <= 0)
        {
            attackType = AttackType::WaterTornado;
            attackType = AttackType::WaterCage;
            attackState = AttackState::CHARGE;
            specialAttackTimer = kChargeTime;
        }

        break;
    }


    //----------------------------------------------------
    // 予備動作
    //----------------------------------------------------
    case AttackState::CHARGE:
    {
        if (specialAttackTimer <= 0)
        {
            attackState = AttackState::ATTACK;

            switch (attackType)
            {

                //--------------------------------------------
                // 水の檻生成
                //--------------------------------------------
            case AttackType::WaterCage:
            {
                specialAttackTimer =
                    kCageCaptureTime + kWaterCageAttackTime;

                InitWaterCage(playerPosition);

                break;
            }



            //--------------------------------------------
            // バブル生成
            //--------------------------------------------
            case AttackType::BUBBLE:
            {
                specialAttackTimer = kAttackTime;

                // 特殊バブルをランダムに決定
                randomIndex =
                    rand() % kMaxGimmick_GreatTechnique_Bubble;

                float mapWidth = kBossMapWidth * kTileSize;
                float mapHeight = kBossMapHeight * kTileSize;

                float margin = 150.0f;

                // 左上
                gimmick_greatTechnique_Bubble[0].position =
                {
                    margin,
                    margin
                };

                // 右上
                gimmick_greatTechnique_Bubble[1].position =
                {
                    mapWidth - margin,
                    margin
                };

                // 左下
                gimmick_greatTechnique_Bubble[2].position =
                {
                    margin,
                    mapHeight - margin
                };

                // 右下
                gimmick_greatTechnique_Bubble[3].position =
                {
                    mapWidth - margin,
                    mapHeight - margin
                };

                // バブルの有効化
                for (int i = 0;
                    i < kMaxGimmick_GreatTechnique_Bubble;
                    i++)
                {
                    gimmick_greatTechnique_Bubble[i].isActive = true;
                    gimmick_greatTechnique_Bubble[i].hp = 1;

                    // 特殊バブル
                    if (i == randomIndex)
                    {
                        gimmick_greatTechnique_Bubble[i].hp = 5;
                    }
                }

                break;
            }


            //--------------------------------------------
            // 竜巻生成
            //--------------------------------------------
            case AttackType::WaterTornado:
            {
                specialAttackTimer = kWaterTornadoAttackTime;

                for (int i = 0;
                    i < kMaxGimmick_GreatTechnique_WaterTornado;
                    i++)
                {
                    auto& tornado =
                        gimmick_greatTechnique_WaterTornado[i];

                    // 1セット目だけ有効化
                    tornado.isActive = (i < kTornadoPerSet);

                    // セット内での番号
                    int index = i % kTornadoPerSet;

                    // 何セット目かを取得
                    int setIndex = i / kTornadoPerSet;

                    // 初期角度（セットごとに45度ずらす）
                    tornado.angle =
                        (2.0f * kPi / kTornadoPerSet) * index
                        + (kPi / 4.0f) * setIndex;
                    // 回転速度
                    tornado.angleSpeed = 0.03f;

                    // ボスからの初期距離
                    tornado.orbitRadius = 100.0f;

                    // 外側へ広がる速度
                    tornado.orbitExpandSpeed = 1.0f;

                    // 初期透明度
                    tornado.alpha = 255.0f;

                    // 初期座標
                    tornado.position.x =
                        position_.x +
                        cosf(tornado.angle) * tornado.orbitRadius;

                    tornado.position.y =
                        position_.y +
                        sinf(tornado.angle) * tornado.orbitRadius;
                }

                break;
            }

            } // switch(attackType) 終了
        }

        break;
    }


    //----------------------------------------------------
    // 大技発動
    //----------------------------------------------------
    case AttackState::ATTACK:
    {
        switch (attackType)
        {

            //--------------------------------------------
// 水の檻の更新
//--------------------------------------------
        case AttackType::WaterCage:
        {
            UpdateWaterCage();

            // 大技終了
            if (specialAttackTimer <= 0)
            {
                waterCage_.isActive = false;
                isPlayerCaptured_ = false;

                // 周囲の敵を消す
                for (int i = 0; i < kCageEnemyCount; i++)
                {
                    cageEnemies_[i].isActive = false;
                }

                // 弾を消す
                for (int i = 0; i < kMaxBullets; i++)
                {
                    bullets_[i].isActive = false;
                }

                attackState = AttackState::COOL_DOWN;
                specialAttackTimer = kCoolDownTime;
            }

            break;
        }


        //--------------------------------------------
        // バブル攻撃の更新
        //--------------------------------------------
        case AttackType::BUBBLE:
        {
            if (specialAttackTimer <= 0)
            {
                // 全バブルを消す
                for (int i = 0;
                    i < kMaxGimmick_GreatTechnique_Bubble;
                    i++)
                {
                    gimmick_greatTechnique_Bubble[i].isActive = false;
                }

                attackState = AttackState::COOL_DOWN;
                specialAttackTimer = kCoolDownTime;
            }

            break;
        }


        //--------------------------------------------
        // 竜巻攻撃の更新
        //--------------------------------------------
        case AttackType::WaterTornado:
        {
            for (int i = 0;
                i < kMaxGimmick_GreatTechnique_WaterTornado;
                i++)
            {
                auto& tornado =
                    gimmick_greatTechnique_WaterTornado[i];

                if (!tornado.isActive)
                {
                    // 大技開始からの経過フレーム
                    int elapsedTime =
                        kWaterTornadoAttackTime - specialAttackTimer;

                    // 何セット目かを取得
                    int setIndex = i / kTornadoPerSet;

                    // セットごとの出現時間
                    int spawnTime = kTornadoSpawnInterval * setIndex;

                    // 出現時間に達したら有効化
                    if (elapsedTime >= spawnTime)
                    {
                        tornado.isActive = true;
                    }
                    else
                    {
                        continue;
                    }
                }

                // ① 角度を増やす
                tornado.angle += tornado.angleSpeed;

                // ② 回転半径を増やす
                tornado.orbitRadius += tornado.orbitExpandSpeed;

                // ③ X座標を更新
                tornado.position.x =
                    position_.x +
                    cosf(tornado.angle) * tornado.orbitRadius;

                // ④ Y座標を更新
                tornado.position.y =
                    position_.y +
                    sinf(tornado.angle) * tornado.orbitRadius;

                // ⑤ 徐々に透明にする
                tornado.alpha -=
                    (255.0f / kWaterTornadoAttackTime) * 0.7f;

                // 最低限の不透明度を維持する
                if (tornado.alpha < 80.0f)
                {
                    tornado.alpha = 80.0f;
                }
                // ⑥ マップの大きさを取得
                float mapWidth = kBossMapWidth * kTileSize;
                float mapHeight = kBossMapHeight * kTileSize;

                // ⑦ 画面外に出たか判定
                bool isOutside =
                    tornado.position.x < -tornado.width / 2.0f ||
                    tornado.position.x > mapWidth + tornado.width / 2.0f ||
                    tornado.position.y < -tornado.height / 2.0f ||
                    tornado.position.y > mapHeight + tornado.height / 2.0f;

                // 画面外に出たら再生成
                if (isOutside)
                {
                    tornado.alpha = 255.0f;
                    tornado.orbitRadius = 100.0f;

                    // セット内での番号
                    int index = i % kTornadoPerSet;

                    // 何セット目かを取得
                    int setIndex = i / kTornadoPerSet;

                    // 生成角度をずらす
                    tornado.angle =
                        (2.0f * kPi / kTornadoPerSet) * index
                        + (kPi / 4.0f) * setIndex;
                    // 座標を再設定
                    tornado.position.x =
                        position_.x + cosf(tornado.angle) * tornado.orbitRadius;

                    tornado.position.y =
                        position_.y + sinf(tornado.angle) * tornado.orbitRadius;
                }


            }

            // 大技終了
            if (specialAttackTimer <= 0)
            {
                for (int i = 0;
                    i < kMaxGimmick_GreatTechnique_WaterTornado;
                    i++)
                {
                    gimmick_greatTechnique_WaterTornado[i].isActive = false;
                }

                attackState = AttackState::COOL_DOWN;
                specialAttackTimer = kCoolDownTime;
            }

            break;
        }

        } // switch(attackType) 終了

        break;
    }


    //----------------------------------------------------
    // 攻撃後の硬直
    //----------------------------------------------------
    case AttackState::COOL_DOWN:
    {
        if (specialAttackTimer <= 0)
        {
            attackState = AttackState::WAIT;
            specialAttackTimer = kWaitTime;
        }

        break;
    }

    } // switch(attackState) 終了
}


//========================================================
// 【描画】バブル攻撃
//========================================================
void Blue_Boss::Draw_UpdateSpecialAttack(
    const Camera& camera) const
{
    for (int i = 0;
        i < kMaxGimmick_GreatTechnique_Bubble;
        i++)
    {
        if (!gimmick_greatTechnique_Bubble[i].isActive)
        {
            continue;
        }

        Vector2 screenPosition =
            camera.WorldToScreen(
                gimmick_greatTechnique_Bubble[i].position
            );

        Novice::DrawEllipse(
            static_cast<int>(screenPosition.x),
            static_cast<int>(screenPosition.y),
            static_cast<int>(
                gimmick_greatTechnique_Bubble[i].radius),
            static_cast<int>(
                gimmick_greatTechnique_Bubble[i].radius),
            0.0f,
            BLUE,
            kFillModeSolid
        );
    }
}


//========================================================
// 【描画】竜巻攻撃
//========================================================
void Blue_Boss::Draw_UpdateSpecialAttack_2(
    const Camera& camera) const
{
    for (int i = 0;
        i < kMaxGimmick_GreatTechnique_WaterTornado;
        i++)
    {
        const auto& tornado =
            gimmick_greatTechnique_WaterTornado[i];

        if (!tornado.isActive)
        {
            continue;
        }

        Vector2 screenPosition =
            camera.WorldToScreen(tornado.position);

        // 竜巻の中心座標から左上座標へ変換
        float drawX =
            screenPosition.x - tornado.width / 2.0f;

        float drawY =
            screenPosition.y - tornado.height / 2.0f;

        // 透明度をカラーコードに反映
        unsigned int color =
            0x00AAFF00u |
            static_cast<unsigned int>(tornado.alpha);

        Novice::DrawBox(
            static_cast<int>(drawX),
            static_cast<int>(drawY),
            static_cast<int>(tornado.width),
            static_cast<int>(tornado.height),
            0.0f,
            color,
            kFillModeSolid
        );
    }
}


//========================================================
// ボス描画
//========================================================
void Blue_Boss::Draw(const Camera& camera) const
{
    Vector2 screenPosition =
        camera.WorldToScreen(position_);

    // ボス本体
    Novice::DrawEllipse(
        static_cast<int>(screenPosition.x),
        static_cast<int>(screenPosition.y),
        static_cast<int>(radius_),
        static_cast<int>(radius_),
        0.0f,
        BLUE,
        kFillModeSolid
    );

    // 通常弾
    for (int i = 0; i < kMaxBullets; i++)
    {
        if (bullets_[i].isActive)
        {
            Vector2 bulletScreenPosition =
                camera.WorldToScreen(bullets_[i].position);

            Novice::DrawEllipse(
                static_cast<int>(bulletScreenPosition.x),
                static_cast<int>(bulletScreenPosition.y),
                static_cast<int>(bullets_[i].radius),
                static_cast<int>(bullets_[i].radius),
                0.0f,
                WHITE,
                kFillModeSolid
            );
        }
    }

    // バブル攻撃描画
    Draw_UpdateSpecialAttack(camera);

    // 竜巻攻撃描画
    Draw_UpdateSpecialAttack_2(camera);

    // 水の檻描画
    DrawWaterCage(camera);


    // デバッグ表示
    Novice::ScreenPrintf(
        10, 30,
        "Timer : %d",
        specialAttackTimer
    );

    Novice::ScreenPrintf(
        10, 50,
        "State : %d",
        static_cast<int>(attackState)
    );

    Novice::ScreenPrintf(
        10, 70,
        "AttackType : %d",
        static_cast<int>(attackType)
    );

    Novice::ScreenPrintf(
        10, 90, "Tornado Active : %d",
        gimmick_greatTechnique_WaterTornado[0].isActive
    );

    Novice::ScreenPrintf(
        10, 110, "Tornado Alpha : %.1f",
        gimmick_greatTechnique_WaterTornado[0].alpha
    );
}

//========================================================
// 水の檻の生成
//========================================================
void Blue_Boss::InitWaterCage(Vector2 playerPosition)
{
    waterCage_.position = playerPosition;
    waterCage_.radius = 180.0f;
    waterCage_.alpha = 0.0f;
    waterCage_.isActive = true;

    isPlayerCaptured_ = true;

    cageCaptureTimer_ = kCageCaptureTime;
    cageShotTimer_ = 0;

    // 周囲の敵を配置
    for (int i = 0; i < kCageEnemyCount; i++)
    {
        float angle =
            2.0f * kPi / kCageEnemyCount * i;

        float distance = 250.0f;

        cageEnemies_[i].position.x =
            waterCage_.position.x +
            cosf(angle) * distance;

        cageEnemies_[i].position.y =
            waterCage_.position.y +
            sinf(angle) * distance;

        cageEnemies_[i].radius = 20.0f;
        cageEnemies_[i].isActive = false;
    }
}


//========================================================
// 水の檻の更新
//========================================================
void Blue_Boss::UpdateWaterCage()
{
    if (!waterCage_.isActive)
    {
        return;
    }

    // 捕獲演出
    if (cageCaptureTimer_ > 0)
    {
        cageCaptureTimer_--;

        // 徐々に檻を小さくする
        waterCage_.radius -=
            110.0f / kCageCaptureTime;

        // 徐々に不透明にする
        waterCage_.alpha +=
            180.0f / kCageCaptureTime;

        return;
    }

    // 檻のサイズを固定
    waterCage_.radius = 70.0f;
    waterCage_.alpha = 180.0f;

    // 周囲の敵を有効化
    for (int i = 0; i < kCageEnemyCount; i++)
    {
        cageEnemies_[i].isActive = true;
    }

    // 弾の発射タイマー
    cageShotTimer_--;

    if (cageShotTimer_ <= 0)
    {
        cageShotTimer_ = kCageShotInterval;

        // 全ての敵からプレイヤーへ弾を発射
        for (int i = 0; i < kCageEnemyCount; i++)
        {
            FireCageBullet(
                cageEnemies_[i].position,
                waterCage_.position
            );
        }
    }
}


//========================================================
// 弾の生成
//========================================================
void Blue_Boss::FireCageBullet(
    Vector2 start,
    Vector2 target)
{
    for (int i = 0; i < kMaxBullets; i++)
    {
        if (bullets_[i].isActive)
        {
            continue;
        }

        Vector2 direction =
        {
            target.x - start.x,
            target.y - start.y
        };

        float length = sqrtf(
            direction.x * direction.x +
            direction.y * direction.y
        );

        if (length <= 0.0f)
        {
            return;
        }

        // 正規化
        direction.x /= length;
        direction.y /= length;

        float speed = 5.0f;

        bullets_[i].position = start;

        bullets_[i].velocity =
        {
            direction.x * speed,
            direction.y * speed
        };

        bullets_[i].radius = 8.0f;
        bullets_[i].isActive = true;

        break;
    }
}


//========================================================
// 弾の更新
//========================================================
void Blue_Boss::UpdateCageBullets()
{
    if (!waterCage_.isActive)
    {
        return;
    }

    for (int i = 0; i < kMaxBullets; i++)
    {
        auto& bullet = bullets_[i];

        if (!bullet.isActive)
        {
            continue;
        }

        bullet.position.x += bullet.velocity.x;
        bullet.position.y += bullet.velocity.y;

        // 檻の中心までの距離
        float dx =
            bullet.position.x - waterCage_.position.x;

        float dy =
            bullet.position.y - waterCage_.position.y;

        float distance = sqrtf(dx * dx + dy * dy);

        // 中心に到達したら弾を消す
        if (distance <= 10.0f)
        {
            bullet.isActive = false;
        }
    }
}


//========================================================
// 水の檻の描画
//========================================================
void Blue_Boss::DrawWaterCage(
    const Camera& camera) const
{
    if (!waterCage_.isActive)
    {
        return;
    }

    Vector2 screenPosition =
        camera.WorldToScreen(waterCage_.position);

    unsigned int color =
        0x00AAFF00u |
        static_cast<unsigned int>(waterCage_.alpha);

    // 水の檻の内部
    Novice::DrawEllipse(
        static_cast<int>(screenPosition.x),
        static_cast<int>(screenPosition.y),
        static_cast<int>(waterCage_.radius),
        static_cast<int>(waterCage_.radius),
        0.0f,
        0x00AAFF30,
        kFillModeSolid
    );

    // 水の檻の外枠
    Novice::DrawEllipse(
        static_cast<int>(screenPosition.x),
        static_cast<int>(screenPosition.y),
        static_cast<int>(waterCage_.radius),
        static_cast<int>(waterCage_.radius),
        0.0f,
        color,
        kFillModeWireFrame
    );

    // 周囲の敵の描画
    for (int i = 0; i < kCageEnemyCount; i++)
    {
        if (!cageEnemies_[i].isActive)
        {
            continue;
        }

        Vector2 enemyScreenPosition =
            camera.WorldToScreen(
                cageEnemies_[i].position
            );

        Novice::DrawEllipse(
            static_cast<int>(enemyScreenPosition.x),
            static_cast<int>(enemyScreenPosition.y),
            static_cast<int>(cageEnemies_[i].radius),
            static_cast<int>(cageEnemies_[i].radius),
            0.0f,
            0x0088FFFF,
            kFillModeSolid
        );
    }
}