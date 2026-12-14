#include "stdafx.h"
#include "Enemy.h"
#include "Player.h"

namespace {
	const Vector3 HIDE_POSITION = { 0.0f, -10000.0f, 0.0f };
	const float ENEMY_GRAVITY = 980.0f;
	const float ANIM_INTERPOLATE_TIME = 0.2f;

	const float DEATH_TIME = 2.0f;//デスアニメーション
}

bool Enemy::Start() {
	InitStatus();
	m_charaCon.Init(m_colliderRadius, m_colliderHeight, HIDE_POSITION);
	m_hp = m_maxHp;

	InitModel();

	m_modelRender.SetScale(m_modelScale);
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();

	m_player = FindGO<Player>("player");

	Deactivate();
	return true;

}

void Enemy::InitModel() {
	if (m_animPaths[enAnimClip_Idle] != nullptr) {
		for (int i = 0;i < enAnimClip_Num;i++) {
			m_animClips[i].Load(m_animPaths[i]);
		}

		m_animClips[enAnimClip_Idle].SetLoopFlag(true);
		m_animClips[enAnimClip_Walk].SetLoopFlag(true);
		m_animClips[enAnimClip_Attack].SetLoopFlag(false);
		m_animClips[enAnimClip_Death].SetLoopFlag(false);

		m_modelRender.Init(m_modelPath, m_animClips, enAnimClip_Num);
	}
	else {
		m_modelRender.Init(m_modelPath);
	}
}

void Enemy::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();
	if (m_isDying) {
		m_deathTimer += dt;
		if (m_deathTimer >= DEATH_TIME) {
			Despawn();
		}
		m_modelRender.Update();
		return;
	}

	UpdateAI();

	m_modelRender.SetPosition(m_position);
	m_modelRender.SetRotation(m_rotation);
	m_modelRender.Update();
}

void Enemy::Render(RenderContext& rc) {
	m_modelRender.Draw(rc);
}



bool Enemy::IntersectRay(const Vector3& origin, const Vector3& dir,
	float& dist, float& partRate)const {
	Vector3 center = m_position;
	center.y += m_boxCenterHeight;

	float o[3] = { origin.x,origin.y,origin.z };
	float d[3] = { dir.x,dir.y,dir.z };
	float mn[3] = { center.x - m_boxHalfSize.x,center.y - m_boxHalfSize.y,center.z - m_boxHalfSize.z };
	float mx[3] = { center.x + m_boxHalfSize.x,center.y + m_boxHalfSize.y,center.z + m_boxHalfSize.z };

	float tMin = 0.0f;
	float tMax = 1000000.0f;

	for (int i = 0;i < 3;i++) {
		if (fabsf(d[i]) < 0.0001f) {
			if (o[i]<mn[i] || o[i]>mx[i]) {
				return false;
			}
		}
		else {
			float t1 = (mn[i] - o[i]) / d[i];
			float t2 = (mx[i] - o[i]) / d[i];
			if (t1 > t2) {
				float tmp = t1;
				t1 = t2;
				t2 = tmp;
			}
			if (t1 > tMin) { tMin = t1; }
			if (t2 < tMax) { tMax = t2; }
			if (tMin > tMax) {
				return false;
			}
		}
	}

	dist = tMin;
	partRate = 1.0f;
	return true;

}

void Enemy::Spawn(const Vector3& pos) {
	m_isDying = false;
	m_position = pos;
	m_hp = m_maxHp;

	OnSpawn();
	
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();

	m_charaCon.SetPosition(m_position);
	m_moveSpeed = Vector3::Zero;

	Activate();

}

void Enemy::Despawn() {
	Deactivate();
	m_charaCon.SetPosition(HIDE_POSITION);
}

void Enemy::TakeDamage(int damage, float partRate) {
	if (IsDefeated()) {
		return;
	}
	float rate = m_damageRate * partRate;
	int finalDamage = static_cast<int>(damage * rate + 0.5f);
	if (rate > 0.0f && finalDamage < 1) {
		finalDamage = 1;
	}

	m_hp -= finalDamage;
	if (m_hp < 0) {
		m_hp = 0;
	}

	OnDamaged(finalDamage, partRate);
	if (m_hp <= 0) {
		OnDefeated();
	}
}

void Enemy::MoveWithCollision(const Vector3&moveSpeed) {
	m_moveSpeed.x = moveSpeed.x;
	m_moveSpeed.z = moveSpeed.z;
	
	float dt = g_gameTime->GetFrameDeltaTime();
	
	if (m_charaCon.IsOnGround()) {
		m_moveSpeed.y = 0.0f;
	}
	else
	{
		m_moveSpeed.y -= ENEMY_GRAVITY * dt;
	}
	m_position = m_charaCon.Execute(m_moveSpeed, dt);
}

void Enemy::PlayAnim(EnAnimClip clip) {
	if (m_animPaths[enAnimClip_Idle] == nullptr) {
		return;
	}
	m_modelRender.PlayAnimation(clip, ANIM_INTERPOLATE_TIME);
}

void Enemy::OnDefeated() {
	m_isDying = true;
	m_deathTimer = 0.0f;
	m_modelRender.PlayAnimation(enAnimClip_Death, ANIM_INTERPOLATE_TIME);

	m_charaCon.SetPosition(HIDE_POSITION);
}