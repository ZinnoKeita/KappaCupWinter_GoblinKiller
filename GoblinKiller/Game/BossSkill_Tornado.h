#pragma once
#include "BossSkill.h"

class TornadoManager;
class BossSkill_Tornado:public BossSkill
{
public:
	void OnInit();
	void Begin();
	void Update();
	bool IsFinished() const override { return m_finished; }
	void Cancel() {
		m_finished = true;
		m_isCasting = false;
	}
	void Render(RenderContext& rc);


private:
	TornadoManager* m_tornadoManager = nullptr;
	ModelRender m_castModel;//予兆（ボスの足元でだんだん大きくなる輪）
	float m_timer = 0.0f;
	bool m_finished = false;
	bool m_isCasting = false;
};

