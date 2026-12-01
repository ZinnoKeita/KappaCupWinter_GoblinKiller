#pragma once
#include "BossSkill.h"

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


private:
	FireballManager* m_fireballManager = nullptr;
	ModelRender m_chargeModel;
	float m_timer = 0.0f;
	int m_shotCount = 0;
	bool m_finished = false;
	bool m_isCharging = false;
};

