#include "stdafx.h"
#include "Clear.h"
#include "Title.h"
#include "Fade.h"

namespace {
	const float INPUT_WAIT_TIME = 4.2f;//出てからボタンを受け付けるまでの時間（タイムが出きってから。撃っていたボタンで飛ばさないように）
	const float PRESS_BLINK_TIME = 1.0f;//PRESS Aの点滅の間隔
	const float TEXT_DELAY_TIME = 0.3f;//白い画面になってからGAME CLEARが出始めるまでの時間
	const float TEXT_FADE_TIME = 1.5f;//GAME CLEARが浮かび上がるまでの時間
	const float FADE_TIME = 0.5f;//ゲームから来た白いフェードを消す時間（背景も白なので見た目は変わらない）
	const float TITLE_FADE_OUT_TIME = 1.0f;//Aを押してから真っ暗になるまでの時間

	//討伐時間：GAME CLEARの後に「討伐時間」、その後にタイムの順で、下から浮かび上がる
	const float LABEL_START_TIME = 2.0f;//「討伐時間」が出始める時間
	const float TIME_START_TIME = 2.9f; //タイムが出始める時間
	const float TIME_FADE_TIME = 0.6f;  //それぞれが浮かび上がるまでの時間
	const float TIME_RISE = 20.0f;      //浮かび上がるときに下から上がる距離
	//位置（文字は左上が基準。幅×拡大の半分だけ左にずらして中央にする）
	//（エンジンのSetPivotは0〜1の割合ではなくピクセルで効くので、真ん中にするのには使えない）
	//幅はフォント（myfile.spritefont：Zen Antique）の文字の幅から計算した：「討伐時間」は175
	//タイムは数字ごとに幅が少し違う（157〜183）ので、だいたいの176にする（真ん中から最大13ずれる）
	const float LABEL_SCALE = 1.2f;
	const Vector3 LABEL_POS = { -176.0f * LABEL_SCALE * 0.5f, 70.0f, 0.0f };
	const float TIME_SCALE = 2.0f;
	const Vector3 TIME_POS = { -176.0f * TIME_SCALE * 0.5f, 20.0f, 0.0f };

	const float CLEAR_BGM_VOLUME = 0.8f;//クリアのBGMの大きさ

	//出始めからの割合（0：まだ見えない 1：出きった）
	float CalcAppearRate(float timer, float startTime) {
		float rate = (timer - startTime) / TIME_FADE_TIME;
		if (rate < 0.0f) { rate = 0.0f; }
		if (rate > 1.0f) { rate = 1.0f; }
		return rate;
	}
}

bool Clear::Start() {
	m_background.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_clearText.SetText(L"GAME CLEAR");
	//文字は左上が基準なので、幅の半分だけ左、高さの半分だけ上にずらして中央にする
	//（GAME CLEARの幅307×拡大2.5、高さ36×2.5）
	m_clearText.SetPosition(-384.0f, 196.0f, 0.0f);
	m_clearText.SetScale(2.5f);
	m_clearText.SetColor(0.0f, 0.0f, 0.0f, 0.0f);//最初は見えない
	m_pressText.SetText(L"PRESS A TO TITLE");
	m_pressText.SetPosition(-213.0f, -132.0f, 0.0f);//幅425、高さ37
	m_pressText.SetColor(0.0f, 0.0f, 0.0f, 1.0f);

	//討伐時間（分:秒.1/100秒）
	m_timeLabelText.SetText(L"討伐時間");
	m_timeLabelText.SetScale(LABEL_SCALE);
	m_timeLabelText.SetColor(0.0f, 0.0f, 0.0f, 0.0f);
	int minutes = static_cast<int>(m_battleTime) / 60;
	float seconds = m_battleTime - minutes * 60.0f;
	wchar_t text[32];
	swprintf_s(text, L"%02d:%05.2f", minutes, seconds);
	m_timeText.SetText(text);
	m_timeText.SetScale(TIME_SCALE);
	m_timeText.SetColor(0.0f, 0.0f, 0.0f, 0.0f);

	//ゲームの最後に白くした画面を、背景の白に入れかえる
	Fade::GetInstance()->StartFadeIn(FADE_TIME);

	//クリア画面が出たところで、クリアのBGMを鳴らす（1回だけ）
	m_bgm.Play(enSE_BgmClear, CLEAR_BGM_VOLUME);
	return true;
}

void Clear::Update() {
	m_timer += g_gameTime->GetFrameDeltaTime();

	//白い画面に、GAME CLEARがだんだん濃く出てくる
	float rate = (m_timer - TEXT_DELAY_TIME) / TEXT_FADE_TIME;
	if (rate < 0.0f) { rate = 0.0f; }
	if (rate > 1.0f) { rate = 1.0f; }
	m_clearText.SetColor(0.0f, 0.0f, 0.0f, rate);

	//「討伐時間」→タイムの順に、少し下から浮かび上がる
	float labelRate = CalcAppearRate(m_timer, LABEL_START_TIME);
	m_timeLabelText.SetColor(0.0f, 0.0f, 0.0f, labelRate);
	m_timeLabelText.SetPosition(LABEL_POS.x, LABEL_POS.y - TIME_RISE * (1.0f - labelRate), 0.0f);
	float timeRate = CalcAppearRate(m_timer, TIME_START_TIME);
	m_timeText.SetColor(0.0f, 0.0f, 0.0f, timeRate);
	m_timeText.SetPosition(TIME_POS.x, TIME_POS.y - TIME_RISE * (1.0f - timeRate), 0.0f);

	//Aを押した後：真っ暗になったらタイトルへ
	if (m_isReturning) {
		if (!Fade::GetInstance()->IsFading()) {
			NewGO<Title>(0, "title");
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
		m_isReturning = true;
		Fade::GetInstance()->StartFadeOut(Vector3::Zero, TITLE_FADE_OUT_TIME);
	}
}

void Clear::Render(RenderContext& rc) {
	m_background.Draw(rc);
	m_clearText.Draw(rc);
	m_timeLabelText.Draw(rc);
	m_timeText.Draw(rc);
	//押せるようになったら、PRESS A TO TITLEを点滅させて出す
	if (!m_isReturning && m_timer >= INPUT_WAIT_TIME && fmodf(m_timer, PRESS_BLINK_TIME) < PRESS_BLINK_TIME * 0.6f) {
		m_pressText.Draw(rc);
	}
}