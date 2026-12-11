#include "stdafx.h"
#include "TornadoManager.h"
#include "Player.h"

namespace {
	const float SPIRAL_START_RADIUS = 300.0f;
	const float SPIRAL_ANGULAR_SPEED = 1.0f;
	const float SPIRAL_EXPAND_SPEED = 150.0f;
	const float SPIRAL_MAX_RADIUS = 2500.0f;

	const float HOMING_SPEED = 180.0f;
	const float TORNADO_LIFETIME = 8.0f;
	const float TORNADO_RADIUS = 120.0f;
	const int TORNADO_DAMAGE = 15;
	//const float TORNADO_SCALE = 1.0f;
	//entyuu.tkmは横に大きいので、太さと高さを別々にする（雷の柱は太さ0.6で半径約250）
	//const float TORNADO_WIDTH_SCALE = 0.3f;//太さ（当たり判定の半径120くらいに見える）
	//const float TORNADO_HEIGHT_SCALE = 1.0f;//高さ
	//entyuu.tkmはスケール1で半径約1970・高さ約1970ある
	const float TORNADO_WIDTH_SCALE = 0.12f;//太さ（1970×0.06で半径約120＝当たり判定と同じ）
	const float TORNADO_HEIGHT_SCALE = 1.0f;//高さ（1970×0.2で約400）
	const float TORNADO_SPIN_SPEED = 6.0f;//見た目を回す速さ（1秒に何ラジアン）
}

bool TornadoManager::Start() {
	for (int i = 0;i < MAX_TORNADO;i++) {
		m_modelTornado[i].Init("Assets/modelData/entyuu.tkm");
		//m_modelTornado[i].SetScale(TORNADO_SCALE, TORNADO_SCALE, TORNADO_SCALE);
		m_modelTornado[i].SetScale(TORNADO_WIDTH_SCALE, TORNADO_HEIGHT_SCALE, TORNADO_WIDTH_SCALE);
		m_modelTornado[i].SetShadowCasterFlag(false);
		m_tornados[i].active = false;
	}
	m_player = FindGO<Player>("player");
	return true;
}

void TornadoManager::SpawnSpiral(Vector3 position, float angle) {
	for (int i = 0;i < MAX_TORNADO;i++) {
		if (m_tornados[i].active) {
			continue;
		}
		m_tornados[i].active = true;
		m_tornados[i].center = position;
		m_tornados[i].LifeTime = TORNADO_LIFETIME;
		m_tornados[i].angle = angle;
		m_tornados[i].type = enSpiral;
		m_tornados[i].radius = SPIRAL_START_RADIUS;
		m_tornados[i].rotate = 0.0f;
		//出た最初のフレームから正しい場所に描けるように、位置もここで計算しておく
		m_tornados[i].pos = CalcSpiralPos(m_tornados[i]);
		UpdateModel(i);

		return;
	}
}

void TornadoManager::SpawnHoming(Vector3 position) {
	for (int i = 0;i < MAX_TORNADO;i++) {
		if (m_tornados[i].active) {
			continue;
		}
		m_tornados[i].active = true;
		m_tornados[i].type = enHoming;
		m_tornados[i].pos = position;
		m_tornados[i].LifeTime = TORNADO_LIFETIME;
		m_tornados[i].rotate = 0.0f;
		UpdateModel(i);

		return;
	}
}

Vector3 TornadoManager::CalcSpiralPos(const Tornados& tornado) const {
	//位置 = 中心 + (cos(角度), 0, sin(角度)) × 半径
	Vector3 pos = tornado.center;
	pos.x += cosf(tornado.angle) * tornado.radius;
	pos.z += sinf(tornado.angle) * tornado.radius;
	return pos;
}

void TornadoManager::UpdateModel(int no) {
	//見た目をくるくる回す
	Quaternion rot;
	rot.SetRotationY(m_tornados[no].rotate);
	m_modelTornado[no].SetPosition(m_tornados[no].pos);
	m_modelTornado[no].SetRotation(rot);
	m_modelTornado[no].Update();
}

void TornadoManager::Update() {
	if (m_player == nullptr) {
		return;
	}

	float dt = g_gameTime->GetFrameDeltaTime();
	for (int i = 0;i < MAX_TORNADO;i++) {
		if (!m_tornados[i].active) {
			continue;
		}

		//寿命
		m_tornados[i].LifeTime -= dt;
		if (m_tornados[i].LifeTime <= 0.0f) {
			m_tornados[i].active = false;
			continue;
		}

		//動き
		if (m_tornados[i].type == enSpiral) {
			//角度と半径を両方増やすと、うず巻きになる
			m_tornados[i].angle += SPIRAL_ANGULAR_SPEED * dt;
			m_tornados[i].radius += SPIRAL_EXPAND_SPEED * dt;
			if (m_tornados[i].radius > SPIRAL_MAX_RADIUS) {
				m_tornados[i].active = false;
				continue;
			}
			m_tornados[i].pos = CalcSpiralPos(m_tornados[i]);
		}
		else {
			//プレイヤーの方へ横向きに進む
			Vector3 toPlayer = m_player->GetPosition() - m_tornados[i].pos;
			toPlayer.y = 0.0f;
			//長さ0でNormalizeすると0で割ってしまうので、少しでも離れているときだけ進む
			if (toPlayer.Length() > 0.001f) {
				toPlayer.Normalize();
				m_tornados[i].pos += toPlayer * (HOMING_SPEED * dt);
			}
		}

		//当たり判定（竜巻は縦に長いので横の距離だけ見る。当たっても消さない）
		//毎フレーム当たっても、プレイヤーの無敵時間があるのでダメージは無敵時間に1回だけ
		if (!m_player->IsDown()) {
			Vector3 diff = m_player->GetPosition() - m_tornados[i].pos;
			diff.y = 0.0f;
			if (diff.Length() <= TORNADO_RADIUS) {
				m_player->TakeDamage(TORNADO_DAMAGE);
			}
		}

		//見た目
		m_tornados[i].rotate += TORNADO_SPIN_SPEED * dt;
		UpdateModel(i);
	}
}

void TornadoManager::Render(RenderContext& rc) {
	for (int i = 0;i < MAX_TORNADO;i++) {
		if (m_tornados[i].active) {
			m_modelTornado[i].Draw(rc);
		}
	}
}