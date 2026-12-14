#pragma once
#include <vector>
#include <memory>
#include "SoundManager.h"

//タイトル画面
//洞窟の中に立っているボスの周りをカメラがゆっくり回り、その上にタイトルの文字を出す
class Title: public IGameObject
{
private:
	void InitBackground();//洞窟とボスを置く
	void UpdateCamera();//ボスの周りをゆっくり回る

private:
	ModelRender m_stageRender;//洞窟
	ModelRender m_bossModel;//ボス（待機アニメーション）
	ModelRender m_coreModel;//ボスの胸のコア
	PointLight m_coreLight;//コアを光って見せるための紫の明かり
	AnimationClip m_bossIdleClip[1];//ボスの待機アニメーション
	std::vector<std::unique_ptr<PointLight>> m_caveLights;//洞窟の明かり（タイトルが消えると一緒に消える）

	FontRender m_titleText;
	FontRender m_pressText;

	float m_timer = 0.0f;//画面が出てからの時間
	float m_cameraAngle = 0.0f;//カメラがボスの周りを回った角度
	bool m_isButtonReleased = false;//一度ボタンを離したか（押しっぱなしで進まないように）
	bool m_isStarting = false;//Aを押して、暗くなっているところか
	LoopSE m_bgm;//タイトルのBGM（タイトルが消えると一緒に止まる）

public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc);
};

