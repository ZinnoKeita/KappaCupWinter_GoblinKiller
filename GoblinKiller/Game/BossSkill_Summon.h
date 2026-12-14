#pragma once
#include "BossSkill.h"
#include "EffectModel.h"

class EnemyManager;

class BossSkill_Summon :public BossSkill
{
public:
	void Begin()override;
	void Update()override;
	bool IsFinished()const override { return m_finished; }
	void Cancel()override;
	void Render(RenderContext& rc)override;
	void UpdateEffect()override;
	bool IsCooldownPaused()const override;

protected:
	void OnInit()override;

private:
	static const int SUMMON_NUM = 5;//配列の大きさに使うのでヘッダーに置く
	static const int MOTE_NUM = 3;  //魔法陣1つから昇る光の粒の数

	EnemyManager* m_enemyManager = nullptr;
	Vector3 m_summonPos[SUMMON_NUM];//出る場所
	float m_timer = 0.0f;
	bool m_finished = false;
	bool m_isCasting = false;
	bool m_isSwung = false;//杖を振り下ろすアニメーションを始めたか

	//予兆：出る場所の魔法陣
	EffectModel m_circles[SUMMON_NUM];        //床の魔法陣（ゆっくり回る）
	EffectModel m_rings[SUMMON_NUM];          //魔法陣から広がる輪
	EffectModel m_pillars[SUMMON_NUM];        //魔法陣から立ち上がる光の柱
	EffectModel m_motes[SUMMON_NUM][MOTE_NUM];//昇っていく光の粒
	float m_effectTime = 0.0f;//模様を回したり流したりするための時間
	float m_fadeTimer = 0.0f; //敵を出した後、魔法陣が消えていく残り時間
};
