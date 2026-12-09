#include "Green_Boss.h"
#include "Camera.h"
#include "Collision.h"
#include "GameSprites.h"

#include <Novice.h>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <limits>

namespace {
	const int kHoverFrames = 120;
	const int kWindFrames = 90;
	const float kDashMargin = 96.0f;
	const float kDashAfterBounce = 252.0f;
	const int kWindBladeDelayFrames = 8;
	const float kWindBladeSideSpacing = 30.0f;
	const int kWindBladeRadius = 20;
	const float kDashSpeed = 14.0f;
	const float kWindSpeed = 10.0f;
	const float kWindSpread = 0.25f;
	const int kTornadoFrames = 150;
	const float kTornadoSpeed = 5.0f;
	const int kRootWarningFrames = 36;
	const int kRootSpikeFrames = 24;
	const int kVineWarningFrames = 36;
	const int kVineBindFrames = 30;
	const int kVineRadiusX = 36;
	const int kVineRadiusY = 24;
	const int kWindBladeSpawnInterval = 4;
	const int kWindBladeLifeFrames = 120;
	constexpr int kPlantFramesPerPose = 12;
	constexpr float kPlantMoveSpeed = 1.2f;
	constexpr float kPlantStopDistance = 52.0f;
}

Green::Green() : Boss(96.0f) {
	timer_.Start(kHoverFrames);
}

void Green::Update(Vector2 playerPosition) {
	if (isPlantActive_) {
		UpdatePlants(playerPosition);
	}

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
				remainingDashes_ = 5;
				wasHitDuringDashGimmick_ = false;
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
		case State::Stunned:
			state_ = State::Hover;
			timer_.Start(kHoverFrames);
			break;
		case State::WindShot:
		case State::Tornado:
		case State::RootSpike:
		case State::VineBind:
			state_ = State::Hover;
			timer_.Start(kHoverFrames);
			break;
		case State::WindBlade:
			if (remainingDashes_ > 0) {
				--remainingDashes_;
				const Vector2 origin = GetPosition();
				windAngle_ = std::atan2(
					playerPosition.y - origin.y,
					playerPosition.x - origin.x
				);
				StartDash();
			} else {
				state_ = State::WaitForWindBlades;
			}
			break;
		case State::WaitForWindBlades:
			break;
		}
	}
	const bool isHovering = state_ == State::Hover;
	Boss::Update(isHovering, isHovering);
	UpdateWindBladeTrail();

	UpdateAnimation();
}

void Green::Draw(const Camera& camera) {
	DrawPlants(camera);
	for (const WindBladeMark& mark : windBladeMarks_) {
		if (mark.life.IsFinished()) {
			continue;
		}

		const float angle = std::atan2(-mark.side.x, mark.side.y);
		const float diameter = kWindBladeRadius * 2.0f;
		for (int lane = -1; lane <= 1; ++lane) {
			const float spread = static_cast<float>(lane);
			const float offset = spread * kWindBladeSideSpacing;
			const Vector2 screen = camera.WorldToScreen({
				mark.position.x + mark.side.x * offset,
				mark.position.y + mark.side.y * offset
			});
			GameSprites::windBlade.Draw(
				screen, { diameter, diameter }, angle + spread * 0.45f
			);
		}
	}
	if (state_ == State::Dash) {
		constexpr int kAfterimageCount = 3;
		constexpr int kAfterimageFrameSpacing = 3;
		const int drawRadius = GetDrawRadius();

		for (int i = kAfterimageCount; i >= 1; --i) {
			const int frame = timer_.GetElapsed() - i * kAfterimageFrameSpacing;
			if (frame < 0) {
				continue;
			}

			const float distance = static_cast<float>(frame) * kDashSpeed;
			const Vector2 screen = camera.WorldToScreen(GetDashPosition(distance));
			const unsigned int alpha = 0xA0u - static_cast<unsigned int>(i) * 0x28u;
			DrawBodyCircle(screen, drawRadius, alpha);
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

		GameSprites::windBullet.Draw(screen, { 64.0f, 64.0f });
	}
}

void Green::TakeDamage(int damage)
{
	if (damage <= 0 ||
	IsDead() ||
	isPlantActive_)
	{
		return;
	}

	// 親クラスのHPを減らす
	Boss::TakeDamage(damage);

	// 撃破された場合
	if (IsDead())
	{
		return;
	}

	// HPが半分以下になったら植物を召喚
	if (GetHp() <= GetMaxHp() / 2 &&
		!hasSummonedPlant_)
	{
		SummonPlants();
	}

	const int kHealAmount = 200;
	int healAmount = 0;

	// HPが半分以下になったら回復
	if (!hasHealedAtHalf_ &&
		GetHp() <= GetMaxHp() / 2)
	{
		hasHealedAtHalf_ = true;
		healAmount += kHealAmount;
	}

	// HPが4分の1以下になったら回復
	if (!hasHealedAtQuarter_ &&
		GetHp() <= GetMaxHp() / 4)
	{
		hasHealedAtQuarter_ = true;
		healAmount += kHealAmount;
	}

	// HPを回復
	Heal(healAmount);
}

bool Green::IsDefeated() const {
	return IsDead();
}

bool Green::TryHitBody(
	Vector2 attackCenter, Vector2 attackHalfSize, int damage
) {
	if (IsDead() || damage <= 0) {
		return false;
	}
	if (!collision::IntersectsBoxEllipse(
		attackCenter, attackHalfSize, GetPosition(), { GetRadius(), GetRadius() })) {
		return false;
	}
	TakeDamage(damage);
	return true;
}

void Green::SummonPlants() {
	constexpr float kMargin = 48.0f;
	constexpr float kSpacing = 110.0f;
	constexpr int kJitter = 20;
	constexpr int kSpawnColumns = 5;
	constexpr int kSpawnRows = 4;
	constexpr float kSpawnWidth = (kSpawnColumns - 1) * kSpacing;
	constexpr float kSpawnHeight = (kSpawnRows - 1) * kSpacing;
	constexpr float kInset = kMargin + kJitter;
	const Vector2 origin = GetPosition();
	const float left = std::clamp(origin.x - kSpawnWidth * 0.5f,
		kInset, kBossMapWidth * kTileSize - kInset - kSpawnWidth);
	const float top = std::clamp(origin.y - kSpawnHeight * 0.5f,
		kInset, kBossMapHeight * kTileSize - kInset - kSpawnHeight);

	Vector2 spawnPoints[kSpawnRows * kSpawnColumns];
	int pointCount = 0;
	for (int row = 0; row < kSpawnRows; ++row) {
		for (int column = 0; column < kSpawnColumns; ++column) {
			const Vector2 point = {
				left + column * kSpacing + (std::rand() % (2 * kJitter + 1) - kJitter),
				top + row * kSpacing + (std::rand() % (2 * kJitter + 1) - kJitter)
			};
			if (std::hypot(point.x - origin.x, point.y - origin.y) >= GetRadius() + kPlantRadius) {
				spawnPoints[pointCount++] = point;
			}
		}
	}

	for (int i = 0; i < kPlantCount; ++i) {
		const int selected = std::rand() % pointCount;
		PlantPositions_[i] = spawnPoints[selected];
		spawnPoints[selected] = spawnPoints[--pointCount];

		plantHp_[i] = kPlantMaxHp;
		plantDirections_[i] = { 0.0f, 1.0f };
	}
	plantAnimationFrame_ = 0;
	hasSummonedPlant_ = true;
	isPlantActive_ = true;
}

void Green::UpdatePlants(Vector2 playerPosition) {
	const int cycleFrames = kPlantFramesPerPose * GameSprites::mandragora.frameCount;
	plantAnimationFrame_ = (plantAnimationFrame_ + 1) % cycleFrames;

	for (int i = 0; i < kPlantCount; ++i) {
		if (plantHp_[i] <= 0) {
			continue;
		}

		Vector2& position = PlantPositions_[i];
		const Vector2 toPlayer = { playerPosition.x - position.x, playerPosition.y - position.y };
		const float distance = std::hypot(toPlayer.x, toPlayer.y);
		if (distance <= kPlantStopDistance) {
			continue;
		}

		const float step = (std::min)(kPlantMoveSpeed, distance - kPlantStopDistance);
		plantDirections_[i] = toPlayer;
		position.x += toPlayer.x * (step / distance);
		position.y += toPlayer.y * (step / distance);
	}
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
	if (state_ == State::Stunned)
	{
		return false;
	}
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
				+ kWindSpread * static_cast<float>(lane);

			if (collision::IntersectsBoxEllipse(
				playerPosition, playerHalfSize,
				GetWindPosition(kWindSpeed, angle), { 32.0f, 32.0f })) {
				return true;
			}
		}
		return false;
	case State::Tornado:
		return collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize,
			GetWindPosition(kTornadoSpeed, windAngle_),
			{ 64.0f, 36.0f }
		);

	case State::Dash:
		return collision::IntersectsBoxEllipse(
			playerPosition, playerHalfSize,
			GetPosition(),
			{ GetRadius(), GetRadius() }
		);
	case State::WindBlade:
	case State::WaitForWindBlades:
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

bool Green::FinishDashGimmick(bool hit) {
	if (state_ != State::Dash &&
		state_ != State::WindBlade &&
		state_ != State::WaitForWindBlades) {
		return false;
	}
	wasHitDuringDashGimmick_ |= hit;
	if (state_ != State::WaitForWindBlades) {
		return false;
	}
	for (const WindBladeMark& mark : windBladeMarks_) {
		if (!mark.life.IsFinished()) {
			return false;
		}
	}
	state_ = State::Hover;
	timer_.Start(kHoverFrames);
	return !wasHitDuringDashGimmick_;
}

void Green::DrawPlants(const Camera& camera) const {
	if (!hasSummonedPlant_) {
		return;
	}

	for (int i = 0; i < kPlantCount; i++)
	{
		// 破壊済みの植物は描画しない
		if (plantHp_[i] <= 0)
		{
			continue;
		}

		const Vector2 screen =
			camera.WorldToScreen(PlantPositions_[i]);

		const int x = static_cast<int>(screen.x);
		const int y = static_cast<int>(screen.y);

		const Vector2 direction = plantDirections_[i];
		const GameSprites::Sprite* sprite = &GameSprites::mandragora;
		float width = 64.0f;
		if (std::abs(direction.x) > std::abs(direction.y)) {
			sprite = &GameSprites::mandragoraRight;
			if (direction.x < 0.0f) {
				width = -width;
			}
		} else if (direction.y < 0.0f) {
			sprite = &GameSprites::mandragoraBehind;
		}

		sprite->Draw(
			{ screen.x, screen.y - 8.0f }, { width, 64.0f },
			0.0f, plantAnimationFrame_ / kPlantFramesPerPose
		);

		// 植物のHPゲージ
		Novice::DrawBox(
			x - 18, y + 25,
			36, 6,
			0.0f, 0x333333FF,
			kFillModeSolid
		);

		Novice::DrawBox(
			x - 18, y + 25,
			12 * plantHp_[i], 6,
			0.0f, 0x88EE66FF,
			kFillModeSolid
		);
	}
}

void Green::DrawTornado(const Camera& camera)const {
	const Vector2 screen = camera.WorldToScreen(
		GetWindPosition(kTornadoSpeed, windAngle_)
	);

	GameSprites::tornado.Draw(
		{ screen.x, screen.y - 36.0f },
		{ 168.0f, 144.0f },
		0.0f,
		timer_.GetElapsed() / 8
	);
}

namespace {
	void DrawGroundAttack(const GameSprites::Sprite& animation, const GameSprites::Sprite& finish,
		Vector2 ground, Vector2 size, bool isWarning, int elapsedFrames, int warningFrames) {
		constexpr int kWarningPoses = 4;
		constexpr int kEmergeFrames = 4;
		constexpr float kGroundAnchorOffset = (46.0f - 32.0f) / 64.0f;
		const Vector2 center{ ground.x, ground.y - size.y * kGroundAnchorOffset };
		if (isWarning) {
			const int frame = (std::min)(elapsedFrames * kWarningPoses / warningFrames, kWarningPoses - 1);
			animation.Draw(center, size, 0.0f, frame);
		} else if (elapsedFrames < kEmergeFrames) {
			animation.Draw(center, size, 0.0f, kWarningPoses);
		} else {
			finish.Draw(center, size);
		}
	}
}

void Green::DrawRoot(const Camera& camera) const {
	DrawGroundAttack(GameSprites::bambooSpike, GameSprites::bambooSpikeFinish,
		camera.WorldToScreen(rootPosition_), { 98.0f, 184.0f },
		state_ == State::RootWarning, timer_.GetElapsed(), kRootWarningFrames);
}

void Green::DrawVine(const Camera& camera) const {
	DrawGroundAttack(GameSprites::bindingRoots, GameSprites::bindingRootsFinish,
		camera.WorldToScreen(vinePosition_), { 84.0f, 170.0f },
		state_ == State::VineWarning, timer_.GetElapsed(), kVineWarningFrames);
}

bool Green::TryBreakPlant(
	Vector2 attackCenter,
	Vector2 attackHalfSize,
	SoundManager& sound)
{
	// 植物ギミックが発生していない場合
	if (!isPlantActive_)
	{
		return false;
	}

	for (int i = 0; i < kPlantCount; i++)
	{
		// 破壊済みの植物は無視
		if (plantHp_[i] <= 0)
		{
			continue;
		}

		// 植物と攻撃の当たり判定
		if (collision::IntersectsBoxEllipse(
			attackCenter,
			attackHalfSize,
			PlantPositions_[i],
			{ kPlantRadius, kPlantRadius }))
		{
			plantHp_[i]--;

			// 植物の破壊音
			if (plantHp_[i] <= 0)
			{
				sound.PlaySE(SE_OBJECT_BREAK);
			}
			// 植物への命中音
			else
			{
				sound.PlaySE(SE_BOSS_DAMAGE);
			}

			// 全ての植物が破壊されたか確認
			bool isAllBroken = true;

			for (int j = 0; j < kPlantCount; j++)
			{
				if (plantHp_[j] > 0)
				{
					isAllBroken = false;
					break;
				}
			}

			if (isAllBroken)
			{
				BreakPlants();
			}

			return true;
		}
	}

	return false;
}


void Green::BreakPlants()
{
	// 植物ギミック終了
	isPlantActive_ = false;

	// ブレイク状態へ移行
	state_ = State::Stunned;

	timer_.Start(kStunnedTime);

	// 共通弾を消す
	ClearBullets();

	// 残っている風の刃を消す
	for (int i = 0; i < kMaxWindBladeMarks; i++)
	{
		windBladeMarks_[i].life.Reset();
	}
}

bool Green::IsPlantActive() const
{
	return isPlantActive_;
}

bool Green::IsStunned() const
{
	return state_ == State::Stunned;
}

void Green::DrawBody(Vector2 screen, int drawRadius) const
{
	const float diameter = drawRadius * 2.0f;

	GameSprites::greenBoss[animationFrame_].Draw(
		screen,
		{ diameter, diameter }
	);
}

void Green::UpdateAnimation()
{
	animationTimer_++;

	if (animationTimer_ >= kAnimationInterval)
	{
		animationTimer_ = 0;

		animationFrame_ =
			(animationFrame_ + 1) % kAnimationFrameCount;
	}
}

bool Green::IsDashing() const
{
	return state_ == State::Dash;
}