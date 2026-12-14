#include "stdafx.h"
#include "StaffChargeEffect.h"

namespace {
	//四角い板のモデル（スケール1で一辺100。光の筋だけ縦400）
	const char* CORE_PATH = "Assets/effect/BossSkill/Charge/orb_core.tkm";
	const char* GLOW_PATH = "Assets/effect/BossSkill/Charge/glow_orb.tkm";
	const char* RING_PATH = "Assets/effect/BossSkill/Charge/ring_thin.tkm";
	const char* MOTE_PATH = "Assets/effect/BossSkill/Charge/mote.tkm";
	const char* STREAK_PATH = "Assets/effect/BossSkill/Charge/streak.tkm";

	const float FADE_IN_TIME = 0.2f;   //出始めにふわっと出す時間

	const float CORE_MAX_SCALE = 1.2f; //集め終わったときの中心の玉の大きさ
	const float CORE_BRIGHTNESS = 2.5f;//中心の玉の明るさ（色に掛ける）
	const float GLOW_MIN_SCALE = 1.0f; //まわりの光の大きさ（最初）
	const float GLOW_MAX_SCALE = 3.5f; //まわりの光の大きさ（集め終わったとき）
	const float GLOW_ALPHA = 0.6f;
	const float GLOW_PULSE_SPEED = 12.0f;//まわりの光が脈打つ速さ
	const float GLOW_PULSE_SIZE = 0.1f;  //脈打つ大きさ（割合）

	const float RING_TIME = 0.5f;      //輪が外から中心まで縮む時間
	const float RING_START_SCALE = 4.0f;//輪の最初の大きさ
	const float RING_END_SCALE = 0.3f;  //輪の最後の大きさ

	const float GATHER_RADIUS = 350.0f;//光の粒が飛んでくる距離
	const float MOTE_SCALE = 0.35f;    //光の粒の大きさ
	const float MOTE_MIN_SPEED = 1.2f; //光の粒の速さ（1秒で何回中心に着くか）
	const float MOTE_MAX_SPEED = 2.2f;
	const float STREAK_SCALE = 0.25f;  //光の筋の大きさ（縦400×0.25で長さ100）
	const float STREAK_HALF_LENGTH = 200.0f * STREAK_SCALE;//光の筋の長さの半分
	const float STREAK_MIN_SPEED = 1.8f;
	const float STREAK_MAX_SPEED = 3.0f;
	const float PARTICLE_BRIGHTNESS = 2.0f;//粒と筋の明るさ（色に掛ける）
}

void StaffChargeEffect::Init() {
	m_core.Init(CORE_PATH);
	m_glow.Init(GLOW_PATH);
	m_ring.Init(RING_PATH);
	for (int i = 0;i < MOTE_NUM;i++) {
		m_motes[i].Init(MOTE_PATH);
	}
	for (int i = 0;i < STREAK_NUM;i++) {
		m_streaks[i].Init(STREAK_PATH);
	}
}

float StaffChargeEffect::RandomRange(float min, float max) const {
	return min + (max - min) * (rand() % 1000) / 1000.0f;
}

void StaffChargeEffect::ResetParticle(Particle& particle, bool randomStart) {
	//ランダムな方向（立方体の中の点を選んで、長さを1にする）
	Vector3 dir;
	do {
		dir.Set(RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f));
	} while (dir.Length() < 0.1f);
	dir.Normalize();
	particle.dir = dir;
	//最初だけ、途中から始めて、全部の粒が同時に飛んでこないようにする
	particle.rate = randomStart ? RandomRange(0.0f, 1.0f) : 0.0f;
}

void StaffChargeEffect::Start(const Vector3& color, float chargeTime) {
	m_color = color;
	m_chargeTime = chargeTime;
	m_timer = 0.0f;
	m_isActive = true;
	for (auto& particle : m_moteParticles) {
		ResetParticle(particle, true);
		particle.speed = RandomRange(MOTE_MIN_SPEED, MOTE_MAX_SPEED);
	}
	for (auto& particle : m_streakParticles) {
		ResetParticle(particle, true);
		particle.speed = RandomRange(STREAK_MIN_SPEED, STREAK_MAX_SPEED);
	}
}

Quaternion StaffChargeEffect::CalcBillboardRotation() const {
	//カメラの回転と同じにすると、板がいつもカメラの方を向く
	Quaternion rot;
	rot.SetRotation(g_camera3D->GetCameraRotation());
	return rot;
}

Quaternion StaffChargeEffect::CalcStreakRotation(const Vector3& dir) const {
	//縦（Y）を飛んでくる向きに、表（Z）をできるだけカメラに向ける
	Vector3 toCamera = g_camera3D->GetForward() * -1.0f;
	Vector3 right = Cross(dir, toCamera);
	if (right.Length() < 0.001f) {
		return CalcBillboardRotation();//真正面から飛んでくるときは普通にカメラを向ける
	}
	right.Normalize();
	Vector3 forward = Cross(right, dir);
	forward.Normalize();

	Matrix mat = Matrix::Identity;
	mat.m[0][0] = right.x;   mat.m[0][1] = right.y;   mat.m[0][2] = right.z;
	mat.m[1][0] = dir.x;     mat.m[1][1] = dir.y;     mat.m[1][2] = dir.z;
	mat.m[2][0] = forward.x; mat.m[2][1] = forward.y; mat.m[2][2] = forward.z;
	Quaternion rot;
	rot.SetRotation(mat);
	return rot;
}

void StaffChargeEffect::Update(const Vector3& tipPos) {
	if (!m_isActive) {
		return;
	}
	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	//集めた量（0→1）と出始めのフェード
	float progress = m_timer / m_chargeTime;
	if (progress > 1.0f) {
		progress = 1.0f;
	}
	float fade = m_timer / FADE_IN_TIME;
	if (fade > 1.0f) {
		fade = 1.0f;
	}

	Quaternion billboard = CalcBillboardRotation();

	//中心の玉：集めるほど大きくなる
	m_core.SetPosition(tipPos);
	m_core.SetRotation(billboard);
	m_core.SetScale(CORE_MAX_SCALE * progress);
	m_core.SetColor(m_color * CORE_BRIGHTNESS, fade);
	m_core.Update();

	//まわりの光：集めるほど大きくなって、脈打つ
	float pulse = 1.0f + sinf(m_timer * GLOW_PULSE_SPEED) * GLOW_PULSE_SIZE;
	float glowScale = (GLOW_MIN_SCALE + (GLOW_MAX_SCALE - GLOW_MIN_SCALE) * progress) * pulse;
	m_glow.SetPosition(tipPos);
	m_glow.SetRotation(billboard);
	m_glow.SetScale(glowScale);
	m_glow.SetColor(m_color, GLOW_ALPHA * fade);
	m_glow.Update();

	//輪：外から中心に縮むのをくり返す（中心に近づくほど濃く）
	float ringRate = fmodf(m_timer, RING_TIME) / RING_TIME;
	m_ring.SetPosition(tipPos);
	m_ring.SetRotation(billboard);
	m_ring.SetScale(RING_START_SCALE + (RING_END_SCALE - RING_START_SCALE) * ringRate);
	m_ring.SetColor(m_color, ringRate * fade);
	m_ring.Update();

	//光の粒：まわりから中心に飛んできて、着いたらまた外から
	for (int i = 0;i < MOTE_NUM;i++) {
		Particle& particle = m_moteParticles[i];
		particle.rate += particle.speed * dt;
		if (particle.rate >= 1.0f) {
			ResetParticle(particle, false);
		}
		float distance = GATHER_RADIUS * (1.0f - particle.rate);
		float alpha = particle.rate * 3.0f;//出てすぐは薄く
		if (alpha > 1.0f) {
			alpha = 1.0f;
		}
		m_motes[i].SetPosition(tipPos + particle.dir * distance);
		m_motes[i].SetRotation(billboard);
		m_motes[i].SetScale(MOTE_SCALE * (1.0f - particle.rate * 0.5f));
		m_motes[i].SetColor(m_color * PARTICLE_BRIGHTNESS, alpha * fade);
		m_motes[i].Update();
	}

	//光の筋：粒と同じように飛んでくる。飛んでくる向きに細長くする
	for (int i = 0;i < STREAK_NUM;i++) {
		Particle& particle = m_streakParticles[i];
		particle.rate += particle.speed * dt;
		if (particle.rate >= 1.0f) {
			ResetParticle(particle, false);
		}
		//筋の先が中心に着くように、筋の長さの半分だけ外に出す
		float distance = GATHER_RADIUS * (1.0f - particle.rate) + STREAK_HALF_LENGTH;
		float alpha = particle.rate * 3.0f;
		if (alpha > 1.0f) {
			alpha = 1.0f;
		}
		m_streaks[i].SetPosition(tipPos + particle.dir * distance);
		m_streaks[i].SetRotation(CalcStreakRotation(particle.dir));
		m_streaks[i].SetScale(STREAK_SCALE);
		m_streaks[i].SetColor(m_color * PARTICLE_BRIGHTNESS, alpha * fade);
		m_streaks[i].Update();
	}
}

void StaffChargeEffect::Render(RenderContext& rc) {
	if (!m_isActive) {
		return;
	}
	m_glow.Draw(rc);
	m_ring.Draw(rc);
	for (auto& mote : m_motes) {
		mote.Draw(rc);
	}
	for (auto& streak : m_streaks) {
		streak.Draw(rc);
	}
	m_core.Draw(rc);
}
