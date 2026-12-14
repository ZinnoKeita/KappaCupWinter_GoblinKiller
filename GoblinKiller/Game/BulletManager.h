#pragma once
#include "EffectModel.h"

//撃った弾の見た目（弾のモデルと、後ろに伸びる光の筋）
//当たり判定は撃った瞬間にレイで終わっているので、これは見た目だけ
class BulletManager:public IGameObject
{
public:
	void Init();
	//startからendまで弾を飛ばす（weaponNoで弾のモデルと光の筋を変える）
	void Spawn(const Vector3& start, const Vector3& end, int weaponNo);
	void Update();
	void Render(RenderContext& rc);

private:
	static const int MAX_BULLET = 48;//同時に飛べる弾の最大数
	static const int WEAPON_NUM = 3;//武器の数（弾のモデルの種類）

	//弾一発分のデータ
	struct BulletData {
		bool active = false;
		Vector3 pos = Vector3::Zero;
		Vector3 dir = Vector3::AxisZ;
		float remain = 0.0f;//当たる場所までの残りの距離
		float traveled = 0.0f;//銃口から進んだ距離（光の筋が銃より後ろに伸びないように）
		int weaponNo = 0;
	};

	ModelRender m_models[WEAPON_NUM][MAX_BULLET];//武器ごとの弾のモデル
	EffectModel m_tracers[MAX_BULLET];//光の筋
	BulletData m_bullets[MAX_BULLET];
};

