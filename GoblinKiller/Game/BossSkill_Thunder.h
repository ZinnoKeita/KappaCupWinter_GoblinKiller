#pragma once
#include "BossSkill.h"
class BossSkill_Thunder:public BossSkill
{
public:
	//void OnInit()override;
	void Begin()override;
	void Update()override;
	bool IsFinished()const override { return m_finished; }
	void Cancel()override;
	void Render(RenderContext& rc);

protected:
	void OnInit() override;
private:
	ModelRender m_marker;
	ModelRender m_pillar;
	//SpriteRender m_warningSprite;//古い画面全体の黄色（警告マークに置き換え）
	SpriteRender m_warningYellow;//予兆中の警告マーク
	SpriteRender m_warningRed;//落ちる直前の警告マーク
	bool m_isRedWarning = false;//赤を出すかどうか
	bool m_isWarningVisible = true;//点滅で今表示するかどうか
	float m_timer = 0.0f;
	Vector3 m_targetPos;
	bool m_finished = false;
	bool m_isCasting = false;
	bool m_isLocked = false;
	//float m_warningAlpha = 0.0f;

	int m_strikeCount = 0;
};

