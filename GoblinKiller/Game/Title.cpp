#include "stdafx.h"
#include "Title.h"
#include "Game.h"
#include "CaveLighting.h"
#include "Fade.h"
#include "Boss.h"

namespace {
	const float INPUT_WAIT_TIME = 1.0f;//出てからボタンを受け付けるまでの時間
	const float PRESS_BLINK_TIME = 1.0f;//PRESS Aの点滅の間隔
	const float FADE_IN_TIME = 1.0f;//前の画面から暗いまま来たとき、明るくなるまでの時間
	const float START_FADE_OUT_TIME = 1.0f;//Aを押してから真っ暗になるまでの時間

	//ボス（ゲームと同じ大きさ・同じ場所）
	const float BOSS_SCALE = 2.0f;
	const float CORE_FORWARD_OFFSET = 8.0f;//コアを体の前に出す長さ（スケール1のとき）

	//カメラ（ボスの周りをゆっくり回る）
	const float CAMERA_RADIUS = 1600.0f;//ボスからの距離
	const float CAMERA_HEIGHT = 500.0f;//カメラの高さ
	const float CAMERA_TARGET_HEIGHT = 400.0f;//見る高さ（ボスの胸のあたり）
	const float CAMERA_TURN_SPEED = 0.12f;//回る速さ（1秒に何ラジアン）

	//文字（文字は左上が基準なので、幅の半分だけ左にずらして中央にする）
	//（GOBLIN KILLERの幅368×拡大2.5、高さ37×2.5）
	const float TITLE_FADE_TIME = 1.5f;//タイトルの文字が浮かび上がるまでの時間
	const Vector3 TITLE_COLOR = { 0.9f, 0.15f, 0.1f };//赤

	const float TITLE_BGM_VOLUME = 0.7f;//タイトルのBGMの大きさ
}

bool Title::Start() {
	InitBackground();

	m_titleText.SetText(L"GOBLIN KILLER");
	m_titleText.SetPosition(-460.0f, 300.0f, 0.0f);
	m_titleText.SetScale(2.5f);
	m_titleText.SetShadowParam(true, 2.0f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));//暗い洞窟の上でも読めるように縁をつける
	m_titleText.SetColor(0.0f, 0.0f, 0.0f, 0.0f);

	m_pressText.SetText(L"PRESS A");
	m_pressText.SetPosition(-98.0f, -250.0f, 0.0f);//幅196、高さ36
	m_pressText.SetShadowParam(true, 1.5f, Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_pressText.SetColor(1.0f, 1.0f, 1.0f, 1.0f);

	UpdateCamera();

	//効果音とBGMを読み込んで（2回目からは読み込み済みなので何もしない）、タイトルのBGMを鳴らす
	SoundManager::Init();
	m_bgm.Play(enSE_BgmTitle, TITLE_BGM_VOLUME);

	//前の画面が暗くなって終わっていたら、明るくしていく
	Fade::GetInstance()->StartFadeIn(FADE_IN_TIME);
	return true;
}

void Title::InitBackground() {
	//ゲームと同じ洞窟と明かり
	CaveLighting::Init(m_caveLights);
	m_stageRender.Init("Assets/modelData/stage/cave_arena.tkm");
	m_stageRender.SetPosition(0.0f, 0.0f, 0.0f);
	m_stageRender.Update();

	//ボスは待機アニメーションだけ流して、真ん中に立たせる
	m_bossIdleClip[0].Load("Assets/modelData/boss/boss_idle.tka");
	m_bossIdleClip[0].SetLoopFlag(true);
	m_bossModel.Init("Assets/modelData/boss/goblin_warlord.tkm", m_bossIdleClip, 1);
	m_bossModel.SetScale(BOSS_SCALE, BOSS_SCALE, BOSS_SCALE);
	m_bossModel.SetPosition(Vector3::Zero);
	m_bossModel.PlayAnimation(0);
	m_bossModel.Update();

	//コアもボスと同じ骨なので、同じアニメーションを流す（ボスは+Zを向いているので、少し+Zに出す）
	m_coreModel.Init("Assets/modelData/boss/goblin_core.tkm", m_bossIdleClip, 1);
	m_coreModel.SetScale(BOSS_SCALE, BOSS_SCALE, BOSS_SCALE);
	m_coreModel.SetPosition(Vector3(0.0f, 0.0f, CORE_FORWARD_OFFSET * BOSS_SCALE));
	m_coreModel.PlayAnimation(0);
	m_coreModel.Update();

	//コアを光って見せる明かり（ゲームのボスと同じ）
	Boss::InitCoreLight(m_coreLight);

	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(10000.0f);
	g_camera3D->SetUp(Vector3(0.0f, 1.0f, 0.0f));//ゲームオーバーで傾いたカメラを戻す
}

void Title::UpdateCamera() {
	//角度から、ボスの周りの円の上の位置を出す（角度0でボスの正面＝+Z側）
	Vector3 cameraPos;
	cameraPos.x = sinf(m_cameraAngle) * CAMERA_RADIUS;
	cameraPos.y = CAMERA_HEIGHT;
	cameraPos.z = cosf(m_cameraAngle) * CAMERA_RADIUS;
	g_camera3D->SetPosition(cameraPos);
	g_camera3D->SetTarget(Vector3(0.0f, CAMERA_TARGET_HEIGHT, 0.0f));
}

void Title::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	m_cameraAngle += CAMERA_TURN_SPEED * dt;
	UpdateCamera();
	m_bossModel.Update();
	m_coreModel.Update();
	m_coreLight.SetPosition(Boss::CalcCoreLightPosition(m_bossModel, Quaternion::Identity));

	//タイトルの文字をだんだん濃くする
	float rate = m_timer / TITLE_FADE_TIME;
	if (rate > 1.0f) { rate = 1.0f; }
	m_titleText.SetColor(TITLE_COLOR.x * rate, TITLE_COLOR.y * rate, TITLE_COLOR.z * rate, rate);

	//Aを押した後：真っ暗になったらゲームへ
	if (m_isStarting) {
		if (!Fade::GetInstance()->IsFading()) {
			NewGO<Game>(0, "game");
			DeleteGO(this);
		}
		return;
	}

	//出てすぐはボタンを受け付けない。さらにAを一度離してから受け付ける
	if (m_timer < INPUT_WAIT_TIME) {
		return;
	}
	if (!g_pad[0]->IsPress(enButtonA)) {
		m_isButtonReleased = true;
	}
	if (m_isButtonReleased && g_pad[0]->IsTrigger(enButtonA)) {
		m_isStarting = true;
		Fade::GetInstance()->StartFadeOut(Vector3::Zero, START_FADE_OUT_TIME);
	}
}

void Title::Render(RenderContext& rc) {
	//洞窟の明かりの「カメラから見た位置」を毎フレーム計算し直す（Gameと同じ理由）
	for (auto& light : m_caveLights) {
		light->Update();
	}
	m_coreLight.Update();
	m_stageRender.Draw(rc);
	m_bossModel.Draw(rc);
	m_coreModel.Draw(rc);

	m_titleText.Draw(rc);
	//押せるようになったら、PRESS Aを点滅させて出す（押した後は消す）
	if (!m_isStarting && m_timer >= INPUT_WAIT_TIME && fmodf(m_timer, PRESS_BLINK_TIME) < PRESS_BLINK_TIME * 0.6f) {
		m_pressText.Draw(rc);
	}
}
