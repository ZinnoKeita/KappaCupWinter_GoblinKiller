#pragma once
#include "MeleeEnemy.h"

class TankEnemy:public MeleeEnemy
{
protected:
	void InitStatus()override;
};

