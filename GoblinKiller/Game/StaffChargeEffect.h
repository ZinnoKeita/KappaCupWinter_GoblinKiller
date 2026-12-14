#pragma once
#include "EffectModel.h"

//杖の先に光が集まるエフェクト
//色を変えれば、どの技でも同じエフェクトを使える
class StaffChargeEffect
{
public:
	void Init();
	//集め始める（color：光の色、chargeTime：集め終わるまでの時間）
	void Start(const Vector3& color, float chargeTime);
	void Stop() { m_isActive = false; }
	bool IsActive() const { return m_isActive; }

	//毎フレーム呼ぶ。tipPosは杖の先の位置
	void Update(const Vector3& tipPos);
	void Render(RenderContext& rc);

private:
	//まわりから中心に飛んでくる光の粒
	struct Particle {
		Vector3 dir;     //中心から見てどの方向から来るか
		float rate = 0.0f;//0で一番外、1で中心に着く
		float speed = 1.0f;//1秒でrateがどれだけ進むか
	};
	void ResetParticle(Particle& particle, bool randomStart);
	//カメラの方を向く回転
	Quaternion CalcBillboardRotation() const;
	//カメラの方を向きつつ、縦をdirの向きに合わせる回転（光の筋用）
	Quaternion CalcStreakRotation(const Vector3& dir) const;
	float RandomRange(float min, float max) const;

	static const int MOTE_NUM = 12;  //光の粒の数
	static const int STREAK_NUM = 6; //光の筋の数

	EffectModel m_core;  //中心の明るい玉
	EffectModel m_glow;  //中心のまわりのぼんやりした光
	EffectModel m_ring;  //中心に向かって縮む輪
	EffectModel m_motes[MOTE_NUM];
	EffectModel m_streaks[STREAK_NUM];
	Particle m_moteParticles[MOTE_NUM];
	Particle m_streakParticles[STREAK_NUM];

	Vector3 m_color = Vector3::One;
	float m_chargeTime = 1.0f;
	float m_timer = 0.0f;
	bool m_isActive = false;
};
