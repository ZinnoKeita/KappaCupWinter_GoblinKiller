#include "stdafx.h"
#include "ArrowManager.h"
#include "Player.h"

namespace {
	const float ARROW_SPEED = 900.0f;
	const float ARROW_LIFETIME = 3.0f;
	const int ARROW_DAMAGE = 10;
	//const float ARROW_SCALE = 0.2f;
	const float ARROW_SCALE = 1.0f;//矢のモデル（長さ約63）はそのままの大きさで使う
}

bool ArrowManager::Start() {
	for (int i = 0;i < MAX_ARROW;i++) {
		//m_models[i].Init("Assets/modelData/Bullet.tkm");
		m_models[i].Init("Assets/modelData/minion/goblin_arrow.tkm");
		m_models[i].SetScale(ARROW_SCALE, ARROW_SCALE, ARROW_SCALE);
		m_models[i].SetShadowCasterFlag(false);
		m_arrows[i].active = false;
	}

	m_player = FindGO<Player>("player");

	return true;
}

void ArrowManager::Fire(const Vector3& start, const Vector3& dir) {
	
	
	for (int i = 0;i < MAX_ARROW;i++) {
		if (m_arrows[i].active) {
			continue;
		}
		m_arrows[i].active = true;
		m_arrows[i].pos = start;
		m_arrows[i].LifeTime = ARROW_LIFETIME;
		m_arrows[i].dir = dir;
		m_arrows[i].dir.Normalize();

		//矢のモデルは+Zを向いているので、+Zを飛ぶ方向に向ける回転を作る
		//矢はまっすぐ飛ぶので、向きは撃ったときに1回入れるだけでいい
		Quaternion rot;
		rot.SetRotation(Vector3::AxisZ, m_arrows[i].dir);
		m_models[i].SetRotation(rot);
		//プールのモデルには前に使ったときの位置が残っているので、ここで今の位置に合わせる
		m_models[i].SetPosition(m_arrows[i].pos);
		m_models[i].Update();
		return;
	}
	
}

void ArrowManager::Update() {

	if (m_player == nullptr) {
		return;
	}


	float dt = g_gameTime->GetFrameDeltaTime();
	for (int i = 0;i < MAX_ARROW;i++) {
		if (!m_arrows[i].active) {
			continue;
		}

		m_arrows[i].LifeTime -= dt;
		if (m_arrows[i].LifeTime <= 0) {
			m_arrows[i].active = false;
			continue;
		}
		Vector3 next = m_arrows[i].pos + m_arrows[i].dir * (ARROW_SPEED * dt);
		

		Vector3 ToPlayer = m_player->GetPosition() - m_arrows[i].pos;
		ToPlayer.y = 0.0f;
		if (ToPlayer.Length() <= 40.0f && 
			m_arrows[i].pos.y >= m_player->GetPosition().y && 
			m_arrows[i].pos.y <= m_player->GetPosition().y + 150) 
		{
			m_player->TakeDamage(ARROW_DAMAGE);
			m_arrows[i].active = false;
			continue;
		}
		Vector3 hitPos;

		if (PhysicsWorld::GetInstance()->RayTest(m_arrows[i].pos, next, hitPos)) {
			m_arrows[i].active = false;
			continue;
		}

		m_arrows[i].pos = next;
		m_models[i].SetPosition(m_arrows[i].pos);
		m_models[i].Update();
	}
}

void ArrowManager::Render(RenderContext& rc) {
	for (int i = 0;i < MAX_ARROW;i++) {
		if (m_arrows[i].active) {
			m_models[i].Draw(rc);
		}
	}
}