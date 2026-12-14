#include "stdafx.h"
#include "BossSkill_Summon.h"
#include "Boss.h"
#include "EnemyManager.h"
#include "ArenaObstacles.h"

namespace {
	const float SUMMON_COOLDOWN = 30.0f;//CDの長さ
	const float CAST_TIME = 1.5f;//詠唱時間
	const float SUMMON_RADIUS = 400.0f;//ボスからの距離
	//出す場所を柱や岩・壁から離す距離（一番太い雑魚敵（タンク）の半径70に、少し余裕を足す）
	const float SUMMON_SAFE_RADIUS = 90.0f;
	const Vector3 STAFF_CHARGE_COLOR = { 1.6f, 0.4f, 2.2f };//杖に集まる光の色（紫）

	//予兆の見た目（床の板はスケール1で一辺100、光の柱はスケール1で半径70・高さ120）
	const float FLOOR_OFFSET_Y = 3.0f;      //床にめり込んでちらつかないよう、少し浮かせる
	const float APPEAR_TIME = 0.3f;         //魔法陣がふわっと出てくる時間
	const float FADE_TIME = 0.4f;           //敵を出した後、魔法陣が消える時間
	const Vector3 CIRCLE_COLOR = { 1.4f, 0.4f, 2.0f };//魔法陣の色（紫）
	const float CIRCLE_SCALE = 2.2f;        //魔法陣の大きさ（直径220）
	const float CIRCLE_SPIN_SPEED = 0.8f;   //魔法陣が回る速さ
	const float RING_SPEED = 1.5f;          //輪が広がる速さ（1秒に何回）
	const float RING_MIN_SCALE = 0.6f;
	const float RING_MAX_SCALE = 2.8f;
	const Vector3 PILLAR_COLOR = { 1.2f, 0.4f, 2.0f };
	const float PILLAR_SCALE_XZ = 1.1f;     //光の柱の太さ
	const float PILLAR_MAX_SCALE_Y = 2.0f;  //光の柱の高さ（詠唱が終わるときに240）
	const float PILLAR_FLOW_SPEED = 1.2f;   //光の柱の模様が上に流れる速さ
	const Vector3 MOTE_COLOR = { 1.8f, 0.8f, 2.4f };
	const float MOTE_SCALE = 0.15f;
	const float MOTE_RISE_HEIGHT = 220.0f;  //光の粒が昇る高さ
	const float MOTE_RADIUS = 70.0f;        //光の粒が出る、魔法陣の真ん中からの距離
	const float MOTE_SPEED = 0.8f;          //光の粒が昇る速さ（1秒に何回）

	float Clamp01(float value) {
		if (value < 0.0f) { return 0.0f; }
		if (value > 1.0f) { return 1.0f; }
		return value;
	}
}

void BossSkill_Summon::OnInit() {
	m_cooldown = SUMMON_COOLDOWN;
	m_enemyManager = FindGO<EnemyManager>("enemyManager");

	for (int i = 0;i < SUMMON_NUM;i++) {
		m_circles[i].Init("Assets/effect/BossSkill/SummonCircle/summon_circle.tkm");
		m_rings[i].Init("Assets/effect/BossSkill/SummonCircle/summon_ring.tkm");
		m_pillars[i].Init("Assets/effect/BossSkill/SummonCircle/summon_pillar.tkm");
		for (int k = 0;k < MOTE_NUM;k++) {
			m_motes[i][k].Init("Assets/effect/BossSkill/SummonCircle/mote.tkm");
		}
	}
}

void BossSkill_Summon::Begin() {
	m_timer = 0.0f;
	m_finished = false;
	m_isCasting = true;
	m_isSwung = false;
	m_fadeTimer = 0.0f;

	//ボスの周りの円の上に、均等な角度で5か所決める
	Vector3 center = m_owner->GetPosition();
	for (int i = 0;i < SUMMON_NUM;i++) {
		float angle = Math::PI2 / SUMMON_NUM * i;
		m_summonPos[i] = center;
		m_summonPos[i].x += sinf(angle) * SUMMON_RADIUS;
		m_summonPos[i].z += cosf(angle) * SUMMON_RADIUS;
		//柱や岩の中、壁の外に出ないように、重ならない場所まで押し出す（魔法陣もこの場所に出る）
		ArenaObstacles::ClampInsideArena(m_summonPos[i], SUMMON_SAFE_RADIUS);
		ArenaObstacles::PushOut(m_summonPos[i], SUMMON_SAFE_RADIUS);
	}
	//最初のフレームから正しい場所に出るように、すぐ見た目を合わせる
	UpdateEffect();

	m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, CAST_TIME);
}

void BossSkill_Summon::Update() {
	if (m_finished) {
		return;
	}
	m_timer += g_gameTime->GetFrameDeltaTime();
	//出す少し前に杖を振り下ろし始めて、振り下ろしきったところで出す
	if (!m_isSwung && m_timer >= CAST_TIME - Boss::CAST_SWING_TIME) {
		m_owner->RestartBossAnim(Boss::enBossAnim_Cast);
		m_isSwung = true;
	}
	if (m_timer < CAST_TIME) {
		return;//詠唱中
	}

	//詠唱が終わったら、1体ずつ種類をランダムに決めて出す
	if (m_enemyManager != nullptr) {
		for (int i = 0;i < SUMMON_NUM;i++) {
			EnemyManager::EnEnemyType type =
				static_cast<EnemyManager::EnEnemyType>(rand() % EnemyManager::en_EnemyNum);
			m_enemyManager->SpawnWithFallback(type, m_summonPos[i]);
		}
	}
	m_finished = true;
	m_isCasting = false;
	m_fadeTimer = FADE_TIME;//魔法陣は少し残して消していく
	m_owner->StopStaffCharge();
}

void BossSkill_Summon::Cancel() {
	m_finished = true;
	m_isCasting = false;
	m_fadeTimer = 0.0f;//途中でやめたときは、魔法陣もすぐ消す
}

void BossSkill_Summon::UpdateEffect() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_effectTime += dt;

	//castRate：詠唱がどこまで進んだか（0→1）、alpha：全体の濃さ
	float castRate = 1.0f;
	float alpha = 1.0f;
	if (m_isCasting) {
		castRate = Clamp01(m_timer / CAST_TIME);
		alpha = Clamp01(m_timer / APPEAR_TIME);
	}
	else if (m_fadeTimer > 0.0f) {
		m_fadeTimer -= dt;
		alpha = Clamp01(m_fadeTimer / FADE_TIME);
	}
	else {
		return;//出ていない
	}

	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());
	Quaternion spin;
	spin.SetRotationY(m_effectTime * CIRCLE_SPIN_SPEED);
	float ringRate = fmodf(m_effectTime * RING_SPEED, 1.0f);//0→1をくり返す

	for (int i = 0;i < SUMMON_NUM;i++) {
		Vector3 floorPos = m_summonPos[i];
		floorPos.y += FLOOR_OFFSET_Y;

		//床の魔法陣：出てくるときに少し大きくなりながら、ゆっくり回る
		m_circles[i].SetPosition(floorPos);
		m_circles[i].SetRotation(spin);
		m_circles[i].SetScale(CIRCLE_SCALE * (0.6f + 0.4f * alpha));
		m_circles[i].SetColor(CIRCLE_COLOR, 0.9f * alpha);
		m_circles[i].Update();

		//魔法陣から外に広がって消える輪
		m_rings[i].SetPosition(floorPos);
		m_rings[i].SetScale(RING_MIN_SCALE + (RING_MAX_SCALE - RING_MIN_SCALE) * ringRate);
		m_rings[i].SetColor(CIRCLE_COLOR, (1.0f - ringRate) * alpha);
		m_rings[i].Update();

		//光の柱：詠唱が進むほど高くなる（敵が出る瞬間に一番高い）
		m_pillars[i].SetPosition(floorPos);
		m_pillars[i].SetScale(PILLAR_SCALE_XZ, PILLAR_MAX_SCALE_Y * castRate, PILLAR_SCALE_XZ);
		m_pillars[i].SetColor(PILLAR_COLOR, 0.8f * castRate * alpha);
		m_pillars[i].SetUVOffset(0.0f, -m_effectTime * PILLAR_FLOW_SPEED);
		m_pillars[i].Update();

		//光の粒：魔法陣のまわりから、ゆらゆら昇って消える
		for (int k = 0;k < MOTE_NUM;k++) {
			float rise = fmodf(m_effectTime * MOTE_SPEED + static_cast<float>(k) / MOTE_NUM, 1.0f);
			float angle = Math::PI2 / MOTE_NUM * k + i + m_effectTime;
			Vector3 motePos = floorPos;
			motePos.x += cosf(angle) * MOTE_RADIUS;
			motePos.z += sinf(angle) * MOTE_RADIUS;
			motePos.y += rise * MOTE_RISE_HEIGHT;
			m_motes[i][k].SetPosition(motePos);
			m_motes[i][k].SetRotation(billboard);
			m_motes[i][k].SetScale(MOTE_SCALE);
			m_motes[i][k].SetColor(MOTE_COLOR, (1.0f - rise) * alpha);
			m_motes[i][k].Update();
		}
	}
}

void BossSkill_Summon::Render(RenderContext& rc) {
	if (!m_isCasting && m_fadeTimer <= 0.0f) {
		return;
	}
	for (int i = 0;i < SUMMON_NUM;i++) {
		m_circles[i].Draw(rc);
		m_rings[i].Draw(rc);
		m_pillars[i].Draw(rc);
		for (int k = 0;k < MOTE_NUM;k++) {
			m_motes[i][k].Draw(rc);
		}
	}
}

bool BossSkill_Summon::IsCooldownPaused() const {
	if (m_enemyManager == nullptr) {
		return false;
	}
	return m_enemyManager->IsAllPoolFull();//全部出ているときはCDを止める
}
