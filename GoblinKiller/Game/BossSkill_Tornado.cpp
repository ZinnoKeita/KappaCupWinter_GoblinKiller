#include "stdafx.h"
#include "BossSkill_Tornado.h"
#include "Boss.h"
#include "Player.h"
#include "TornadoManager.h"

namespace {
	const int SPIRAL_COUNT = 2;//回転型の数（増やすと模様が変わる）
	//const int HOMING_COUNT = 1;//追尾型の数（追尾型は別の技にする予定なので、この技では出さない）
	const float CAST_TIME = 1.2f;//予兆が出てから竜巻が出るまでの時間
	const float TORNADO_COOLDOWN = 15.0f;//竜巻は長く残るのでCDは長め

	const float CAST_MAX_RADIUS = 300.0f;//予兆の輪の最後の大きさ（回転型が出る半径と同じ）
	const float MARKER_BASE_RADIUS = 100.0f;//target.tkmのスケール1のときの半径（雷と同じ）
	//const float HOMING_SPAWN_OFFSET = 400.0f;//追尾型をボスのどれだけ前に出すか
}

void BossSkill_Tornado::OnInit() {
	m_cooldown = TORNADO_COOLDOWN;
	m_tornadoManager = FindGO<TornadoManager>("tornadoManager");
	m_castModel.Init("Assets/modelData/target.tkm");
	m_castModel.SetShadowCasterFlag(false);
}

void BossSkill_Tornado::Begin() {
	m_timer = 0.0f;
	m_finished = false;
	m_isCasting = true;

	//最初の1フレームで前回の大きい輪が見えないように、大きさを0にしておく
	m_castModel.SetScale(0.0f, 0.0f, 0.0f);
	m_castModel.Update();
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

	//予兆：ボスの足元の輪をだんだん大きくする
	if (m_timer < CAST_TIME) {
		float rate = m_timer / CAST_TIME;
		float scale = rate * CAST_MAX_RADIUS / MARKER_BASE_RADIUS;
		m_castModel.SetPosition(bossPos);
		m_castModel.SetScale(scale, 1.0f, scale);
		m_castModel.Update();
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
}

void BossSkill_Tornado::Render(RenderContext& rc) {
	if (m_isCasting) {
		m_castModel.Draw(rc);
	}
}
