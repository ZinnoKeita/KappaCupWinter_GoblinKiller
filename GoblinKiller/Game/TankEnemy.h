#pragma once
#include "MeleeEnemy.h"

class TankEnemy:public MeleeEnemy
{
public:
	void InitStatus()override;
};

