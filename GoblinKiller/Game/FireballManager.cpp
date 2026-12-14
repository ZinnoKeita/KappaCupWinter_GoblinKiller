#include "stdafx.h"
#include "FireballManager.h"
#include "Player.h"

namespace {
	const float FIREBALL_SPEED = 3500.0f;
	const float FIREBALL_LIFETIME = 3.0f;
	const int FIREBALL_DAMAGE = 20;
	const float FIREBALL_RADIUS = 80.0f;
	const float FIREBALL_SCALE = 0.6f;//fireball_coreはスケール1で半径約130なので、0.6で当たり判定の80くらい

	const Vector3 CORE_COLOR = { 4.0f, 2.0f, 0.6f };  //芯の色（明るいオレンジ）
	const Vector3 SHELL_COLOR = { 3.0f, 0.8f, 0.15f };//外側の炎の色（赤っぽいオレンジ）
	const float SHELL_ALPHA = 0.8f;
	const float FLAME_SCROLL_SPEED = 1.5f;            //炎の模様を流す速さ
	const float SHELL_SPIN_SPEED = 6.0f;              //外側の炎を回す速さ

	const float FLY_SE_VOLUME = 0.6f;//飛んでいる音の大きさ（何発も同時に鳴るので少し小さめ）
}

bool FireballManager::Start() {
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		m_coreModels[i].Init("Assets/effect/BossSkill/Fireball/fireball_core.tkm");
		m_coreModels[i].SetScale(FIREBALL_SCALE);
		m_coreModels[i].SetColor(CORE_COLOR, 1.0f);
		m_shellModels[i].Init("Assets/effect/BossSkill/Fireball/fireball_shell.tkm");
		m_shellModels[i].SetScale(FIREBALL_SCALE);
		m_shellModels[i].SetColor(SHELL_COLOR, SHELL_ALPHA);
		m_fireballs[i].active = false;
	}

	m_player = FindGO<Player>("player");
	return true;
}

void FireballManager::Fire(const Vector3& start, const Vector3& dir) {
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		if (m_fireballs[i].active) {
			continue;
		}
		m_fireballs[i].active = true;
		m_fireballs[i].pos = start;
		m_fireballs[i].LifeTime = FIREBALL_LIFETIME;
		m_fireballs[i].dir = dir;
		m_fireballs[i].dir.Normalize();

		UpdateModel(i);
		m_flySE[i].Play(enSE_FireballLoop, SoundManager::CalcDistanceRate(start) * FLY_SE_VOLUME);
		return;
	}

}

void FireballManager::UpdateModel(int no) {
	m_coreModels[no].SetPosition(m_fireballs[no].pos);
	m_coreModels[no].SetUVOffset(0.0f, m_effectTime * FLAME_SCROLL_SPEED);
	m_coreModels[no].Update();

	//外側の炎は進む向きを軸にくるくる回す
	Quaternion rot;
	rot.SetRotation(Vector3::AxisZ, m_fireballs[no].dir);
	Quaternion spin;
	spin.SetRotationZ(m_effectTime * SHELL_SPIN_SPEED);
	rot.Multiply(spin, rot);
	m_shellModels[no].SetPosition(m_fireballs[no].pos);
	m_shellModels[no].SetRotation(rot);
	m_shellModels[no].SetUVOffset(m_effectTime * FLAME_SCROLL_SPEED, 0.0f);
	m_shellModels[no].Update();
}

void FireballManager::Update() {
	if (m_player == nullptr) {
		return;
	}

	float dt = g_gameTime->GetFrameDeltaTime();
	m_effectTime += dt;
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		if (!m_fireballs[i].active) {
			continue;
		}

		m_fireballs[i].LifeTime -= dt;
		if (m_fireballs[i].LifeTime <= 0.0f) {
			m_fireballs[i].active = false;
			m_flySE[i].Stop();
			continue;
		}

		Vector3 next = m_fireballs[i].pos + m_fireballs[i].dir * (FIREBALL_SPEED * dt);

		Vector3 ToPlayer = m_player->GetPosition() - m_fireballs[i].pos;
		ToPlayer.y = 0.0f;
		if (ToPlayer.Length() <= FIREBALL_RADIUS&&
			m_fireballs[i].pos.y >= m_player->GetPosition().y - FIREBALL_RADIUS &&
			m_fireballs[i].pos.y <= m_player->GetPosition().y + 150 + FIREBALL_RADIUS) {
			m_player->TakeDamage(static_cast<int>(FIREBALL_DAMAGE * m_damageRate + 0.5f));
			Explode(i, m_fireballs[i].pos);
			continue;
		}
		Vector3 hitPos;
		if (PhysicsWorld::GetInstance()->RayTest(m_fireballs[i].pos, next, hitPos)) {
			Explode(i, hitPos);
			continue;
		}


		m_fireballs[i].pos = next;
		UpdateModel(i);
		//飛んでいる音は、カメラに近づくほど大きくする
		m_flySE[i].SetVolume(SoundManager::CalcDistanceRate(next) * FLY_SE_VOLUME);

	}
}

void FireballManager::Explode(int no, const Vector3& pos) {
	m_fireballs[no].active = false;
	m_flySE[no].Stop();
	SoundManager::PlaySEAt(enSE_FireballExplode, pos);
}

void FireballManager::Render(RenderContext& rc) {
	for (int i = 0; i < MAX_FIREBALL; i++)
	{
		if (m_fireballs[i].active) {
			m_coreModels[i].Draw(rc);
			m_shellModels[i].Draw(rc);
		}
	}
	
	
}