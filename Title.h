#pragma once
#include "InputManager.h"
#include "QTESystem.h"

enum Select
{
	SELECT_TUTORIAL,
	SELECT_START,
	SELECT_EXIT,
};

enum TitleState
{
	MAIN_MENU,
	MODE_SELECT
};

class Title
{
public:
	void Initialize();
	void Update(const InputManager& input);
	void Draw()const;
	QTEMode GetMode() const;

	bool isTutorial()const;
	bool isStart()const;
	bool isExit()const;

private:
	int selectMenu_;
	bool isTutorial_;
	bool isStart_;
	bool isExit_;

	TitleState state_ = MAIN_MENU;
	QTEMode selectedMode_ = QTE_BEGINNER;

	void UpdateMainMenu(const InputManager& input);
	void UpdateModeSelect(const InputManager& input);

	void DrawMainMenu() const;
	void DrawModeSelect() const;

};

