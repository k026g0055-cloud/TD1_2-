#pragma once

#include "Camera.h"
#include "GameTimer.h"
#include "SoundManager.h"

class InputManager;
class Map;
class Player;
class QTESystem;

class Tutorial {
public:
	void Initialize(Player& player, QTESystem& qte);
	bool Update(
	const InputManager& input,
	const Map& map,
	Player& player,
	QTESystem& qte,
	SoundManager& sound
	);
	void Draw(const Player& player, const QTESystem& qte) const;

private:
	Camera camera_;
	GameTimer qteResultTimer_;
	bool hasHitPracticeDummy_ = false;
	bool isComplete_ = false;
	bool returnToTitleSelected_ = true;
};
