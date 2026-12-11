#include "stdafx.h"
#include "RangedEnemy.h"
#include "ArrowManager.h"
#include "Player.h"

namespace {
	const float ARROW_START_MARGIN = 20.0f;
}

bool RangedEnemy::Start() {
	Enemy::Start();
	m_arrowManager = FindGO<ArrowManager>("arrowManager");
	return true;
}


void RangedEnemy::InitStatus() {
	m_maxHp = 60;
	m_damageRate = 1.0f;

	m_speed = 180.0f;
	m_attackRange = 1000.0f;

	m_AimTime = 0.8f;
	m_recoveryTime = 1.2f;
	m_arrowHeight = 130.0f;//弓を構える胸のあたり

	//モデル（高さ約162）に合わせた当たり判定
	m_boxHalfSize = Vector3(45.0f, 81.0f, 45.0f);
	m_boxCenterHeight = 81.0f;

	m_colliderRadius = 40.0f;
	m_colliderHeight = 82.0f;

	m_modelPath = "Assets/modelData/minion/goblin_archer.tkm";

	m_animPaths[enAnimClip_Idle] = "Assets/modelData/minion/goblin_archer_idle.tka";
	m_animPaths[enAnimClip_Walk] = "Assets/modelData/minion/goblin_archer_walk.tka";
	m_animPaths[enAnimClip_Attack] = "Assets/modelData/minion/goblin_archer_shoot.tka";
	m_animPaths[enAnimClip_Death] = "Assets/modelData/minion/goblin_archer_death.tka";


}

void RangedEnemy::OnSpawn() {
	m_timer = 0.0f;
	m_enemyState = enState_Approach;
}

void RangedEnemy::UpdateAI() {
	if (m_player == nullptr) {
		return;
	}
	if (m_arrowManager == nullptr) {
		return;
	}
	
	if (m_player->IsDown()) {
		PlayAnim(enAnimClip_Idle);
		return;
	}
	switch (m_enemyState)
	{
	case enState_Approach:
		Approach();
		break;
	case enState_Aim:
		MoveWithCollision(Vector3::Zero);
		Aim();
		break;
	case enState_Shoot:
		MoveWithCollision(Vector3::Zero);
		Shoot();
		break;
	case enState_Recovery:
		MoveWithCollision(Vector3::Zero);
		Recovery();
		break;
	default:
		break;
	}
	return;
}

void RangedEnemy::Approach() {

	PlayAnim(enAnimClip_Walk);
	//float dt = g_gameTime->GetFrameDeltaTime();

	Vector3 ToPlayer = m_player->GetPosition() - m_position;
	ToPlayer.y = 0.0f;
	float distans = ToPlayer.Length();
	if (distans < 0.001f) {
		return;
	}
	Vector3 dir = ToPlayer;
	dir.Normalize();

	m_rotation.SetRotationY(atan2f(dir.x, dir.z));
	if (distans < m_attackRange) {
		m_timer = 0.0f;
		m_enemyState = enState_Aim;
		return;
	}
	//m_position += dir * (dt * m_speed);キャラコンに変更
	MoveWithCollision(dir * m_speed);
}

void RangedEnemy::Aim() {
	PlayAnim(enAnimClip_Attack);
	float dt = g_gameTime->GetFrameDeltaTime();

	m_timer += dt;
	if (m_timer >= m_AimTime) {
		m_enemyState = enState_Shoot;
		m_timer = 0.0f;
	}
}

void RangedEnemy::Shoot() {
	
	Vector3 start = m_position;
	start.y += m_arrowHeight;

	Vector3 target = m_player->GetPosition();
	target.y += 100.0f;

	Vector3 dir = target - start;
	dir.Normalize();

	start += dir * (m_colliderRadius + ARROW_START_MARGIN);

	m_arrowManager->Fire(start, dir);

	m_enemyState = enState_Recovery;

}

void RangedEnemy::Recovery() {
	float dt = g_gameTime->GetFrameDeltaTime();


	m_timer += dt;
	if (m_timer >= m_recoveryTime) {
		m_enemyState = enState_Approach;
	}
}