#include "Green_Boss.h"
#include "Camera.h"
#include "Collision.h"

#include <Novice.h>
#include <cmath>
#include <algorithm>
#include <limits>

namespace {
	const int kHoverFrames = 120;
	const int kWindFrames = 45;
	const float kDashMargin = 30.0f;
	const float kDashAfterBounce = 252.0f;
	const int kWindBladeDelayFrames = 8;
	const float kWindBladeSideSpacing = 30.0f;
	const int kWindBladeRadius = 20;
	const float kDashSpeed = 14.0f;
	const float kWindSpeed = 6.0f;
	const float kWindSpread = 0.25f;
	const int kTornadoFrames = 100;
	const float kTornadoSpeed = 3.0f;
	const int kRootWarningFrames = 36;
	const int kRootSpikeFrames = 24;
	const int kVineWarningFrames = 36;
	const int kVineBindFrames = 30;
	const int kVineRadiusX = 36;
	const int kVineRadiusY = 24;
	const int kWindBladeSpawnInterval = 4;
	const int kWindBladeLifeFrames = 120;
}

Green::Green() {
	timer_.Start(kHoverFrames);
}

void Green::Update(Vector2 playerPosition) {
	if (state_ == State::Dash) {
		MoveDash();
	}

	timer_.Update();

	if (timer_.IsFinished()) {
		switch (state_) {
		case State::Hover:
		{
			const Vector2 origin = GetPosition();
			windAngle_ = std::atan2(
				playerPosition.y - origin.y,
				playerPosition.x - origin.x
			);

			switch (nextAttack_) {
			case 0:
				state_ = State::WindShot;
				timer_.Start(kWindFrames);
				break;
			case 1:
				state_ = State::Tornado;
				timer_.Start(kTornadoFrames);
				break;
			case 2:
				StartDash();
				break;
			case 3:
				rootPosition_ = playerPosition;
				state_ = State::RootWarning;
				timer_.Start(kRootWarningFrames);
				break;
			case 4:
				vinePosition_ = playerPosition;
				state_ = State::VineWarning;
				timer_.Start(kVineWarningFrames);
				break;
			}
			nextAttack_ = (nextAttack_ + 1) % 5;
			break;
		}
		case State::RootWarning:
			state_ = State::RootSpike;
			timer_.Start(kRootSpikeFrames);
			break;

		case State::Dash:
			state_ = State::WindBlade;
			timer_.Start(kWindBladeDelayFrames + 1);
			break;
		case State::VineWarning:
			state_ = State::VineBind;
			timer_.Start(kVineBindFrames);
			break;
		case State::WindShot:
		case State::Tornado:
		case State::RootSpike:
		case State::VineBind:
		case State::WindBlade:
			state_ = State::Hover;
			timer_.Start(kHoverFrames);
			break;
		}
	}
	const bool isHovering = state_ == State::Hover;
	Boss::Update(isHovering, isHovering);
	UpdateWindBladeTrail();
}

void Green::Draw(const Camera& camera) {
	DrawPlants(camera);
	for (const WindBladeMark& mark : windBladeMarks_) {
		if (mark.life.IsFinished()) {
			continue;
		}
		const Vector2 center = mark.position;
		const Vector2 side = mark.side;
		const Vector2 forward = { side.y,-side.x };
		const auto toScreen = [&](float along, float across) {
			return camera.WorldToScreen({
				center.x + forward.x * along + side.x * across,
				center.y + forward.y * along + side.y * across
				});
			};

		const auto drawTriangle = [](Vector2 a, Vector2 b, Vector2 c, unsigned int color) {
			Novice::DrawTriangle(
				static_cast<int>(a.x), static_cast<int>(a.y),
				static_cast<int>(b.x), static_cast<int>(b.y),
				static_cast<int>(c.x), static_cast<int>(c.y),
				color, kFillModeSolid
			);
			};

		const Vector2 root = toScreen(-16.0f, 0.0f);
		for (int lane = -1; lane <= 1; ++lane) {
			const float spread = static_cast<float>(lane);
			const float tipAlong = lane == 0 ? 32.0f : 12.0f;
			const float edgeAlong = lane == 0 ? 3.0f : -2.0f;
			const Vector2 tip = toScreen(tipAlong, spread * 50.0f);
			const Vector2 edgeA = toScreen(edgeAlong, spread * 26.0f - 8.0f);
			const Vector2 edgeB = toScreen(edgeAlong, spread * 26.0f + 8.0f);

			drawTriangle(root, edgeA, tip, 0xC8FFDDFF);
			drawTriangle(root, tip, edgeB, 0x55DDAAFF);
		}

	}
	Boss::Draw(camera);
	if (state_ == State::Hover) {
		return;
	}
	if (state_ == State::Tornado) {
		DrawTornado(camera);
		return;
	}
	if (state_ == State::RootWarning || state_ == State::RootSpike) {
		DrawRoot(camera);
		return;
	}
	if (state_ == State::VineWarning || state_ == State::VineBind) {
		DrawVine(camera);
		return;
	}
	if (state_ != State::WindShot) {
		return;
	}

	for (int lane = -1;lane <= 1;++lane) {
		const float angle = windAngle_ + kWindSpread * static_cast<float>(lane);
		const Vector2 screen = camera.WorldToScreen(
			GetWindPosition(kWindSpeed, angle)
		);

		Novice::DrawEllipse(
			static_cast<int>(screen.x), static_cast<int>(screen.y),
			18, 18, 0.0f, 0x66FFDDAA, kFillModeWireFrame
		);
	}
}

void Green::TakeDamage(int damage) {
	if (damage <= 0 || hp_ <= 0) {
		return;
	}
	hp_ = damage >= hp_ ? 0 : hp_ - damage;

	//hpが半分以下になったとき、戦闘中に1度だけ召喚する
	if (hp_ > 0 && hp_ <= kMaxHp / 2 && !hasSummonedPlant_) {
		SummonPlants();
	}
	if (hp_ <= 0) {
		return;
	}
	const int kHealAmount = 2;
	int healAmount = 0;
	if (!hasHealedAtHalf_ && hp_ <= kMaxHp / 2) {
		hasHealedAtHalf_ = true;
		healAmount += kHealAmount;
	}
	if (!hasHealedAtQuarter_ && hp_ <= kMaxHp / 4) {
		hasHealedAtQuarter_ = true;
		healAmount += kHealAmount;
	}
	hp_ = (std::min)(hp_ + healAmount, kMaxHp);
}

bool Green::TryHitBody(
	Vector2 attackCenter, Vector2 attackHalfSize, int damage
) {
	if (hp_ <= 0 || damage <= 0) {
		return false;
	}
	if (!collision::IntersectsBoxEllipse(
		attackCenter, attackHalfSize, GetPosition(), { 30.0f,30.0f })) {
		return false;
	}
	TakeDamage(damage);
	return true;
}

void Green::SummonPlants() {
	const float kMargin = 48.0f;
	const float kMapWidthPx = kBossMapWidth * kTileSize;
	const float kMapHeightPx = kBossMapHeight * kTileSize;

	const Vector2 origin = GetPosition();

	for (int i = 0;i < kPlantCount;i++) {
		const float offsetX = static_cast<float>(i - 1) * 110.0f;
		const float offsetY = i == 1 ? 140.0f : 70.0f;

		PlantPositions_[i] = {
			std::clamp(origin.x + offsetX,kMargin,kMapWidthPx - kMargin),
			std::clamp(origin.y + offsetY,kMargin,kMapHeightPx - kMargin)
		};
	}
	hasSummonedPlant_ = true;
}

void Green::StartDash() {
	const float maxX = kBossMapWidth * kTileSize - kDashMargin;
	const float maxY = kBossMapHeight * kTileSize - kDashMargin;
	const auto distanceToEdge = [](float position, float direction, float max) {
		if (std::abs(direction) < 0.0001f) {
			return std::numeric_limits<float>::infinity();
		}
		const float edge = direction > 0.0f ? max : kDashMargin;
		return (edge - position) / direction;
		};
	const Vector2 position = GetPosition();
	dashPath_.start = {
		std::clamp(position.x,kDashMargin,maxX),
		std::clamp(position.y,kDashMargin,maxY)
	};
	dashPath_.direction = {
		std::cos(windAngle_),std::sin(windAngle_)
	};
	const Vector2 direction = dashPath_.direction;
	const float distanceX = distanceToEdge(dashPath_.start.x, direction.x, maxX);
	const float distanceY = distanceToEdge(dashPath_.start.y, direction.y, maxY);

	dashPath_.distanceToWall = (std::min)(distanceX, distanceY);
	dashPath_.reflectedDirection = {
		distanceX <= distanceY ? -direction.x : direction.x,
		distanceY <= distanceX ? -direction.y : direction.y
	};
	const Vector2 wall = {
		dashPath_.start.x + direction.x * dashPath_.distanceToWall,
		dashPath_.start.y + direction.y * dashPath_.distanceToWall
	};

	const Vector2 reflected = dashPath_.reflectedDirection;
	const float nextWall = (std::min)(
		distanceToEdge(wall.x, reflected.x, maxX),
		distanceToEdge(wall.y, reflected.y, maxY)
		);
	dashPath_.totalDistance = dashPath_.distanceToWall
		+ std::clamp(nextWall, 0.0f, kDashAfterBounce);

	dashPath_.frames = (std::max)(
		1, static_cast<int>(std::ceil(dashPath_.totalDistance / kDashSpeed))
		);
	state_ = State::Dash;
	timer_.Start(dashPath_.frames);
}
Vector2 Green::GetDashPosition(float distance) const {
	distance = std::clamp(distance, 0.0f, dashPath_.totalDistance);

	const float beforeBounce = (std::min)(distance, dashPath_.distanceToWall);
	const float afterBounce = distance - beforeBounce;

	return {
		dashPath_.start.x + dashPath_.direction.x * beforeBounce
		+ dashPath_.reflectedDirection.x * afterBounce,
		dashPath_.start.y + dashPath_.direction.y * beforeBounce
		+ dashPath_.reflectedDirection.y * afterBounce
	};
}

void Green::MoveDash() {
	const float distance = (timer_.GetElapsed() + 1) * kDashSpeed;
	SetPosition(GetDashPosition(distance));
}

void Green::UpdateWindBladeTrail() {
	for (WindBladeMark& mark : windBladeMarks_) {
		if (!mark.life.IsFinished()) {
			mark.life.Update();
		}
	}
	if (!IsWindBladeActive()) {
		return;
	}
	const int bladeFrame = GetWindBladeFrame();
	if (bladeFrame > dashPath_.frames) {
		return;
	}
	//4フレームおきに置きに、軌跡の終点にも1枚置く
	if (bladeFrame % kWindBladeSpawnInterval != 0 && bladeFrame != dashPath_.frames) {
		return;
	}
	WindBladeMark& mark = windBladeMarks_[nextWindBladeMark_];
	mark.position = GetWindBladePosition(0.0f);
	const Vector2 sidePoint = GetWindBladePosition(1.0f);
	mark.side = {
		sidePoint.x - mark.position.x,
		sidePoint.y - mark.position.y
	};
	mark.life.Start(kWindBladeLifeFrames);
	nextWindBladeMark_ = (nextWindBladeMark_ + 1) % kMaxWindBladeMarks;
}

int Green::GetWindBladeFrame() const {
	const int dashFrames = state_ == State::WindBlade ? dashPath_.frames : 0;
	return dashFrames + timer_.GetElapsed() - kWindBladeDelayFrames;
}

bool Green::IsWindBladeActive() const {
	return (state_ == State::Dash || state_ == State::WindBlade)
		&& GetWindBladeFrame() >= 0;
}

Vector2 Green::GetWindBladePosition(float sideOffset) const {
	const float distance = static_cast<float>(GetWindBladeFrame()) * kDashSpeed;
	const Vector2 center = GetDashPosition(distance);
	const Vector2 direction = distance < dashPath_.distanceToWall
		? dashPath_.direction
		: dashPath_.reflectedDirection;

	return {
		center.x - direction.y * sideOffset,
		center.y + direction.x * sideOffset
	};
}

Vector2 Green::GetWindPosition(float speed, float angle) const {
	const Vector2 origin = GetPosition();
	const float distance = speed * static_cast<float>(timer_.GetElapsed());

	return {
		origin.x + std::cos(angle) * distance,
		origin.y + std::sin(angle) * distance
	};
}
bool Green::IsAttackHit(Vector2 playerPosition, Vector2 playerHalfSize)const {
	for (const WindBladeMark& mark : windBladeMarks_) {
		if (mark.life.IsFinished()) {
			continue;
		}
		for (int lane = -1;lane <= 1;++lane) {
			const float offset = static_cast<float>(lane) * kWindBladeSideSpacing;
			const Vector2 center = {
		   mark.position.x + mark.side.x * offset,
		   mark.position.y + mark.side.y * offset
			};
			if (collision::IntersectsBoxEllipse(
				playerPosition, playerHalfSize, center,
				{ kWindBladeRadius,kWindBladeRadius }
			)) {
				return true;
			}
		}
	}
	switch (state_) {
	case State::WindShot:
		for (int lane = -1;lane <= 1;++lane) {
			const float angle = windAngle_
				+ kWindSpeed * static_cast<float>(lane);

			if (collision::IntersectsBoxEllipse(
				playerPosition, playerHalfSize,
				GetWindPosition(kWindSpeed, angle), { 18.0f,18.0f })) {
				return true;
			}
		}
		return false;
	case State::Tornado:
		return collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize,
			GetWindPosition(kTornadoSpeed, windAngle_), { 32.0f,18.0f }
		);

	case State::Dash:
		return collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize, GetPosition(), { 30.0f,30.0f }
		);
	case State::WindBlade:
		return false;
	case State::RootSpike:
		return collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize, rootPosition_, { 42.0f,26.0f }
		);
	case State::Hover:
	case State::RootWarning:
		return false;
	case State::VineWarning:
		return false;
	case State::VineBind:
		return collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize, vinePosition_,
			{ kVineRadiusX,kVineRadiusY }
		);
	}
	return false;
}

void Green::DrawPlants(const Camera& camera) const {
	if (!hasSummonedPlant_) {
		return;
	}
	for (const Vector2& position : PlantPositions_) {
		const Vector2 screen = camera.WorldToScreen(position);
		const int x = static_cast<int>(screen.x);
		const int y = static_cast<int>(screen.y);

		Novice::DrawEllipse(x, y, 18, 12, -0.5f, 0x44BB55FF, kFillModeSolid);
		Novice::DrawEllipse(x + 9, y - 8, 15, 9, 0.5f, 0x88EE66FF, kFillModeSolid);
	}
}
void Green::DrawTornado(const Camera& camera)const {
	const int elapsed = timer_.GetElapsed();

	const Vector2 screen = camera.WorldToScreen(
		GetWindPosition(kTornadoSpeed, windAngle_)
	);

	const int x = static_cast<int>(screen.x);
	const int y = static_cast<int>(screen.y);

	for (int ring = 0;ring < 7;++ring) {
		const float phase = static_cast<float>(elapsed) * 0.25f
			+ static_cast<float>(ring) * 0.8f;
		const int sway = static_cast<int>(std::sin(phase) * (3.0f + ring));
		const int width = 12 + ring * 5;

		Novice::DrawEllipse(
			x + sway, y - ring * 8,

			width, 7, 0.0f,
			ring % 2 == 0 ? 0x88FFCCFF : 0xCCFFEEFF,
			kFillModeWireFrame
		);
	}
}
void Green::DrawRoot(const Camera& camera) const {
	const Vector2 screen = camera.WorldToScreen(rootPosition_);
	const int x = static_cast<int>(screen.x);
	const int y = static_cast<int>(screen.y);

	if (state_ == State::RootWarning) {
		Novice::DrawEllipse(
			x, y, 42, 26, 0.0f, 0xAAFF55FF, kFillModeWireFrame
		);
		return;
	}

	Novice::DrawEllipse(
		x, y, 42, 26, 0.0f, 0x386B30FF, kFillModeSolid
	);

	const int height = (std::min)(timer_.GetElapsed() + 1, 6) * 12;
	for (int root = -1;root <= 1;++root) {
		const int rootHeight = root == 0 ? height : height * 2 / 3;
		Novice::DrawEllipse(
			x + root * 22, y - rootHeight / 2,
			9, rootHeight / 2, 0.0f, 0x79BF42FF, kFillModeSolid
		);
	}
}
void Green::DrawVine(const Camera& camera)const {
	const Vector2 screen = camera.WorldToScreen(vinePosition_);
	const int x = static_cast<int>(screen.x);
	const int y = static_cast<int>(screen.y);

	Novice::DrawEllipse(
		x, y, kVineRadiusX, kVineRadiusY,
		0.0f, 0x99EE55FF, kFillModeWireFrame
	);
	if (state_ == State::VineBind) {
		Novice::DrawEllipse(x, y, 30, 7, 0.7f, 0x44BB44FF, kFillModeSolid);
		Novice::DrawEllipse(x, y, 30, 7, -0.7f, 0x66DD44DD, kFillModeSolid);
	}
}