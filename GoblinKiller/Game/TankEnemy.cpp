#include "stdafx.h"
#include "TankEnemy.h"

void TankEnemy::InitStatus() {
	MeleeEnemy::InitStatus();
	m_maxHp = 350;
	m_speed = 100.0f;
	m_windupTime = 1.0f;
	m_recoveryTime = 1.2f;
	m_attackDamage = 30;
	//m_boxHalfSize.Scale(1.5f);
	//m_boxCenterHeight *= 1.5f;
	//m_modelScale = Vector3(1.5f, 1.5f, 1.5f);

	//専用モデル（高さ約215）。モデル自体が大きいのでスケールは1のまま
	m_modelPath = "Assets/modelData/minion/goblin_tank.tkm";

	m_animPaths[enAnimClip_Idle] = "Assets/modelData/minion/goblin_tank_idle.tka";
	m_animPaths[enAnimClip_Walk] = "Assets/modelData/minion/goblin_tank_walk.tka";
	m_animPaths[enAnimClip_Attack] = "Assets/modelData/minion/goblin_tank_attack.tka";
	m_animPaths[enAnimClip_Death] = "Assets/modelData/minion/goblin_tank_death.tka";

	m_modelScale = Vector3::One;
	m_boxHalfSize = Vector3(80.0f, 107.0f, 80.0f);
	m_boxCenterHeight = 107.0f;

	m_colliderRadius = 70.0f;
	m_colliderHeight = 74.0f;

}
