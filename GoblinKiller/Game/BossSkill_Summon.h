#pragma once
#include "BossSkill.h"

class EnemyManager;

class BossSkill_Summon :public BossSkill
{
public:
	void Begin()override;
	void Update()override;
	bool IsFinished()const override { return m_finished; }
	void Cancel()override;
	void Render(RenderContext& rc)override;
	bool IsCooldownPaused()const override;

protected:
	void OnInit()override;

private:
	static const int SUMMON_NUM = 5;//配列の大きさに使うのでヘッダーに置く

	EnemyManager* m_enemyManager = nullptr;
	ModelRender m_markers[SUMMON_NUM];//出る場所の予告
	Vector3 m_summonPos[SUMMON_NUM];//出る場所
	float m_timer = 0.0f;
	bool m_finished = false;
	bool m_isCasting = false;
};
