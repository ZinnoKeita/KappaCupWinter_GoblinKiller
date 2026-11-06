#include "stdafx.h"
#include "TankEnemy.h"

void TankEnemy::InitStatus() {
	MeleeEnemy::InitStatus();
	m_maxHp = 400;
	m_speed = 100;
	WINDUPTIMER = 1.0f;
	RECOVERYTIMER = 1.2f;
	m_attackDamage = 30;
}
