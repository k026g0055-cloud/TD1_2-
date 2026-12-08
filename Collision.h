#pragma once

#include "Vector2.h"
#include <algorithm>
#include <cmath>

class collision
{
public:
	//軸に平行な四角と楕円が重なっているか調べる
	//マグマの当たり判定
	static bool IntersectsBoxEllipse(
		Vector2 boxCenter, Vector2 boxHalfSize,
		Vector2 ellipseCenter, Vector2 ellipseRadius) {
		if (ellipseRadius.x <= 0.0f || ellipseRadius.y <= 0.0f) {
			return false;
		}

		//四角の中で、楕円の中心に最も近い点を求める
		const float closetX = std::clamp(
			ellipseCenter.x,
			boxCenter.x - boxHalfSize.x,
			boxCenter.x + boxHalfSize.x
		);

		const float closetY = std::clamp(
			ellipseCenter.y,
			boxCenter.y - boxHalfSize.y,
			boxCenter.y + boxHalfSize.y
		);

		//その点が楕円の内側か、境界上にあれば当たり
		const float dx = (closetX - ellipseCenter.x) / ellipseRadius.x;
		const float dy = (closetY - ellipseCenter.y) / ellipseRadius.y;
		return dx * dx + dy * dy <= 1.0f;
	}

	//火炎放射当たり判定
    // 四角形とビームの当たり判定
    static bool IntersectsBoxBeam(
        Vector2 boxCenter,
        Vector2 boxHalfSize,
        Vector2 beamStart,
        Vector2 beamEnd,
        float beamHalfWidth)
    {
        // ビームのベクトル
        Vector2 beamVector = {
            beamEnd.x - beamStart.x,
            beamEnd.y - beamStart.y
        };

        // ビームの長さを求める
        float beamLength = sqrtf(
            beamVector.x * beamVector.x +
            beamVector.y * beamVector.y
        );

        // 長さが0に近い場合は判定しない
        if (beamLength <= 0.001f)
        {
            return false;
        }

        // ビームの方向ベクトルを正規化
        Vector2 beamDirection = {
            beamVector.x / beamLength,
            beamVector.y / beamLength
        };

        // ビームに対して垂直なベクトル
        Vector2 perpendicular = {
            -beamDirection.y,
            beamDirection.x
        };

        // ビームの中心座標
        Vector2 beamCenter = {
            (beamStart.x + beamEnd.x) / 2.0f,
            (beamStart.y + beamEnd.y) / 2.0f
        };

        // ビームの長さの半分
        float beamHalfLength = beamLength / 2.0f;

        // プレイヤーとビームの中心座標の差
        Vector2 difference = {
            boxCenter.x - beamCenter.x,
            boxCenter.y - beamCenter.y
        };

        // 判定に使用する4つの軸
        Vector2 axes[4] = {
            { 1.0f, 0.0f },
            { 0.0f, 1.0f },
            beamDirection,
            perpendicular
        };

        // 分離軸定理（SAT）
        for (int i = 0; i < 4; i++)
        {
            Vector2 axis = axes[i];

            // 中心座標間の距離を軸に投影
            float distance = fabsf(
                difference.x * axis.x +
                difference.y * axis.y
            );

            // プレイヤーの投影半径
            float boxRadius =
                boxHalfSize.x * fabsf(axis.x) +
                boxHalfSize.y * fabsf(axis.y);

            // ビームの投影半径
            float beamRadius =
                beamHalfLength * fabsf(
                    beamDirection.x * axis.x +
                    beamDirection.y * axis.y
                ) +
                beamHalfWidth * fabsf(
                    perpendicular.x * axis.x +
                    perpendicular.y * axis.y
                );

            // 投影範囲が重なっていなければ当たっていない
            if (distance > boxRadius + beamRadius)
            {
                return false;
            }
        }

        // すべての軸で重なっていれば当たり
        return true;
    }
};

