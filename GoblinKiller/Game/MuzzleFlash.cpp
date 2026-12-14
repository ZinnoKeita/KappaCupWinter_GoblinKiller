#include "stdafx.h"
#include "MuzzleFlash.h"

namespace {
	//光（板のモデルはスケール1で一辺100、十字の板はスケール1で長さ100）
	const float FLASH_TIME = 0.05f;           //光が出ている時間（3フレームくらい）
	const Vector3 FLASH_COLOR = { 3.0f, 1.8f, 0.6f };//光の色（明るいオレンジ）
	const float FRONT_SCALE = 0.18f;          //正面の光の大きさ（直径18）
	const float SIDE_LENGTH = 0.35f;          //横の炎の長さ（35）
	const float SIDE_WIDTH = 0.16f;           //横の炎の太さ（16）
	//武器ごとの光の大きさ（ライフル・ショットガン・スナイパー）
	const float WEAPON_FLASH_SCALE[3] = { 1.0f, 1.5f, 1.7f };
	//武器ごとの煙と火花の数
	const int WEAPON_SMOKE_NUM[3] = { 1, 2, 2 };
	const int WEAPON_SPARK_NUM[3] = { 2, 5, 4 };

	//煙
	const float SMOKE_LIFE = 0.7f;
	const float SMOKE_START_SCALE = 0.08f;
	const float SMOKE_END_SCALE = 0.3f;
	const float SMOKE_SPEED = 40.0f;          //前に流れる速さ
	const float SMOKE_RISE_SPEED = 25.0f;     //上に昇る速さ
	const Vector3 SMOKE_COLOR = { 0.5f, 0.5f, 0.5f };
	const float SMOKE_ALPHA = 0.25f;

	//火花
	const float SPARK_LIFE = 0.15f;
	const float SPARK_SCALE = 0.04f;
	const float SPARK_SPEED = 700.0f;         //前に飛ぶ速さ
	const float SPARK_SPREAD = 250.0f;        //横へのばらつき
	const Vector3 SPARK_COLOR = { 3.0f, 2.0f, 0.8f };

	//-1.0~1.0のランダムな値
	float RandomSigned() {
		return (static_cast<float>(rand()) / RAND_MAX) * 2.0f - 1.0f;
	}
}

void MuzzleFlash::Init() {
	m_front.Init("Assets/effect/MuzzleFlash/muzzle_front.tkm");
	m_side.Init("Assets/effect/MuzzleFlash/muzzle_side.tkm");
	for (int i = 0;i < SMOKE_NUM;i++) {
		m_smokes[i].Init("Assets/effect/MuzzleFlash/muzzle_smoke.tkm");
	}
	for (int i = 0;i < SPARK_NUM;i++) {
		m_sparks[i].Init("Assets/effect/MuzzleFlash/spark.tkm");
	}
}

void MuzzleFlash::Play(const Vector3& muzzlePos, const Vector3& dir, int weaponNo) {
	m_flashTimer = FLASH_TIME;
	m_flashScale = WEAPON_FLASH_SCALE[weaponNo];
	m_flashAngle = RandomSigned() * Math::PI;

	for (int i = 0;i < WEAPON_SMOKE_NUM[weaponNo];i++) {
		SpawnSmoke(muzzlePos, dir);
	}
	for (int i = 0;i < WEAPON_SPARK_NUM[weaponNo];i++) {
		SpawnSpark(muzzlePos, dir);
	}
}

void MuzzleFlash::SpawnSmoke(const Vector3& pos, const Vector3& dir) {
	Particle& p = m_smokeData[m_smokeNo];
	m_smokeNo = (m_smokeNo + 1) % SMOKE_NUM;
	p.isActive = true;
	p.pos = pos;
	p.velocity = dir * SMOKE_SPEED + Vector3(0.0f, SMOKE_RISE_SPEED, 0.0f);
	p.timer = 0.0f;
	p.life = SMOKE_LIFE * (0.8f + 0.2f * RandomSigned());
	p.angle = RandomSigned() * Math::PI;
}

void MuzzleFlash::SpawnSpark(const Vector3& pos, const Vector3& dir) {
	Particle& p = m_sparkData[m_sparkNo];
	m_sparkNo = (m_sparkNo + 1) % SPARK_NUM;
	p.isActive = true;
	p.pos = pos;
	//前に飛びながら、上下左右に少しばらける
	Vector3 spread(RandomSigned(), RandomSigned(), RandomSigned());
	p.velocity = dir * (SPARK_SPEED * (0.6f + 0.4f * RandomSigned())) + spread * SPARK_SPREAD;
	p.timer = 0.0f;
	p.life = SPARK_LIFE * (0.7f + 0.3f * RandomSigned());
	p.angle = 0.0f;
}

void MuzzleFlash::Update(const Vector3& muzzlePos, const Vector3& dir) {
	float dt = g_gameTime->GetFrameDeltaTime();

	//いつもカメラを向く板の向き
	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());

	//光：銃口に付いていき、出ている間にだんだん薄く・少し大きくなる
	if (m_flashTimer > 0.0f) {
		m_flashTimer -= dt;
		float rate = 1.0f - m_flashTimer / FLASH_TIME;//0（出た瞬間）→1（消える）
		if (rate > 1.0f) { rate = 1.0f; }
		float alpha = 1.0f - rate;
		float scale = m_flashScale * (1.0f + 0.4f * rate);

		//正面の光：カメラを向いたまま、毎回違う角度に回す
		Quaternion roll;
		roll.SetRotation(Vector3::AxisZ, m_flashAngle);
		Quaternion frontRot;
		frontRot.Multiply(roll, billboard);
		m_front.SetPosition(muzzlePos);
		m_front.SetRotation(frontRot);
		m_front.SetScale(FRONT_SCALE * scale);
		m_front.SetColor(FLASH_COLOR, alpha);
		m_front.Update();

		//横の炎：十字の板（+Zに伸びている）を、撃った向きに向ける
		Quaternion sideRoll;
		sideRoll.SetRotation(Vector3::AxisZ, m_flashAngle);
		Quaternion toDir;
		toDir.SetRotation(Vector3::AxisZ, dir);
		Quaternion sideRot;
		sideRot.Multiply(sideRoll, toDir);
		m_side.SetPosition(muzzlePos);
		m_side.SetRotation(sideRot);
		m_side.SetScale(SIDE_WIDTH * scale, SIDE_WIDTH * scale, SIDE_LENGTH * scale);
		m_side.SetColor(FLASH_COLOR, alpha);
		m_side.Update();
	}

	//煙：前に流れながら昇って、広がって消える
	for (int i = 0;i < SMOKE_NUM;i++) {
		Particle& p = m_smokeData[i];
		if (!p.isActive) {
			continue;
		}
		p.timer += dt;
		if (p.timer >= p.life) {
			p.isActive = false;
			continue;
		}
		float rate = p.timer / p.life;
		p.pos += p.velocity * dt;
		Quaternion roll;
		roll.SetRotation(Vector3::AxisZ, p.angle + rate);
		Quaternion rot;
		rot.Multiply(roll, billboard);
		m_smokes[i].SetPosition(p.pos);
		m_smokes[i].SetRotation(rot);
		m_smokes[i].SetScale(SMOKE_START_SCALE + (SMOKE_END_SCALE - SMOKE_START_SCALE) * rate);
		m_smokes[i].SetColor(SMOKE_COLOR, SMOKE_ALPHA * (1.0f - rate));
		m_smokes[i].Update();
	}

	//火花：まっすぐ飛んで、すぐ消える
	for (int i = 0;i < SPARK_NUM;i++) {
		Particle& p = m_sparkData[i];
		if (!p.isActive) {
			continue;
		}
		p.timer += dt;
		if (p.timer >= p.life) {
			p.isActive = false;
			continue;
		}
		float rate = p.timer / p.life;
		p.pos += p.velocity * dt;
		m_sparks[i].SetPosition(p.pos);
		m_sparks[i].SetRotation(billboard);
		m_sparks[i].SetScale(SPARK_SCALE * (1.0f - rate * 0.5f));
		m_sparks[i].SetColor(SPARK_COLOR, 1.0f - rate);
		m_sparks[i].Update();
	}
}

void MuzzleFlash::Render(RenderContext& rc) {
	if (m_flashTimer > 0.0f) {
		m_side.Draw(rc);
		m_front.Draw(rc);
	}
	for (int i = 0;i < SMOKE_NUM;i++) {
		if (m_smokeData[i].isActive) {
			m_smokes[i].Draw(rc);
		}
	}
	for (int i = 0;i < SPARK_NUM;i++) {
		if (m_sparkData[i].isActive) {
			m_sparks[i].Draw(rc);
		}
	}
}
