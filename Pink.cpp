#include "Pink.h"
#include "Camera.h"
#include "Boss.h"
#include "GameTimer.h"
#include "Collision.h"

#include <Novice.h>
#include <cstdlib>
#include <cmath>

Pink::Pink() {
	state_.current = State::Hover;
	state_.timer = 0;
}

void Pink::Update(Vector2 playerPosition) {

	UpdateMagma();

	if (barrier_.isActive) {
		barrier_.animationTimer++;
	}

	//先に現在の特殊攻撃状態を更新
	UpdateState(playerPosition);

	const bool isHovering = state_.current == State::Hover;
	const bool canWalk = isHovering || state_.current == State::Magma;
	Boss::Update(isHovering, canWalk);
}

void Pink::Draw(const Camera& camera) {
	Boss::Draw(camera);
	DrawAttack(camera);
	DrawBarrier(camera);
	DrawMagma(camera);
}

void Pink::SpawnMagma() {
	const int kShotCount = 15;
	const int kMargin = 32;
	const int kMapWidthPx = kBossMapWidth * kTileSize;
	const int kMapHeightPx = kBossMapHeight * kTileSize;

	const Vector2 origin = GetPosition();
	int spawned = 0;

	for (auto& magma : magma_) {
		if (magma.IsActive) {
			continue;
		}

		magma.launchPosition = origin;
		magma.position = origin;
		magma.landingPosition = {
			static_cast<float>(kMargin + rand() % (kMapWidthPx - 2 * kMargin + 1)),
			static_cast<float>(kMargin + rand() % (kMapHeightPx - 2 * kMargin + 1))
		};

		magma.flightFrame = 0;
		magma.remainTimer.Start(360);
		magma.IsActive = true;
		magma.Islanded = false;

		if (++spawned == kShotCount) {
			break;
		}
	}
}


void Pink::ChangeState(State nextState) {
	state_.current = nextState;
	state_.timer = 0;
	if (nextState == State::Stunned) {
		barrier_.isActive = false;
		ClearBullets();
	}
}

bool Pink::IsBarrierActive() const {
	return barrier_.isActive;
}

void Pink::PrepareBeam(Vector2 playerPosition) {
	Vector2 bossPosition = GetPosition();

	Vector2 differnce = {
		playerPosition.x - bossPosition.x,
		playerPosition.y - bossPosition.y
	};

	float length = std::sqrt(
		differnce.x * differnce.x +
		differnce.y * differnce.y
	);

	if (length > 0.001f) {
		beam_.direction.x = differnce.x / length;
		beam_.direction.y = differnce.y / length;
	}
	else {
		beam_.direction = { 0.0f,1.0f };
	}
}

void Pink::UpdateState(Vector2 playerPosition) {
	state_.timer++;
	switch (state_.current) {
	case State::Hover:
		if (state_.timer >= 90) {
			if (!barrier_.hasActivated && std::rand() % 10 == 0) {
				ActivateBarrier();
				state_.timer = 0;
				break;
			}
			const Vector2 bossPosition = GetPosition();
			const float dx = playerPosition.x - bossPosition.x;
			const float dy = playerPosition.y - bossPosition.y;
			const bool isNear = dx * dx + dy * dy <= kFlameRange * kFlameRange;

			const int nearAttacks[] = { 3,2 };
			const int farAttacks[] = { 1,4 };
			const int roll = std::rand() % 100;

			// マグマ以外では、距離に合った攻撃を80%で選ぶ
			const bool chooseNearAttack = std::rand() % 100 < 80 ? isNear : !isNear;
			const int* attacks = chooseNearAttack ? nearAttacks : farAttacks;
			const int attackNumber = roll < 20 ? 0 : attacks[std::rand() % 2];

			switch (attackNumber)
			{
			case 0:
				ChangeState(State::Magma);
				break;
			case 1:
				PrepareBeam(playerPosition);
				ChangeState(State::BeamWarning);
				break;
			case 2:
			{

				flameAngle_ = std::atan2(
					playerPosition.y - bossPosition.y,
					playerPosition.x - bossPosition.x
				);

				ChangeState(State::FlameWarning);
				break;
			}
			case 3:
				ChangeState(State::Strike);
				break;
			case 4:
				StartLiftObjects();
				ChangeState(State::LiftObjects);
				break;
			}
		}
		break;

	case State::Magma:
		if (state_.timer == 1)
		{
			// 最大15発を同時発射
			SpawnMagma();
		}

		if (state_.timer >= 100)
		{
			ChangeState(State::Hover);
		}
		break;
	case State::BeamWarning:
		//1秒間のビーム予告
		if (state_.timer >= 60) {
			ChangeState(State::Beam);
		}
		break;
	case State::Beam:
	{
		const float angle = TurnToward(
			std::atan2(beam_.direction.y, beam_.direction.x),
			GetPosition(), playerPosition, 0.010f
		);

		beam_.direction = { std::cos(angle),std::sin(angle) };
		//1.5秒間ビーム発射
		if (state_.timer >= 90) {
			ChangeState(State::Hover);
		}
		break;
	}
	case State::FlameWarning:
		if (state_.timer >= 30) {
			ChangeState(State::FlameThrower);
		}
		break;
	case State::FlameThrower:
	{
		flameAngle_ = TurnToward(
			flameAngle_, GetPosition(), playerPosition, 0.010f
		);
		//2秒間火炎放射
		if (state_.timer >= 120) {
			ChangeState(State::Hover);
		}
		break;
	}
	case State::LiftObjects:
		for (auto& object : floatingObjects_) {
			object.position.y -= 1.5f;
		}
		if (state_.timer >= 45) {
			for (auto& object : floatingObjects_) {
				object.angle = std::atan2(
					playerPosition.y - object.position.y,
					playerPosition.x - object.position.x
				);
			}
			ChangeState(State::ThrowObjects);
		}
		break;
	case State::ThrowObjects:
		for (auto& object : floatingObjects_) {
			object.angle = TurnToward(
				object.angle, object.position, playerPosition, 0.008f
			);

			object.position.x += std::cos(object.angle) * 9.0f;
			object.position.y += std::sin(object.angle) * 9.0f;
		}
		if (state_.timer >= 60) {
			ChangeState(State::Hover);
		}
		break;
	case State::Strike:
		//打撃は短め
		if (state_.timer >= 45) {
			ChangeState(State::Hover);
		}
		break;
	case State::Stunned:
		//バリア破壊後、3秒停止
		if (state_.timer >= 180) {
			ChangeState(State::Hover);
		}
		break;
	}
}


void Pink::DrawAttack(const Camera& camera) {
	//cameraは攻撃エフェクトをworld座標から
	//Screen座標へ変換するときに使用する

	switch (state_.current) {
	case State::Hover:
		Novice::ScreenPrintf(10, 80, "Boss State : Hover");
		break;
	case State::Magma:
		Novice::ScreenPrintf(10, 80, "Boss State : Magma");
		break;
	case State::BeamWarning:
	{
		Novice::ScreenPrintf(10, 80, "Boss State ; Beam Warning");

		Vector2 beamStart = GetPosition();
		Vector2 beamEnd = {
			beamStart.x + beam_.direction.x * beam_.length,
			beamStart.y + beam_.direction.y * beam_.length
		};

		Vector2 startScreen =
			camera.WorldToScreen(beamStart);
		Vector2 endScreen =
			camera.WorldToScreen(beamEnd);

		//予告円
		int circleRadius = 35 + state_.timer % 20;

		Novice::DrawEllipse(
			static_cast<int>(startScreen.x),
			static_cast<int>(startScreen.y),
			circleRadius,
			circleRadius,
			0.0f,
			0xFF4444FF,
			kFillModeWireFrame
		);

		Novice::DrawLine(
			static_cast<int>(startScreen.x),
			static_cast<int>(startScreen.y),
			static_cast<int>(endScreen.x),
			static_cast<int>(endScreen.y),
			0xFF4444AA
		);
		break;
	}
	case State::Beam:
	{
		Novice::ScreenPrintf(10, 80, "Boss State : Beam");

		Vector2 beamStart = GetPosition();

		Vector2 beamEnd = {
			beamStart.x + beam_.direction.x * beam_.length,
			beamStart.y + beam_.direction.y * beam_.length
		};

		Vector2 startScreen =
			camera.WorldToScreen(beamStart);
		Vector2 endScreen =
			camera.WorldToScreen(beamEnd);

		//ビームに対して垂直な方向
		Vector2 perpendicular = {
			-beam_.direction.y,
			beam_.direction.x
		};
		//複数の線を並べて太いビームにする
		for (int offset = -beam_.halfWidth;
			offset <= beam_.halfWidth;
			offset++) {
			float offsetX =
				perpendicular.x * static_cast<float>(offset);
			float offsetY =
				perpendicular.y * static_cast<float>(offset);

			Novice::DrawLine(
				static_cast<int>(startScreen.x + offsetX),
				static_cast<int>(startScreen.y + offsetY),
				static_cast<int>(endScreen.x + offsetX),
				static_cast<int>(endScreen.y + offsetY),
				0xFF66CCFF
			);
		}
		//中心を白くする
		Novice::DrawLine(
			static_cast<int>(startScreen.x),
			static_cast<int>(startScreen.y),
			static_cast<int>(endScreen.x),
			static_cast<int>(endScreen.y),
			WHITE
		);

		break;
	}
	case State::FlameWarning:
		Novice::ScreenPrintf(10, 80, "Boss State : FlameWarning");
		DrawFlame(camera, true);
		break;
	case State::FlameThrower:
		Novice::ScreenPrintf(10, 80, "Boss State : FlameThrower");
		DrawFlame(camera, false);
		break;
	case State::LiftObjects:
		Novice::ScreenPrintf(10, 80, "Boss State : LiftObjects");
		DrawFloatingObjects(camera);
		break;
	case State::ThrowObjects:
		Novice::ScreenPrintf(10, 80, "Boss State : ThrowObjects");
		DrawFloatingObjects(camera);
		break;
	case State::Strike:
		Novice::ScreenPrintf(10, 80, "Boss State : Strike");
		break;
	case State::Stunned:
		Novice::ScreenPrintf(10, 80, "Boss State : stunned");
		break;
	}
}

void Pink::StartLiftObjects() {
	const Vector2 origin = GetPosition();
	for (int i = 0;i < kObjectCount;++i) {
		floatingObjects_[i].position = {
			origin.x + static_cast<float>(i - 1) * 72.0f,
			origin.y + 64.0f
		};
	}
}
void Pink::DrawFloatingObjects(const Camera& camera) const {
	const float rotation = static_cast<float>(state_.timer) * 0.06f;
	for (const auto& object : floatingObjects_) {
		const Vector2 screen = camera.WorldToScreen(object.position);

		Novice::DrawBox(
			static_cast<int>(screen.x) - 13,
			static_cast<int>(screen.y) - 13,
			26, 26, rotation, 0xBD7CFFFF, kFillModeSolid
		);
	}
}

void Pink::DrawBarrier(const Camera& camera) {
	if (!barrier_.isActive) {
		return;
	}

	Vector2 bossScreenPosition =
		camera.WorldToScreen(GetPosition());

	const int baseRadius = GetBarrierBaseRadius();

	for (int i = 0; i < barrier_.hp; i++) {
		const int radius = baseRadius + i * 12;

		Novice::DrawEllipse(
			static_cast<int>(bossScreenPosition.x),
			static_cast<int>(bossScreenPosition.y),
			radius,
			radius,
			0.0f,
			0xFF66FFFF,
			kFillModeWireFrame
		);
	}

	for (int i = 0;i < kBarrierObjectCount;++i) {
		if (!barrier_.objectAlive[i]) {
			continue;
		}
		const Vector2 screen =
			camera.WorldToScreen(GetBarrierObjectPosition(i));

		Novice::DrawEllipse(
			static_cast<int>(screen.x),
			static_cast<int>(screen.y),
			kBarrierObjectRadius,
			kBarrierObjectRadius,
			0.0f, 0xFF66FFFF,
			kFillModeSolid
		);
	}

	Novice::ScreenPrintf(
		10,
		100,
		"Barrier HP : %d",
		barrier_.hp
	);
}

void Pink::DrawFlame(const Camera& camera, bool isWarning) const {
	if (isWarning)
	{
		const Vector2 origin = camera.WorldToScreen(GetPosition());

		// 予告線を、炎の左右の端に沿って引く。
		const float lineLength = kFlameRange / std::cos(kFlameHalfAngle);

		for (int side = -1; side <= 1; side += 2)
		{
			const float angle =
				flameAngle_ + kFlameHalfAngle * static_cast<float>(side);

			Novice::DrawLine(
				static_cast<int>(origin.x),
				static_cast<int>(origin.y),
				static_cast<int>(origin.x + std::cos(angle) * lineLength),
				static_cast<int>(origin.y + std::sin(angle) * lineLength),
				0xFFAA00FF
			);
		}

		return;
	}

	for (int row = 1; row <= 9; ++row)
	{
		for (int lane = -2; lane <= 2; ++lane)
		{
			const FlameCircle flame = GetFlameCircle(row, lane);
			const Vector2 screen = camera.WorldToScreen(flame.position);

			Novice::DrawEllipse(
				static_cast<int>(screen.x),
				static_cast<int>(screen.y),
				flame.radius,
				flame.radius,
				0.0f,
				lane == 0 ? 0xFFCC33FF : 0xFF5511FF,
				kFillModeSolid
			);
		}
	}
}

Pink::FlameCircle Pink::GetFlameCircle(int row, int lane) const
{
	const Vector2 origin = GetPosition();
	const float forwardX = std::cos(flameAngle_);
	const float forwardY = std::sin(flameAngle_);
	const float distance = kFlameRange * static_cast<float>(row) / 9.0f;
	const float halfWidth = distance * std::tan(kFlameHalfAngle);
	const float offset = halfWidth * static_cast<float>(lane) / 2.0f;

	return {
		{
			origin.x + forwardX * distance - forwardY * offset,
			origin.y + forwardY * distance + forwardX * offset
		},
		16 + row + (state_.timer + row * 3 + lane + 2) % 5
	};
}

int Pink::GetBarrierBaseRadius() const {
	int pulse = barrier_.animationTimer % 30;
	if (pulse > 15) {
		pulse = 30 - pulse;
	}

	return 55 + pulse / 3;
}

void Pink::ActivateBarrier() {
	if (barrier_.hasActivated) {
		return;
	}
	barrier_.hasActivated = true;
	barrier_.isActive = true;
	barrier_.hp = kBarrierObjectCount;
	barrier_.animationTimer = 0;

	for (bool& alive : barrier_.objectAlive) {
		alive = true;
	}
}
Vector2 Pink::GetBarrierObjectPosition(int index)const {
	constexpr float inset = 2.0f * kTileSize;
	constexpr float width = kBossMapWidth * kTileSize;
	constexpr float height = kBossMapHeight * kTileSize;

	return{
		index % 2 == 0 ? inset : width - inset,
		index < 2 ? inset : height - inset
	};
}
bool Pink::TryBreakBarrierObject(
	Vector2 attackCenter, Vector2 attackHalfSize
) {
	if (!barrier_.isActive) {
		return false;
	}
	for (int i = 0;i < kBarrierObjectCount;++i) {
		if (!barrier_.objectAlive[i]) {
			continue;
		}
		if (collision::IntersectsBoxEllipse(
			attackCenter, attackHalfSize, GetBarrierObjectPosition(i),
			{ kBarrierObjectRadius,kBarrierObjectRadius }
		)) {
			barrier_.objectAlive[i] = false;
			if (--barrier_.hp == 0) {
				ChangeState(State::Stunned);
			}
			return true;
		}
	}
	return false;
}
bool Pink::IsFlameHit(Vector2 playerPosition, Vector2 playerHalfSize) const
{
	// 実際に火を吹いている間だけ判定する。
	if (state_.current != State::FlameThrower)
	{
		return false;
	}

	for (int row = 1; row <= 9; ++row)
	{
		for (int lane = -2; lane <= 2; ++lane)
		{
			const FlameCircle flame = GetFlameCircle(row, lane);
			const float radius = static_cast<float>(flame.radius);

			if (collision::IntersectsBoxEllipse(
				playerPosition, playerHalfSize,
				flame.position, { radius, radius }))
			{
				return true;
			}
		}
	}

	return false;
}

bool Pink::IsBeamHit(
	Vector2 playerPosition,
	Vector2 playerHalfSize
) const
{
	// ビーム発射中だけ判定する
	if (state_.current != State::Beam)
	{
		return false;
	}

	const Vector2 beamStart = GetPosition();

	const Vector2 beamEnd = {
		beamStart.x + beam_.direction.x * beam_.length,
		beamStart.y + beam_.direction.y * beam_.length
	};

	return collision::IntersectsBoxBeam(
		playerPosition,
		playerHalfSize,
		beamStart,
		beamEnd,
		static_cast<float>(beam_.halfWidth)
	);
}

bool Pink::IsMagmaHit(
	Vector2 playerPosition,
	Vector2 playerHalfSize
) const {
	for (const auto& magma : magma_) {
		if (!magma.IsActive || !magma.Islanded) {
			continue;
		}

		//描画と同じ楕円の半径を使う
		const int pulse = magma.remainTimer.GetRemaining() % 20;
		const int radius = static_cast<int>(magma.radius) + pulse / 4;
		const Vector2 ellipseRadius = {
			static_cast<float>(radius),
			static_cast<float>(radius / 2)
		};

		if (collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize, magma.position, ellipseRadius)) {
			return true;
		}
	}
	return false;
}

void Pink::UpdateMagma() {
	for (int i = 0;i < kMaxMagma;i++) {
		if (!magma_[i].IsActive) {
			continue;
		}
		if (!magma_[i].Islanded) {
			auto& magma = magma_[i];
			const int kFilghtFrames = 60;

			++magma.flightFrame;
			const float t = static_cast<float>(magma.flightFrame) / kFilghtFrames;

			const float dx = magma.landingPosition.x - magma.launchPosition.x;
			const float dy = magma.landingPosition.y - magma.launchPosition.y;

			//遠く下へ飛ぶ弾も、最初はいったん上に上がる
			const float arcHeight = 100.0f + (dy > 0.0f ? dy / 4.0f : 0.0f);

			magma.position.x = magma.launchPosition.x + dx * t;
			magma.position.y = magma.launchPosition.y + dy * t
				- 4.0f * arcHeight * t * (1.0f - t);

			if (magma.flightFrame >= kFilghtFrames) {
				magma.position = magma.landingPosition;
				magma.Islanded = true;
			}

		}
		else 
		{
			magma_[i].remainTimer.Update();
			if (magma_[i].remainTimer.IsFinished()) {
				magma_[i].IsActive = false;
				magma_[i].Islanded = false;
			}
		}
	}
}

void Pink::DrawMagma(const Camera& camera) {
	for (int i = 0;i < kMaxMagma;i++) {
		if (!magma_[i].IsActive) {
			continue;
		}

		Vector2 screenPosition =
			camera.WorldToScreen(
				magma_[i].position
			);

		if (!magma_[i].Islanded) {
			// 飛行中のマグマ
			Novice::DrawEllipse(
				static_cast<int>(screenPosition.x),
				static_cast<int>(screenPosition.y),
				static_cast<int>(magma_[i].radius),
				static_cast<int>(magma_[i].radius),
				0.0f,
				0xFF4400FF,
				kFillModeSolid
			);

			// 中心の黄色い部分
			Novice::DrawEllipse(
				static_cast<int>(screenPosition.x),
				static_cast<int>(screenPosition.y),
				static_cast<int>(
					magma_[i].radius / 2.0f
					),
				static_cast<int>(
					magma_[i].radius / 2.0f
					),
				0.0f,
				0xFFFF00FF,
				kFillModeSolid
			);
		}
		else {
			// 着弾後のマグマ
			int pulse =
				magma_[i].remainTimer.GetRemaining() % 20;

			int radius =
				static_cast<int>(
					magma_[i].radius
					) + pulse / 4;

			Novice::DrawEllipse(
				static_cast<int>(screenPosition.x),
				static_cast<int>(screenPosition.y),
				radius,
				radius / 2,
				0.0f,
				0xFF3300FF,
				kFillModeSolid
			);

			Novice::DrawEllipse(
				static_cast<int>(screenPosition.x),
				static_cast<int>(screenPosition.y),
				radius / 2,
				radius / 4,
				0.0f,
				0xFFAA00FF,
				kFillModeSolid
			);
		}
	}
}
