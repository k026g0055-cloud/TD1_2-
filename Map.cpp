#include "Map.h"
#include "Camera.h"
#include "GameSprites.h"
#include <Novice.h>

namespace {
	struct Entrance {
		Vector2 topLeft;
		Vector2 triggerMin;
		Vector2 triggerMax;
	};

	// 建物の左上は PlayMap.png、進入範囲は各建物画像内の座標。
	constexpr Entrance kPinkEntrance{
		{ 984.0f, 22.0f }, { 10.0f, 61.0f }, { 65.0f, 140.0f }
	};
	constexpr Entrance kBlueEntrance{
		{ 998.0f, 467.0f }, { 10.0f, 61.0f }, { 65.0f, 140.0f }
	};
	constexpr Entrance kGreenEntrance{
		{ 93.0f, 462.0f }, { 65.0f, 67.0f }, { 126.0f, 146.0f }
	};

	Vector2 PlayMapToWorld(Vector2 imagePosition) {
		const float scaleX = static_cast<float>(Map::GetWidth()) /
			static_cast<float>(GameSprites::playMap.frameWidth);
		const float scaleY = static_cast<float>(Map::GetHeight()) /
			static_cast<float>(GameSprites::playMap.frameHeight);
		return { imagePosition.x * scaleX, imagePosition.y * scaleY };
	}

	void DrawEntrance(const Camera& camera, const GameSprites::Sprite& sprite, const Entrance& entrance) {
		const Vector2 size{
			static_cast<float>(sprite.frameWidth),
			static_cast<float>(sprite.frameHeight)
		};
		const Vector2 topLeft = entrance.topLeft;
		const Vector2 center{ topLeft.x + size.x * 0.5f, topLeft.y + size.y * 0.5f };
		sprite.Draw(camera.WorldToScreen(PlayMapToWorld(center)), PlayMapToWorld(size));
	}

	void DrawBossBackground(const Camera& camera, int texture) {
		const Vector2 screen = camera.WorldToScreen({ 0.0f, 0.0f });
		Novice::DrawSprite(
			static_cast<int>(screen.x), static_cast<int>(screen.y), texture,
			static_cast<float>(Map::GetBossWidth()) / 1280.0f,
			static_cast<float>(Map::GetBossHeight()) / 720.0f, 0.0f, WHITE
		);
	}

	bool IsAtEntrance(Vector2 position, const Entrance& entrance) {
		const Vector2 topLeft = entrance.topLeft;
		const Vector2 min = PlayMapToWorld({ topLeft.x + entrance.triggerMin.x, topLeft.y + entrance.triggerMin.y });
		const Vector2 max = PlayMapToWorld({ topLeft.x + entrance.triggerMax.x, topLeft.y + entrance.triggerMax.y });
		return min.x <= position.x && position.x <= max.x &&
			   min.y <= position.y && position.y <= max.y;
	}
}

void Map::Initialize()
{
	pinkMapTexture_ = Novice::LoadTexture("./Resources/Images/PinkMap.png");
	blueMapTexture_ = Novice::LoadTexture("./Resources/Images/BlueMap.png");
	greenMapTexture_ = Novice::LoadTexture("./Resources/Images/GreenMap.png");

	for (int y = 0; y < kMapHeight; y++)
	{
		for (int x = 0; x < kMapWidth; x++)
		{
			if (x == 0 || x == kMapWidth - 1 ||
				y == 0 || y == kMapHeight - 1)
			{
				tiles_[y][x] = TILE_WALL;
			}
			else
			{
				tiles_[y][x] = TILE_FLOOR;
			}
		}
	}
}

void Map::DrawPlay(
	const Camera& camera, bool pinkDefeated, bool blueDefeated, bool greenDefeated
) const {
	const Vector2 size = {
		static_cast<float>(GetWidth()), static_cast<float>(GetHeight())
	};
	const Vector2 center = { size.x * 0.5f, size.y * 0.5f };
	GameSprites::playMap.Draw(camera.WorldToScreen(center), size);

	DrawEntrance(
		camera, pinkDefeated ? GameSprites::pinkEntranceCleared : GameSprites::pinkEntrance,
		kPinkEntrance
	);
	DrawEntrance(
		camera, blueDefeated ? GameSprites::blueEntranceCleared : GameSprites::blueEntrance,
		kBlueEntrance
	);
	DrawEntrance(
		camera, greenDefeated ? GameSprites::greenEntranceCleared : GameSprites::greenEntrance,
		kGreenEntrance
	);
}

bool Map::IsAtPinkEntrance(Vector2 position) const {
	return IsAtEntrance(position, kPinkEntrance);
}

bool Map::IsAtBlueEntrance(Vector2 position) const {
	return IsAtEntrance(position, kBlueEntrance);
}

bool Map::IsAtGreenEntrance(Vector2 position) const {
	return IsAtEntrance(position, kGreenEntrance);
}

void Map::Draw(const Camera& camera) const
{
	for (int y = 0; y < kMapHeight; y++)
	{
		for (int x = 0; x < kMapWidth; x++)
		{
			Vector2 worldPos = {
				static_cast<float>(x * kTileSize),
				static_cast<float>(y * kTileSize)
			};

			Vector2 screenPos =
				camera.WorldToScreen(worldPos);

			// 画面外のマップチップは描画しない
			if (screenPos.x < -kTileSize ||
				screenPos.x >= 1280 ||
				screenPos.y < -kTileSize ||
				screenPos.y >= 720)
			{
				continue;
			}

			int texture = floorTexture_;

			if (tiles_[y][x] == TILE_WALL)
			{
				texture = wallTexture_;
			}

			Novice::DrawSprite(
				static_cast<int>(screenPos.x),
				static_cast<int>(screenPos.y),
				texture,
				1.0f,
				1.0f,
				0.0f,
				WHITE
			);
		}
	}
}
void Map::DrawBoss(const Camera& camera) const
{
	for (int y = 0; y < kBossMapHeight; y++)
	{
		for (int x = 0; x < kBossMapWidth; x++)
		{
			Vector2 worldPos = {
				static_cast<float>(x * kTileSize),
				static_cast<float>(y * kTileSize)
			};

			Vector2 screenPos =
				camera.WorldToScreen(worldPos);

			// 画面外のマップチップは描画しない
			if (screenPos.x < -kTileSize ||
				screenPos.x >= 1280 ||
				screenPos.y < -kTileSize ||
				screenPos.y >= 720)
			{
				continue;
			}

			int texture = floorTexture_;

			if (tiles_[y][x] == TILE_WALL)
			{
				texture = wallTexture_;
			}

			Novice::DrawSprite(
				static_cast<int>(screenPos.x),
				static_cast<int>(screenPos.y),
				texture,
				1.0f,
				1.0f,
				0.0f,
				WHITE
			);
		}
	}
}


void Map::DrawPinkBoss(const Camera& camera) const {
	DrawBossBackground(camera, pinkMapTexture_);
}

void Map::DrawBlueBoss(const Camera& camera) const {
	DrawBossBackground(camera, blueMapTexture_);
}

void Map::DrawGreenBoss(const Camera& camera) const {
	DrawBossBackground(camera, greenMapTexture_);
}
bool Map::IsWall(int x, int y) const
{
	// マップ外は壁として扱う
	if (x < 0 || x >= kMapWidth ||
		y < 0 || y >= kMapHeight)
	{
		return true;
	}

	return tiles_[y][x] == TILE_WALL;
}

bool Map::IsWallAt(float worldX, float worldY) const
{
	// マップ外は壁として扱う
	if (worldX < 0.0f || worldY < 0.0f)
	{
		return true;
	}

	int tileX = static_cast<int>(worldX) / kTileSize;
	int tileY = static_cast<int>(worldY) / kTileSize;

	return IsWall(tileX, tileY);
}

Vector2 Map::GetPlaySpawnPosition() {
	// PlayMap.png の中央を横切る道の上。
	return PlayMapToWorld({ 640.0f, 352.0f });
}

int Map::GetWidth()
{
	return kMapWidth * kTileSize;
}

int Map::GetHeight()
{
	return kMapHeight * kTileSize;
}

void Map::Debug(const Camera& camera) const
{
	for (int y = 0; y < kMapHeight; y++)
	{
		for (int x = 0; x < kMapWidth; x++)
		{
			Vector2 worldPos = {
				static_cast<float>(x * kTileSize),
				static_cast<float>(y * kTileSize)
			};

			Vector2 screenPos = camera.WorldToScreen(worldPos);

			// 画面外は描画しない
			if (screenPos.x < -kTileSize ||
				screenPos.x >= 1280 ||
				screenPos.y < -kTileSize ||
				screenPos.y >= 720)
			{
				continue;
			}

			// 交互に色を変える
			unsigned int color;

			if ((x + y) % 2 == 0)
			{
				color = 0x555555FF;
			}
			else
			{
				color = 0x888888FF;
			}

			Novice::DrawBox(
				static_cast<int>(screenPos.x),
				static_cast<int>(screenPos.y),
				kTileSize,
				kTileSize,
				0.0f,
				color,
				kFillModeSolid
			);
		}
	}
}

int Map::GetBossHeight()
{
	return kBossMapHeight * kTileSize;
}
int Map::GetBossWidth()
{
	return kBossMapWidth * kTileSize;
}



void Map::DebugBoss(const Camera& camera) const
{
	for (int y = 0; y < kBossMapHeight; y++)
	{
		for (int x = 0; x < kBossMapWidth; x++)
		{
			Vector2 worldPos = {
				static_cast<float>(x * kTileSize),
				static_cast<float>(y * kTileSize)
			};

			Vector2 screenPos = camera.WorldToScreen(worldPos);

			// 画面外は描画しない
			if (screenPos.x < -kTileSize ||
				screenPos.x >= 1280 ||
				screenPos.y < -kTileSize ||
				screenPos.y >= 720)
			{
				continue;
			}

			// 交互に色を変える
			unsigned int color;

			if ((x + y) % 2 == 0)
			{
				color = 0x555555FF;
			}
			else
			{
				color = 0x888888FF;
			}

			Novice::DrawBox(
				static_cast<int>(screenPos.x),
				static_cast<int>(screenPos.y),
				kTileSize,
				kTileSize,
				0.0f,
				color,
				kFillModeSolid
			);
		}
	}
}