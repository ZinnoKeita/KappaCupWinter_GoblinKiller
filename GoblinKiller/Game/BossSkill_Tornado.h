#pragma once
#include "BossSkill.h"
#include "EffectModel.h"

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
		m_fadeTimer = 0.0f;//途中でやめたときは、予兆もすぐ消す
	}
	void Render(RenderContext& rc);
	void UpdateEffect()override;


private:
	static const int DUST_NUM = 8;//予兆のまわりを回る砂ぼこりの数

	TornadoManager* m_tornadoManager = nullptr;
	float m_timer = 0.0f;
	bool m_finished = false;
	bool m_isCasting = false;
	bool m_isSwung = false;//杖を振り下ろすアニメーションを始めたか

	//予兆：ボスの足元で、風が渦を巻きながら広がる
	EffectModel m_warnRing;        //竜巻が出る範囲を示す輪
	EffectModel m_windSpiral;      //渦を巻く風
	EffectModel m_dusts[DUST_NUM]; //渦に巻き込まれて回る砂ぼこり
	Vector3 m_center = Vector3::Zero;//予兆の真ん中（ボスの足元）
	float m_effectTime = 0.0f;//模様を回すための時間
	float m_windAngle = 0.0f; //渦の回転の角度（速さが変わっても飛ばないように、毎フレーム足していく）
	float m_dustAngle = 0.0f; //砂ぼこりが回る角度
	float m_fadeTimer = 0.0f; //竜巻を出した後、予兆が消えていく残り時間
};

