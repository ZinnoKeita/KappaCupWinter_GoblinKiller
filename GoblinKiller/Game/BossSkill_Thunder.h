#pragma once
#include "BossSkill.h"
#include "EffectModel.h"
#include "SoundManager.h"

class BossSkill_Thunder:public BossSkill
{
public:
	void Begin()override;
	void Update()override;
	bool IsFinished()const override { return m_finished; }
	void Cancel()override;
	void Render(RenderContext& rc);
	void UpdateEffect()override;
	//1発目が落ちたら、残りの雷の間は向きを固定する
	bool IsRotationLocked() const override { return m_strikeCount > 0; }

protected:
	void OnInit() override;
private:
	void StartStrikeEffect();//雷が落ちた瞬間のエフェクトを出す
	void UpdateCrackle();    //地面のバチバチ（予兆）の位置と色を合わせる

	static const int CRACKLE_NUM = 4;//地面のバチバチの種類
	static const int BOLT_NUM = 3;   //雷の種類

	ModelRender m_pillar;
	EffectModel m_crackles[CRACKLE_NUM];//予兆：地面のバチバチ
	EffectModel m_bolts[BOLT_NUM];      //落ちた雷
	int m_crackleNo = 0;  //今使っているバチバチの番号（1発ごとにランダムで変える）
	int m_boltNo = 0;     //今使っている雷の番号
	float m_boltTimer = 0.0f;//雷を表示する残り時間
	Vector3 m_boltPos;       //雷が落ちた場所
	float m_effectTime = 0.0f;//模様を流すための時間

	LoopSE m_warningSE;//予兆のバチバチの音

	SpriteRender m_warningYellow;//予兆中の警告マーク
	SpriteRender m_warningRed;//落ちる直前の警告マーク
	bool m_isRedWarning = false;//赤を出すかどうか
	bool m_isWarningVisible = true;//点滅で今表示するかどうか
	float m_timer = 0.0f;
	Vector3 m_targetPos;
	bool m_finished = false;
	bool m_isCasting = false;
	bool m_isLocked = false;
	bool m_isSwung = false;//この1発で杖を振り下ろすアニメーションを始めたか

	int m_strikeCount = 0;
};
