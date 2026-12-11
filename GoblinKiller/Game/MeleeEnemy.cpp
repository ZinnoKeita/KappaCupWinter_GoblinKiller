#include "stdafx.h"
#include "MeleeEnemy.h"
#include "Player.h"

void MeleeEnemy::InitStatus() {
	m_maxHp = 200;
	m_damageRate = 1.0f;

	//モデル（高さ約145）に合わせた当たり判定
	m_boxHalfSize = Vector3(50.0f, 72.0f, 50.0f);
	m_boxCenterHeight = 72.0f;

	m_modelPath = "Assets/modelData/minion/goblin_melee.tkm";

	m_animPaths[enAnimClip_Idle] = "Assets/modelData/minion/goblin_melee_idle.tka";
	m_animPaths[enAnimClip_Walk] = "Assets/modelData/minion/goblin_melee_walk.tka";
	m_animPaths[enAnimClip_Attack] = "Assets/modelData/minion/goblin_melee_attack.tka";
	m_animPaths[enAnimClip_Death] = "Assets/modelData/minion/goblin_melee_death.tka";


	m_speed = 230.0f;
	m_attackRange = 110.0f;

	m_windupTime = 0.6f;
	m_recoveryTime = 0.8f;

	m_attackDamage = 15;

	m_colliderRadius = 40.0f;
	m_colliderHeight = 64.0f;

	//m_modelPath = "Assets/modelData/Enemy/midoenemy.tkm";

	//m_modelScale = Vector3(1.8f, 1.8f, 1.8f);
	//m_boxCenterHeight *= 1.9f;

}

void MeleeEnemy::OnSpawn() {
	m_enemyState = enState_Chase;
	m_timer = 0.0f;
}

void MeleeEnemy::UpdateAI() {
	if (m_player == nullptr) {
		return;
	}

	
	if (m_player->IsDown()) {
		PlayAnim(enAnimClip_Idle);
		return;
	}
	switch (m_enemyState)
	{
	case enState_Chase:
		Chase();
		break;
	case enState_Windup:
		MoveWithCollision(Vector3::Zero);
		Windup();
		break;
	case enState_Attack:
		MoveWithCollision(Vector3::Zero);
		Attack();
		break;
	case enState_Recovery:
		MoveWithCollision(Vector3::Zero);
		Recovery();
		break;
	default:
		break;
	}
}

void MeleeEnemy::Chase() {
	//float dt = g_gameTime->GetFrameDeltaTime();
	PlayAnim(enAnimClip_Walk);

	Vector3 toPlayer = m_player->GetPosition() - m_position;
	toPlayer.y = 0;
	float distance = toPlayer.Length();
	if (distance < 0.001f) {
		return;
	}

	Vector3 dir = toPlayer;
	dir.Normalize();
	
	m_rotation.SetRotationY(atan2f(dir.x, dir.z));
	if (distance < m_attackRange) {
		m_timer = 0.0f;
		m_enemyState = enState_Windup;
		return;
	}
	//m_position += dir * (m_speed * dt);キャラコンに変更
	MoveWithCollision(dir * m_speed);
	
}

void MeleeEnemy::Windup() {
	PlayAnim(enAnimClip_Attack);
	float dt = g_gameTime->GetFrameDeltaTime();

	m_timer += dt;
	if (m_timer >= m_windupTime) {
		m_enemyState = enState_Attack;
		m_timer = 0.0f;
	}
}

void MeleeEnemy::Attack() {
	Vector3 toPlayer =m_player->GetPosition() - m_position;
	toPlayer.y = 0;
	float distance = toPlayer.Length();
	
	if (distance<=m_attackRange*1.2f) {
		m_player->TakeDamage(m_attackDamage);
	}
	m_enemyState = enState_Recovery;
}

void MeleeEnemy::Recovery() {
	float dt = g_gameTime->GetFrameDeltaTime();
	

	m_timer += dt;
	if (m_timer >= m_recoveryTime) {
		m_enemyState = enState_Chase;
	}
	
}