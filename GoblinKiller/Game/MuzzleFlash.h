#pragma once
#include "EffectModel.h"

//銃口の光（マズルフラッシュ）と、撃ったときに出る煙・火花
//光は銃口に付いていく。煙と火花は出た場所から飛んでいく
class MuzzleFlash
{
public:
	void Init();
	//撃った瞬間に呼ぶ（武器ごとに光の大きさや火花の数を変える）
	void Play(const Vector3& muzzlePos, const Vector3& dir, int weaponNo);
	//毎フレーム呼ぶ（光を今の銃口の位置に合わせる。銃を動かした後に呼ぶ）
	void Update(const Vector3& muzzlePos, const Vector3& dir);
	void Render(RenderContext& rc);

private:
	static const int SMOKE_NUM = 8;
	static const int SPARK_NUM = 16;

	//煙・火花1つ分
	struct Particle {
		bool isActive = false;
		Vector3 pos = Vector3::Zero;
		Vector3 velocity = Vector3::Zero;
		float timer = 0.0f;//出てからの時間
		float life = 1.0f;//消えるまでの時間
		float scale = 1.0f;
		float angle = 0.0f;//板の回転（煙が全部同じ向きにならないように）
	};
	void SpawnSmoke(const Vector3& pos, const Vector3& dir);
	void SpawnSpark(const Vector3& pos, const Vector3& dir);

	EffectModel m_front;//正面から見た光（いつもカメラを向く板）
	EffectModel m_side;//横に伸びる炎（十字の板を銃口の向きに伸ばす）
	EffectModel m_smokes[SMOKE_NUM];
	EffectModel m_sparks[SPARK_NUM];
	Particle m_smokeData[SMOKE_NUM];
	Particle m_sparkData[SPARK_NUM];
	int m_smokeNo = 0;//次に使う煙（古いものから順に使い回す）
	int m_sparkNo = 0;//次に使う火花

	float m_flashTimer = 0.0f;//光の残り時間（0以下なら出ていない）
	float m_flashScale = 1.0f;//武器ごとの光の大きさ
	float m_flashAngle = 0.0f;//光の回転（毎回変えて、同じ形に見えないようにする）
};
