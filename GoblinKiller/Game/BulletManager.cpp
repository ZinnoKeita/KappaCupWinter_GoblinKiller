#include "stdafx.h"
#include "BulletManager.h"

namespace {
	const float BULLET_SPEED = 10000.0f;//弾の速さ（1秒当たり）

	//武器ごとの弾のモデル（ライフル・ショットガン・スナイパー）
	const char* BULLET_MODEL_PATHS[3] = {
		"Assets/modelData/bullet/bullet_assault.tkm",
		"Assets/modelData/bullet/bullet_shotgun.tkm",
		"Assets/modelData/bullet/bullet_sniper.tkm",
	};
	//弾のモデルは本物の大きさ（長さ4cmくらい）で小さすぎて見えないので、大きくする
	const float BULLET_SCALE[3] = { 3.0f, 3.0f, 3.0f };

	//光の筋（十字の板。スケール1で長さ100、根元から+Zに伸びている）
	const float TRACER_LENGTH[3] = { 300.0f, 150.0f, 600.0f };//筋の長さ
	const float TRACER_WIDTH[3] = { 4.0f, 2.5f, 6.0f };      //筋の太さ
	const float TRACER_ALPHA[3] = { 0.8f, 0.4f, 1.0f };      //ショットガンは8発出るので薄くする
	const Vector3 TRACER_COLOR = { 2.5f, 1.6f, 0.6f };       //オレンジ
}

void BulletManager::Init() {
	for (int w = 0;w < WEAPON_NUM;w++) {
		for (int i = 0;i < MAX_BULLET;i++) {
			m_models[w][i].Init(BULLET_MODEL_PATHS[w]);
			m_models[w][i].SetShadowCasterFlag(false);
			m_models[w][i].SetScale(BULLET_SCALE[w], BULLET_SCALE[w], BULLET_SCALE[w]);
		}
	}
	for (int i = 0;i < MAX_BULLET;i++) {
		m_tracers[i].Init("Assets/effect/MuzzleFlash/tracer.tkm");
		m_bullets[i].active = false;
	}
}

void BulletManager::Spawn(const Vector3& start, const Vector3& end, int weaponNo) {
	Vector3 diff = end - start;
	float length = diff.Length();
	if (length < 0.001f) {
		return;
	}

	//空いてる弾を探して使う
	for (int i = 0;i < MAX_BULLET; i++) {
		if (m_bullets[i].active) {
			continue;
		}
		m_bullets[i].active = true;
		m_bullets[i].pos = start;
		m_bullets[i].remain = length;
		m_bullets[i].traveled = 0.0f;
		m_bullets[i].weaponNo = weaponNo;
		m_bullets[i].dir = diff;
		m_bullets[i].dir.Normalize();
		return;
	}
	//全部使用中なら何もしない 見た目が出ないだけでダメージに影響なし
}

void BulletManager::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();
	float move = BULLET_SPEED * dt;//このフレームで進む距離

	for (int i = 0;i < MAX_BULLET;i++) {
		BulletData& bullet = m_bullets[i];
		if (!bullet.active) {
			continue;
		}

		if (move >= bullet.remain) {
			bullet.active = false;
			continue;
		}

		bullet.pos += bullet.dir * move;
		bullet.remain -= move;
		bullet.traveled += move;

		//弾のモデル：長い向き（+Z）を飛ぶ向きに向ける
		Quaternion rot;
		rot.SetRotation(Vector3::AxisZ, bullet.dir);
		ModelRender& model = m_models[bullet.weaponNo][i];
		model.SetPosition(bullet.pos);
		model.SetRotation(rot);
		model.Update();

		//光の筋：弾から後ろに伸ばす（銃口より後ろには伸ばさない）
		int w = bullet.weaponNo;
		float tracerLength = TRACER_LENGTH[w];
		if (tracerLength > bullet.traveled) {
			tracerLength = bullet.traveled;
		}
		Quaternion backRot;
		backRot.SetRotation(Vector3::AxisZ, bullet.dir * -1.0f);
		m_tracers[i].SetPosition(bullet.pos);
		m_tracers[i].SetRotation(backRot);
		m_tracers[i].SetScale(TRACER_WIDTH[w] / 100.0f, TRACER_WIDTH[w] / 100.0f, tracerLength / 100.0f);
		m_tracers[i].SetColor(TRACER_COLOR, TRACER_ALPHA[w]);
		m_tracers[i].Update();
	}
}

void BulletManager::Render(RenderContext& rc) {
	for (int i = 0;i < MAX_BULLET;i++) {
		if (m_bullets[i].active) {
			m_models[m_bullets[i].weaponNo][i].Draw(rc);
			m_tracers[i].Draw(rc);
		}
	}
}
