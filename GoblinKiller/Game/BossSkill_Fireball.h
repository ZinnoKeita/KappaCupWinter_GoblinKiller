#pragma once
#include "BossSkill.h"
#include "EffectModel.h"

class FireballManager;
class BossSkill_Fireball:public BossSkill
{
public:
	void OnInit();
	void Begin();
	void Update();
	bool IsFinished() const override { return m_finished; }
	void Cancel() {
		m_finished = true;
		m_isCharging = false;
	}
	void Render(RenderContext& rc);
	//1発目を撃ったら、残りの発射中は向きを固定する
	bool IsRotationLocked() const override { return m_shotCount > 0; }


private:
	FireballManager* m_fireballManager = nullptr;
	EffectModel m_chargeCore; //溜め中の火の玉（芯）
	EffectModel m_chargeShell;//溜め中の火の玉（外側の炎）
	float m_timer = 0.0f;
	int m_shotCount = 0;
	bool m_finished = false;
	bool m_isCharging = false;
	bool m_isSwung = false;//この1発で杖を振り下ろすアニメーションを始めたか
};

