#include "stdafx.h"
#include "BossSkill_Tornado.h"
#include "Boss.h"
#include "Player.h"
#include "TornadoManager.h"

namespace {
	const int SPIRAL_COUNT = 2;//回転型の数（増やすと模様が変わる）
	//const int HOMING_COUNT = 1;//追尾型の数（追尾型は別の技にする予定なので、この技では出さない）
	//予兆が出てから竜巻が出るまでの時間
	//（詠唱のアニメーションが1.6秒なので、それより長くして、杖に光が集まるのを見せてから出す）
	const float CAST_TIME = 2.2f;
	const Vector3 STAFF_CHARGE_COLOR = { 1.0f, 1.8f, 2.0f };//杖に集まる光の色（水色）
	const float TORNADO_COOLDOWN = 15.0f;//竜巻は長く残るのでCDは長め
	const float TORNADO_RANGE = 1500.0f;//射程（近くにいるときだけ使う）

	const float CAST_MAX_RADIUS = 300.0f;//予兆の輪の最後の大きさ（回転型が出る半径と同じ）
	//const float HOMING_SPAWN_OFFSET = 400.0f;//追尾型をボスのどれだけ前に出すか

	//予兆の見た目（床の板はスケール1で一辺100）
	const float FLOOR_PLANE_SIZE = 100.0f;
	const float FLOOR_OFFSET_Y = 3.0f;     //床にめり込んでちらつかないよう、少し浮かせる
	const float FADE_TIME = 0.4f;          //竜巻を出した後、予兆が消える時間
	const Vector3 WARN_COLOR = { 1.0f, 1.8f, 2.0f };//輪の色（水色）
	const Vector3 WIND_COLOR = { 0.8f, 1.4f, 1.6f };//渦の色
	const float WIND_SPIN_MIN = 2.0f;      //渦が回る速さ（始め）
	const float WIND_SPIN_MAX = 8.0f;      //渦が回る速さ（竜巻が出る直前）
	const Vector3 DUST_COLOR = { 0.7f, 1.0f, 1.1f };
	const float DUST_SCALE = 0.9f;
	const float DUST_HEIGHT = 40.0f;       //砂ぼこりの高さ
	const float DUST_SPIN_MIN = 2.0f;      //砂ぼこりが回る速さ（始め）
	const float DUST_SPIN_MAX = 6.0f;      //砂ぼこりが回る速さ（竜巻が出る直前）

	float Clamp01(float value) {
		if (value < 0.0f) { return 0.0f; }
		if (value > 1.0f) { return 1.0f; }
		return value;
	}
}

void BossSkill_Tornado::OnInit() {
	m_cooldown = TORNADO_COOLDOWN;
	m_maxRange = TORNADO_RANGE;
	m_tornadoManager = FindGO<TornadoManager>("tornadoManager");
	m_warnRing.Init("Assets/effect/BossSkill/TornadoWarning/warn_ring.tkm");
	m_windSpiral.Init("Assets/effect/BossSkill/TornadoWarning/wind_spiral.tkm");
	for (auto& dust : m_dusts) {
		dust.Init("Assets/effect/BossSkill/TornadoWarning/dust.tkm");
	}
}

void BossSkill_Tornado::Begin() {
	m_timer = 0.0f;
	m_finished = false;
	m_isCasting = true;
	m_isSwung = false;
	m_fadeTimer = 0.0f;
	m_center = m_owner->GetPosition();
	//最初のフレームから正しい大きさで出るように、すぐ見た目を合わせる
	UpdateEffect();

	m_owner->StartStaffCharge(STAFF_CHARGE_COLOR, CAST_TIME);
}

void BossSkill_Tornado::Update() {
	if (m_finished) {
		return;
	}

	Player* player = m_owner->GetPlayer();
	if (player == nullptr || m_tornadoManager == nullptr) {
		return;
	}

	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	Vector3 bossPos = m_owner->GetPosition();

	//出す少し前に杖を振り下ろし始めて、振り下ろしきったところで竜巻を出す
	if (!m_isSwung && m_timer >= CAST_TIME - Boss::CAST_SWING_TIME) {
		m_owner->RestartBossAnim(Boss::enBossAnim_Cast);
		m_isSwung = true;
	}

	//予兆（見た目はUpdateEffectで動かす）
	if (m_timer < CAST_TIME) {
		m_center = bossPos;
		return;
	}

	//回転型：ボスを中心に、角度を等分して出す（2個なら反対側どうし）
	for (int i = 0;i < SPIRAL_COUNT;i++) {
		float angle = Math::PI2 / SPIRAL_COUNT * i;
		m_tornadoManager->SpawnSpiral(bossPos, angle);
	}

	//追尾型は、あとで別の技として出す予定なので、この技では出さない
	//（そのときは、この下を新しい技のクラスに移して、TornadoManagerのSpawnHomingを使う）
	////追尾型：ボスの前（プレイヤーのいる方向）に出す
	//Vector3 toPlayer = player->GetPosition() - bossPos;
	//toPlayer.y = 0.0f;
	//if (toPlayer.Length() > 0.001f) {
	//	toPlayer.Normalize();
	//}
	//else {
	//	toPlayer = Vector3::AxisZ;
	//}
	//for (int i = 0;i < HOMING_COUNT;i++) {
	//	Vector3 spawnPos = bossPos + toPlayer * HOMING_SPAWN_OFFSET;
	//	m_tornadoManager->SpawnHoming(spawnPos);
	//}

	m_finished = true;
	m_isCasting = false;
	m_fadeTimer = FADE_TIME;//予兆は少し残して消していく
	m_owner->StopStaffCharge();
}

void BossSkill_Tornado::UpdateEffect() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_effectTime += dt;

	//rate：詠唱がどこまで進んだか（0→1）、alpha：全体の濃さ
	float rate = 1.0f;
	float alpha = 1.0f;
	if (m_isCasting) {
		rate = Clamp01(m_timer / CAST_TIME);
	}
	else if (m_fadeTimer > 0.0f) {
		m_fadeTimer -= dt;
		alpha = Clamp01(m_fadeTimer / FADE_TIME);
	}
	else {
		return;//出ていない
	}

	Vector3 floorPos = m_center;
	floorPos.y += FLOOR_OFFSET_Y;
	float radius = CAST_MAX_RADIUS * rate;//今の予兆の半径

	//竜巻が出る範囲の輪：だんだん広がる
	m_warnRing.SetPosition(floorPos);
	m_warnRing.SetScale(radius * 2.0f / FLOOR_PLANE_SIZE);
	m_warnRing.SetColor(WARN_COLOR, 0.9f * alpha);
	m_warnRing.Update();

	//渦を巻く風：広がりながら、だんだん速く回る
	float spinSpeed = WIND_SPIN_MIN + (WIND_SPIN_MAX - WIND_SPIN_MIN) * rate;
	m_windAngle -= spinSpeed * dt;
	Quaternion spin;
	spin.SetRotationY(m_windAngle);
	m_windSpiral.SetPosition(floorPos);
	m_windSpiral.SetRotation(spin);
	m_windSpiral.SetScale(CAST_MAX_RADIUS * 2.0f / FLOOR_PLANE_SIZE * (0.4f + 0.6f * rate));
	m_windSpiral.SetColor(WIND_COLOR, (0.3f + 0.5f * rate) * alpha);
	m_windSpiral.Update();

	//砂ぼこり：渦に巻き込まれて、輪の内側をぐるぐる回る
	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());
	float dustSpeed = DUST_SPIN_MIN + (DUST_SPIN_MAX - DUST_SPIN_MIN) * rate;
	m_dustAngle += dustSpeed * dt;
	for (int i = 0;i < DUST_NUM;i++) {
		float angle = Math::PI2 / DUST_NUM * i + m_dustAngle;
		float dustRadius = radius * (0.5f + 0.4f * ((i % 2 == 0) ? 1.0f : 0.5f));
		Vector3 dustPos = floorPos;
		dustPos.x += cosf(angle) * dustRadius;
		dustPos.z += sinf(angle) * dustRadius;
		dustPos.y += DUST_HEIGHT * (1.0f + 0.5f * sinf(angle * 2.0f));
		m_dusts[i].SetPosition(dustPos);
		m_dusts[i].SetRotation(billboard);
		m_dusts[i].SetScale(DUST_SCALE);
		m_dusts[i].SetColor(DUST_COLOR, 0.4f * rate * alpha);
		m_dusts[i].Update();
	}
}

void BossSkill_Tornado::Render(RenderContext& rc) {
	if (!m_isCasting && m_fadeTimer <= 0.0f) {
		return;
	}
	m_windSpiral.Draw(rc);
	m_warnRing.Draw(rc);
	for (auto& dust : m_dusts) {
		dust.Draw(rc);
	}
}
