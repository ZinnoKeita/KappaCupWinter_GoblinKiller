#pragma once
#include "BossSkill.h"
#include "EffectModel.h"
#include "SoundManager.h"

//波の突進：水の波を呼び出して、それに乗ってプレイヤーに向かって突進する
//波に乗って浮いているので、倒れた柱や岩は飛び越える（立っている柱や壁には当たって止まる）
class BossSkill_Charge :public BossSkill
{
public:
	void Begin()override;
	void Update()override;
	bool IsFinished()const override { return m_finished; }
	void Cancel()override;
	void Render(RenderContext& rc)override;
	void UpdateEffect()override;

	//構えが終わって走り出したら向きを固定する
	bool IsRotationLocked()const override { return m_step != enStep_Windup; }
	//プレイヤーが遠いときは優先して使う
	bool IsPreferred(float distance)const override;
	//突進中はこの技がボスを動かす
	bool IsControllingMove()const override { return true; }

protected:
	void OnInit()override;

private:
	void UpdateWindup(float dt);
	void UpdateRise(float dt);
	void UpdateDash(float dt);
	void UpdateLand(float dt);
	void UpdateWave();//波の見た目をボスの足元に合わせる
	void EmitSpray(float dt);//波の前から水しぶきを出す
	void UpdateOmen(float dt);//予兆（突進する道に水の帯を出す）の見た目
	void Finish();

	enum EnStep {
		enStep_Windup,//波を呼び出す（構え）
		enStep_Rise,  //波に乗って浮き上がる
		enStep_Dash,  //突進
		enStep_Land,  //波が消えて着地する
	};
	EnStep m_step = enStep_Windup;

	//水しぶき・霧の粒
	struct SprayParticle {
		bool active = false;
		Vector3 pos;
		Vector3 velocity;
		float life = 0.0f;   //残り時間
		float maxLife = 1.0f;//出たときの時間
	};
	static const int DROPLET_NUM = 16;
	static const int MIST_NUM = 8;

	EffectModel m_waveBody;//波の本体
	EffectModel m_waveBack;//波の後ろの泡
	EffectModel m_waveWake;//波の通った跡
	EffectModel m_droplets[DROPLET_NUM];
	EffectModel m_mists[MIST_NUM];
	SprayParticle m_dropletParticles[DROPLET_NUM];
	SprayParticle m_mistParticles[MIST_NUM];
	float m_dropletEmitTimer = 0.0f;
	float m_mistEmitTimer = 0.0f;

	float m_timer = 0.0f;
	float m_effectTime = 0.0f;  //模様を流すための時間
	float m_groundY = 0.0f;     //突進を始めたときの地面の高さ
	float m_waveScale = 0.0f;   //今の波の大きさ（0〜1）
	float m_waveAlpha = 1.0f;   //今の波の濃さ
	Vector3 m_waveDir = Vector3::AxisZ;//波の向き
	Vector3 m_dashDir;          //突進の向き（走り出すときに決める）
	float m_dashDistance = 0.0f;//突進する距離
	float m_movedDistance = 0.0f;//今までに進んだ距離
	bool m_isHit = false;       //1回の突進で当てるのは1回だけ
	bool m_finished = false;
	bool m_isActive = false;    //波を表示するかどうか
	bool m_isSwung = false;     //杖を振り下ろすアニメーションを始めたか
	LoopSE m_rushSE;            //波に乗って走っている間の音

	//予兆：構えの間、これから突進する道に水の帯を出す
	static const int OMEN_RIPPLE_NUM = 2;//ボスの足元に広がる波紋の数
	static const int OMEN_MOTE_NUM = 6;  //水の帯の上を流れる光の粒の数
	EffectModel m_omenLane;                       //突進する道の水の帯
	EffectModel m_omenRipples[OMEN_RIPPLE_NUM];   //足元の波紋
	EffectModel m_omenMotes[OMEN_MOTE_NUM];       //帯の上を流れる光の粒
	bool m_isOmenActive = false;      //構えの間はtrue
	float m_omenFadeTimer = 0.0f;     //走り出した後、予兆が消えていく残り時間
	Vector3 m_omenStart = Vector3::Zero;//水の帯の始まり（構えたときのボスの足元）
	Vector3 m_omenDir = Vector3::AxisZ; //水の帯の向き
	float m_omenLength = 0.0f;          //水の帯の長さ（突進する距離）
};
