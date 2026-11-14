#pragma once
#include "BossSkill.h"
class BossSkill_Thunder:public BossSkill
{
public:
	void OnInit();
	void Begin();
	void Update();
	void IsFinished();
	void Render(RenderContext& rc);

private:
	ModelRender m_marker;
	float m_timer = 0.0f;
	Vector3 m_targetPos;
	bool m_finished = false;
	bool m_isCasting = false;
};

