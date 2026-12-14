#pragma once
#include "EffectModel.h"

//弾が当たった場所に出すエフェクト（火花・破片・煙など）
//たくさん出るので、モデルは最初に全部作っておいて使い回す（オブジェクトプール）
class HitEffectManager
{
public:
	//当たった物の種類
	enum EnHitType {
		enHitType_Stone,//壁・床・岩
		enHitType_Flesh,//敵の体
		enHitType_Core, //ボスのコア
		enHitType_Num
	};

	void Init();
	//pos：当たった場所、shotDir：弾が飛んできた向き、distance：撃った人からの距離（遠いほど大きく出す）
	void Play(EnHitType type, const Vector3& pos, const Vector3& shotDir, float distance);
	void Update();
	void Render(RenderContext& rc);

private:
	//見た目の部品（テクスチャやモデルごと）
	enum EnPart {
		enPart_StoneSpark,
		enPart_StoneStar,
		enPart_StoneDust,
		enPart_StoneChip,
		enPart_FleshFlash,
		enPart_FleshDroplet,
		enPart_FleshDust,
		enPart_FleshChunk,
		enPart_CoreFlash,
		enPart_CoreStar,
		enPart_CoreRing,
		enPart_CoreSpark,
		enPart_CoreShard,
		enPart_Num
	};
	static const int POOL_MAX = 24;//1つの部品を同時に出せる最大数

	//飛んでいる粒１つ分
	struct Particle {
		bool isActive = false;
		Vector3 position = Vector3::Zero;
		Vector3 velocity = Vector3::Zero;
		float gravity = 0.0f;   //下に引っ張る強さ
		float timer = 0.0f;     //出てからの時間
		float life = 1.0f;      //消えるまでの時間
		float startScale = 1.0f;
		float endScale = 1.0f;
		Vector3 color = Vector3::One;
		float alpha = 1.0f;
		Vector3 spinAxis = Vector3::AxisY;//破片が回る軸
		float spinSpeed = 0.0f;           //破片が回る速さ
	};

	//部品を１つ出す（いちばん古いものから使い回す）
	void Spawn(EnPart part, const Vector3& pos, const Vector3& velocity, float gravity,
		float life, float startScale, float endScale, const Vector3& color, float alpha);
	//粒の位置・大きさ・色をモデルに反映する
	void ApplyToModel(int part, int no, const Quaternion& billboard);
	//当たった向きの反対側に、ばらけて飛ぶ速さを作る
	Vector3 CalcScatterVelocity(const Vector3& shotDir, float minSpeed, float maxSpeed) const;

	void PlayStone(const Vector3& pos, const Vector3& shotDir, float sizeRate);
	void PlayFlesh(const Vector3& pos, const Vector3& shotDir, float sizeRate);
	void PlayCore(const Vector3& pos, const Vector3& shotDir, float sizeRate);

	EffectModel m_models[enPart_Num][POOL_MAX];
	Particle m_particles[enPart_Num][POOL_MAX];
	int m_nextNo[enPart_Num] = {};//次に使う番号
};
