#pragma once
#include "EffectModel.h"
#include "SoundManager.h"

class Player;

class FireballManager: public IGameObject
{

public:
	bool Start() override;
	void Fire(const Vector3& start, const Vector3& dir);
	void Update()override;
	void Render(RenderContext& rc)override;
	//ダメージの倍率（ボスの最後のあがき中は上げる）
	void SetDamageRate(float rate) { m_damageRate = rate; }

public:
	struct FireData {
		bool active = false;
		Vector3 pos = Vector3::Zero;
		Vector3 dir = Vector3::AxisZ;

		float LifeTime = 0.0f;
	};
private:
	static const int MAX_FIREBALL = 8;

	void UpdateModel(int no);//no番目の火の玉の見た目を位置に合わせる
	void Explode(int no, const Vector3& pos);//no番目の火の玉を爆発させて消す

	EffectModel m_coreModels[MAX_FIREBALL]; //火の玉の芯
	EffectModel m_shellModels[MAX_FIREBALL];//火の玉の外側の炎
	FireData m_fireballs[MAX_FIREBALL];
	LoopSE m_flySE[MAX_FIREBALL];//飛んでいる間の音（火の玉ごと）
	float m_effectTime = 0.0f;//模様を流すための時間
	float m_damageRate = 1.0f;//ダメージの倍率

	Player* m_player = nullptr;

};

