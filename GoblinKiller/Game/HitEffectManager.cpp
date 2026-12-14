#include "stdafx.h"
#include "HitEffectManager.h"

namespace {
	//部品ごとのモデルと、同時に出せる数
	struct PartData {
		const char* tkmFilePath;
		int poolNum;
		bool isMesh;//true：立体の破片（くるくる回す）、false：板（いつもカメラの方を向ける）
	};
	const PartData PARTS[] = {
		{"Assets/effect/Hit/Stone/spark.tkm",        24, false},
		{"Assets/effect/Hit/Stone/hit_star.tkm",     12, false},
		{"Assets/effect/Hit/Stone/dust.tkm",         12, false},
		{"Assets/effect/Hit/Stone/rock_chip.tkm",    24, true },
		{"Assets/effect/Hit/Flesh/hit_flash.tkm",    12, false},
		{"Assets/effect/Hit/Flesh/droplet.tkm",      24, false},
		{"Assets/effect/Hit/Flesh/dust.tkm",         12, false},
		{"Assets/effect/Hit/Flesh/flesh_chunk.tkm",  24, true },
		{"Assets/effect/Hit/Core/hit_flash.tkm",     12, false},
		{"Assets/effect/Hit/Core/hit_star.tkm",      12, false},
		{"Assets/effect/Hit/Core/ring.tkm",          12, false},
		{"Assets/effect/Hit/Core/spark.tkm",         24, false},
		{"Assets/effect/Hit/Core/crystal_shard.tkm", 24, true },
	};

	const float GRAVITY = 980.0f;            //重力（cm/秒^2）
	const float PULL_BACK = 10.0f;           //壁にめり込まないよう、手前に出す距離
	const float SIZE_UP_DISTANCE = 1500.0f;  //これより遠いと大きく出す（遠くても見えるように）
	const float MAX_SIZE_RATE = 3.0f;        //遠いときに大きくする最大の倍率

	//石：オレンジの火花と、灰色の煙と石の破片
	const Vector3 STONE_SPARK_COLOR = { 2.0f, 1.3f, 0.5f };
	const Vector3 STONE_STAR_COLOR = { 1.6f, 1.1f, 0.6f };
	const Vector3 STONE_DUST_COLOR = { 0.25f, 0.22f, 0.2f };
	const Vector3 STONE_CHIP_COLOR = { 0.35f, 0.3f, 0.25f };
	//肉：赤い血しぶき
	const Vector3 FLESH_FLASH_COLOR = { 1.5f, 0.5f, 0.3f };
	const Vector3 FLESH_DROPLET_COLOR = { 0.9f, 0.08f, 0.05f };
	const Vector3 FLESH_DUST_COLOR = { 0.5f, 0.05f, 0.03f };
	const Vector3 FLESH_CHUNK_COLOR = { 0.6f, 0.1f, 0.06f };
	//コア：紫に光る結晶のかけら
	const Vector3 CORE_FLASH_COLOR = { 1.6f, 0.8f, 2.2f };
	const Vector3 CORE_STAR_COLOR = { 1.4f, 0.6f, 2.0f };
	const Vector3 CORE_RING_COLOR = { 1.0f, 0.4f, 1.8f };
	const Vector3 CORE_SPARK_COLOR = { 1.5f, 0.6f, 2.2f };
	const Vector3 CORE_SHARD_COLOR = { 1.2f, 0.5f, 2.0f };

	//0～1の乱数
	float Random01() {
		return static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
	}
	//min～maxの乱数
	float RandomRange(float min, float max) {
		return min + (max - min) * Random01();
	}
	//ランダムな向き（長さ1）
	Vector3 RandomDirection() {
		Vector3 dir(RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f));
		if (dir.LengthSq() < 0.0001f) {
			return Vector3::AxisY;
		}
		dir.Normalize();
		return dir;
	}
}

void HitEffectManager::Init() {
	for (int part = 0;part < enPart_Num;part++) {
		for (int i = 0;i < PARTS[part].poolNum;i++) {
			m_models[part][i].Init(PARTS[part].tkmFilePath);
			m_particles[part][i].isActive = false;
		}
		m_nextNo[part] = 0;
	}
}

void HitEffectManager::Play(EnHitType type, const Vector3& pos, const Vector3& shotDir, float distance) {
	//壁にめり込んで半分隠れないように、撃った人の方へ少し戻す
	Vector3 effectPos = pos - shotDir * PULL_BACK;

	//遠くで当たったときは小さすぎて見えないので、距離に合わせて大きくする
	float sizeRate = distance / SIZE_UP_DISTANCE;
	if (sizeRate < 1.0f) { sizeRate = 1.0f; }
	if (sizeRate > MAX_SIZE_RATE) { sizeRate = MAX_SIZE_RATE; }

	switch (type) {
	case enHitType_Stone: PlayStone(effectPos, shotDir, sizeRate); break;
	case enHitType_Flesh: PlayFlesh(effectPos, shotDir, sizeRate); break;
	case enHitType_Core:  PlayCore(effectPos, shotDir, sizeRate); break;
	default: break;
	}
}

void HitEffectManager::PlayStone(const Vector3& pos, const Vector3& shotDir, float sizeRate) {
	//当たった瞬間の光
	Spawn(enPart_StoneStar, pos, Vector3::Zero, 0.0f, 0.08f, 0.25f * sizeRate, 0.45f * sizeRate, STONE_STAR_COLOR, 1.0f);
	//跳ね返る火花
	for (int i = 0;i < 3;i++) {
		Spawn(enPart_StoneSpark, pos, CalcScatterVelocity(shotDir, 400.0f, 800.0f), GRAVITY,
			RandomRange(0.25f, 0.4f), 0.06f * sizeRate, 0.02f * sizeRate, STONE_SPARK_COLOR, 1.0f);
	}
	//ゆっくり広がる砂ぼこり
	Vector3 dustVelocity = shotDir * -40.0f + Vector3(0.0f, 30.0f, 0.0f);
	Spawn(enPart_StoneDust, pos, dustVelocity, 0.0f, 0.6f, 0.2f * sizeRate, 0.6f * sizeRate, STONE_DUST_COLOR, 0.8f);
	//飛び散る石の破片
	for (int i = 0;i < 2;i++) {
		Spawn(enPart_StoneChip, pos, CalcScatterVelocity(shotDir, 200.0f, 400.0f) + Vector3(0.0f, 150.0f, 0.0f), GRAVITY,
			0.6f, 3.0f * sizeRate, 3.0f * sizeRate, STONE_CHIP_COLOR, 1.0f);
	}
}

void HitEffectManager::PlayFlesh(const Vector3& pos, const Vector3& shotDir, float sizeRate) {
	Spawn(enPart_FleshFlash, pos, Vector3::Zero, 0.0f, 0.08f, 0.3f * sizeRate, 0.5f * sizeRate, FLESH_FLASH_COLOR, 1.0f);
	//血しぶき
	for (int i = 0;i < 3;i++) {
		Spawn(enPart_FleshDroplet, pos, CalcScatterVelocity(shotDir, 250.0f, 500.0f), GRAVITY,
			0.35f, 0.05f * sizeRate, 0.03f * sizeRate, FLESH_DROPLET_COLOR, 1.0f);
	}
	//血のもや
	Spawn(enPart_FleshDust, pos, shotDir * -30.0f, 0.0f, 0.4f, 0.15f * sizeRate, 0.45f * sizeRate, FLESH_DUST_COLOR, 0.7f);
	//肉片
	for (int i = 0;i < 2;i++) {
		Spawn(enPart_FleshChunk, pos, CalcScatterVelocity(shotDir, 150.0f, 350.0f) + Vector3(0.0f, 120.0f, 0.0f), GRAVITY,
			0.5f, 3.0f * sizeRate, 3.0f * sizeRate, FLESH_CHUNK_COLOR, 1.0f);
	}
}

void HitEffectManager::PlayCore(const Vector3& pos, const Vector3& shotDir, float sizeRate) {
	Spawn(enPart_CoreFlash, pos, Vector3::Zero, 0.0f, 0.1f, 0.35f * sizeRate, 0.6f * sizeRate, CORE_FLASH_COLOR, 1.0f);
	Spawn(enPart_CoreStar, pos, Vector3::Zero, 0.0f, 0.12f, 0.3f * sizeRate, 0.6f * sizeRate, CORE_STAR_COLOR, 1.0f);
	//広がる輪
	Spawn(enPart_CoreRing, pos, Vector3::Zero, 0.0f, 0.25f, 0.1f * sizeRate, 0.7f * sizeRate, CORE_RING_COLOR, 1.0f);
	//紫の火花（重力は弱めで、ふわっと飛ぶ）
	for (int i = 0;i < 4;i++) {
		Spawn(enPart_CoreSpark, pos, CalcScatterVelocity(shotDir, 500.0f, 900.0f), GRAVITY * 0.4f,
			RandomRange(0.25f, 0.4f), 0.07f * sizeRate, 0.02f * sizeRate, CORE_SPARK_COLOR, 1.0f);
	}
	//結晶のかけら
	for (int i = 0;i < 2;i++) {
		Spawn(enPart_CoreShard, pos, CalcScatterVelocity(shotDir, 200.0f, 400.0f) + Vector3(0.0f, 150.0f, 0.0f), GRAVITY,
			0.6f, 4.0f * sizeRate, 4.0f * sizeRate, CORE_SHARD_COLOR, 1.0f);
	}
}

Vector3 HitEffectManager::CalcScatterVelocity(const Vector3& shotDir, float minSpeed, float maxSpeed) const {
	//弾の反対向き（撃った人の方）を中心に、ランダムにばらけさせる
	Vector3 dir = shotDir * -1.0f + RandomDirection() * 0.8f;
	if (dir.LengthSq() < 0.0001f) {
		dir = Vector3::AxisY;
	}
	dir.Normalize();
	return dir * RandomRange(minSpeed, maxSpeed);
}

void HitEffectManager::Spawn(EnPart part, const Vector3& pos, const Vector3& velocity, float gravity,
	float life, float startScale, float endScale, const Vector3& color, float alpha) {
	//空きを探さず、順番に使い回す（全部使っているときは一番古いものが上書きされる）
	int no = m_nextNo[part];
	m_nextNo[part] = (no + 1) % PARTS[part].poolNum;

	Particle& particle = m_particles[part][no];
	particle.isActive = true;
	particle.position = pos;
	particle.velocity = velocity;
	particle.gravity = gravity;
	particle.timer = 0.0f;
	particle.life = life;
	particle.startScale = startScale;
	particle.endScale = endScale;
	particle.color = color;
	particle.alpha = alpha;
	particle.spinAxis = RandomDirection();
	particle.spinSpeed = RandomRange(8.0f, 16.0f);

	//出したフレームから正しい場所に描かれるように、すぐモデルに反映する
	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());
	ApplyToModel(part, no, billboard);
}

void HitEffectManager::ApplyToModel(int part, int no, const Quaternion& billboard) {
	const Particle& particle = m_particles[part][no];
	EffectModel& model = m_models[part][no];

	float rate = particle.timer / particle.life;//0→1
	model.SetPosition(particle.position);
	if (PARTS[part].isMesh) {
		//破片はくるくる回す
		Quaternion spin;
		spin.SetRotation(particle.spinAxis, particle.spinSpeed * particle.timer);
		model.SetRotation(spin);
	}
	else {
		model.SetRotation(billboard);
	}
	model.SetScale(particle.startScale + (particle.endScale - particle.startScale) * rate);
	//だんだん薄くして消す
	model.SetColor(particle.color, particle.alpha * (1.0f - rate));
	model.Update();
}

void HitEffectManager::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();

	//板はいつもカメラの方を向ける
	Quaternion billboard;
	billboard.SetRotation(g_camera3D->GetCameraRotation());

	for (int part = 0;part < enPart_Num;part++) {
		for (int i = 0;i < PARTS[part].poolNum;i++) {
			Particle& particle = m_particles[part][i];
			if (!particle.isActive) {
				continue;
			}
			particle.timer += dt;
			if (particle.timer >= particle.life) {
				particle.isActive = false;
				continue;
			}
			particle.velocity.y -= particle.gravity * dt;
			particle.position += particle.velocity * dt;
			ApplyToModel(part, i, billboard);
		}
	}
}

void HitEffectManager::Render(RenderContext& rc) {
	for (int part = 0;part < enPart_Num;part++) {
		for (int i = 0;i < PARTS[part].poolNum;i++) {
			if (m_particles[part][i].isActive) {
				m_models[part][i].Draw(rc);
			}
		}
	}
}
