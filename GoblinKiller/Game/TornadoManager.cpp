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

	//見た目（エフェクトの竜巻はスケール1で半径約250・高さ約600）
	const float TORNADO_WIDTH_SCALE = 1.0f; //太さ（半径約250）
	const float TORNADO_HEIGHT_SCALE = 3.0f;//高さ（約1800）
	const float TORNADO_SPIN_SPEED = 6.0f;  //見た目を回す速さ（1秒に何ラジアン）

	//層ごとのモデル・色・濃さ・回す速さの倍率・模様を流す速さ
	struct TornadoLayerData {
		const char* path;
		Vector3 color;
		float alpha;
		float spinRate;
		float scrollSpeed;
	};
	const TornadoLayerData TORNADO_LAYERS[TornadoManager::LAYER_NUM] = {
		{ "Assets/effect/BossSkill/Tornado/tornado_base.tkm",  { 0.9f, 0.7f, 0.5f }, 0.8f, 0.5f, 0.3f },//足元の砂ぼこり
		{ "Assets/effect/BossSkill/Tornado/tornado_inner.tkm", { 1.6f, 1.7f, 1.9f }, 0.9f, 1.5f, 1.2f },//中心の芯
		{ "Assets/effect/BossSkill/Tornado/tornado_outer.tkm", { 1.0f, 1.1f, 1.3f }, 0.7f, 1.0f, 0.8f },//外側の風
		{ "Assets/effect/BossSkill/Tornado/tornado_smoke.tkm", { 0.5f, 0.5f, 0.6f }, 0.5f, 0.7f, 0.4f },//まわりの煙
	};
}

bool TornadoManager::Start() {
	for (int i = 0;i < MAX_TORNADO;i++) {
		for (int layer = 0;layer < LAYER_NUM;layer++) {
			EffectModel& model = m_modelTornado[i][layer];
			model.Init(TORNADO_LAYERS[layer].path);
			model.SetScale(TORNADO_WIDTH_SCALE, TORNADO_HEIGHT_SCALE, TORNADO_WIDTH_SCALE);
			model.SetColor(TORNADO_LAYERS[layer].color, TORNADO_LAYERS[layer].alpha);
		}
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
	//見た目をくるくる回す（層ごとに速さを変えると、うずを巻いて見える）
	for (int layer = 0;layer < LAYER_NUM;layer++) {
		const TornadoLayerData& data = TORNADO_LAYERS[layer];
		Quaternion rot;
		rot.SetRotationY(m_tornados[no].rotate * data.spinRate);
		EffectModel& model = m_modelTornado[no][layer];
		model.SetPosition(m_tornados[no].pos);
		model.SetRotation(rot);
		//模様を上に流す（rotateは時間と一緒に増えるので、時間の代わりに使う）
		model.SetUVOffset(0.0f, -m_tornados[no].rotate / TORNADO_SPIN_SPEED * data.scrollSpeed);
		model.Update();
	}
}

void TornadoManager::Update() {
	if (m_player == nullptr) {
		return;
	}

	float dt = g_gameTime->GetFrameDeltaTime();
	float maxVolume = 0.0f;//一番近い竜巻の音の大きさ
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
				m_player->TakeDamage(static_cast<int>(TORNADO_DAMAGE * m_damageRate + 0.5f));
			}
		}

		//見た目
		m_tornados[i].rotate += TORNADO_SPIN_SPEED * dt;
		UpdateModel(i);

		float volume = SoundManager::CalcDistanceRate(m_tornados[i].pos);
		if (volume > maxVolume) {
			maxVolume = volume;
		}
	}

	//竜巻が1つでも出ていたら鳴らす。全部消えたら止める
	if (maxVolume > 0.0f) {
		m_tornadoSE.Play(enSE_TornadoLoop, maxVolume);
		m_tornadoSE.SetVolume(maxVolume);
	}
	else {
		m_tornadoSE.Stop();
	}
}

void TornadoManager::Render(RenderContext& rc) {
	for (int i = 0;i < MAX_TORNADO;i++) {
		if (m_tornados[i].active) {
			for (int layer = 0;layer < LAYER_NUM;layer++) {
				m_modelTornado[i][layer].Draw(rc);
			}
		}
	}
}