#include "stdafx.h"
#include "GameOver.h"
#include "Game.h"
#include "Title.h"

namespace {
	//時間の流れ（秒）
	const float WAIT_TIME = 0.8f;//最初は真っ黒のまま待つ
	const float TEXT_FADE_TIME = 2.5f;//GAME OVERが浮かび上がるまでの時間
	const float MENU_FADE_START = WAIT_TIME + TEXT_FADE_TIME;//選択肢が出始める時間
	const float MENU_FADE_TIME = 0.7f;//選択肢が出るまでの時間
	const float INPUT_START_TIME = MENU_FADE_START + MENU_FADE_TIME;//これより前のボタンは全部無視する
	const float DECIDE_TIME = 0.6f;//決定してから画面が変わるまでの時間
	const float DECIDE_BLINK_SPEED = 20.0f;//決定した項目の点滅の速さ

	//GAME OVERの文字（文字は左上が基準。幅278×拡大3の半分だけ左にずらして中央にする）
	const float TEXT_SCALE = 3.0f;
	const float TEXT_X = -418.0f;
	const float TEXT_START_Y = 135.0f;//浮かび上がる前の高さ
	const float TEXT_END_Y = 185.0f;//浮かび上がったあとの高さ
	const Vector3 TEXT_COLOR = { 0.8f, 0.05f, 0.05f };//暗い赤

	//選択肢
	const wchar_t* MENU_NAMES[] = { L"RETRY", L"TITLE" };
	const float MENU_X = -60.0f;
	const float MENU_TOP_Y = -80.0f;
	const float MENU_SPACE_Y = 70.0f;//項目どうしの間隔
	const float CURSOR_X = -110.0f;
	const Vector3 SELECT_COLOR = { 1.0f, 1.0f, 1.0f };//選んでいる項目
	const Vector3 UNSELECT_COLOR = { 0.4f, 0.4f, 0.4f };//選んでいない項目

	//スティック
	const float STICK_ON = 0.5f;//これ以上倒したら1つ動く
	const float STICK_OFF = 0.3f;//これ以下に戻したら、次また動ける

	const float GAME_OVER_BGM_VOLUME = 0.8f;//ゲームオーバーのBGMの大きさ

	//0.0~1.0に収める
	float Clamp01(float value) {
		if (value < 0.0f) { return 0.0f; }
		if (value > 1.0f) { return 1.0f; }
		return value;
	}

	//文字の色をセットする（アルファだけ下げても薄くならないので、色にもアルファをかける）
	void SetFontColor(FontRender& font, const Vector3& color, float alpha) {
		font.SetColor(color.x * alpha, color.y * alpha, color.z * alpha, alpha);
	}
}

bool GameOver::Start() {
	//真っ黒な背景（白い画像に黒をかける）
	m_background.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_background.SetMulColor(Vector4(0.0f, 0.0f, 0.0f, 1.0f));
	m_background.Update();

	m_gameOverText.SetText(L"GAME OVER");
	m_gameOverText.SetScale(TEXT_SCALE);

	for (int i = 0;i < enMenu_Num;i++) {
		m_menuText[i].SetText(MENU_NAMES[i]);
		m_menuText[i].SetPosition(MENU_X, MENU_TOP_Y - MENU_SPACE_Y * i, 0.0f);
	}
	m_cursorText.SetText(L">");

	//黒い画面になったところで、ゲームオーバーのBGMを鳴らす
	m_bgm.Play(enSE_BgmGameOver, GAME_OVER_BGM_VOLUME);

	UpdateText();
	return true;
}

void GameOver::Update() {
	float dt = g_gameTime->GetFrameDeltaTime();
	m_timer += dt;

	//決定したあとは、少し点滅させてから画面を変える
	if (m_isDecided) {
		m_decideTimer += dt;
		if (m_decideTimer >= DECIDE_TIME) {
			if (m_selectNo == enMenu_Retry) {
				NewGO<Game>(0, "game");
			}
			else {
				NewGO<Title>(0, "title");
			}
			DeleteGO(this);
			return;
		}
		UpdateText();
		return;
	}

	//選択肢が出きるまでは、ボタンを何も受け付けない
	if (m_timer >= INPUT_START_TIME) {
		//Aを押しっぱなしのまま来ても決定されないように、一度離すのを待つ
		if (!g_pad[0]->IsPress(enButtonA)) {
			m_isButtonReleased = true;
		}

		UpdateSelect();

		//決定はAだけ（Bはダッシュのボタンなので使わない）
		if (m_isButtonReleased && g_pad[0]->IsTrigger(enButtonA)) {
			m_isDecided = true;
		}
	}

	UpdateText();
}

void GameOver::UpdateSelect() {
	//スティックは1回倒すごとに1つだけ動かす
	float stickY = g_pad[0]->GetLStickYF();
	bool isUp = g_pad[0]->IsTrigger(enButtonUp);
	bool isDown = g_pad[0]->IsTrigger(enButtonDown);
	if (m_isStickNeutral) {
		if (stickY > STICK_ON) {
			isUp = true;
			m_isStickNeutral = false;
		}
		if (stickY < -STICK_ON) {
			isDown = true;
			m_isStickNeutral = false;
		}
	}
	else if (fabsf(stickY) < STICK_OFF) {
		m_isStickNeutral = true;
	}

	if (isUp && m_selectNo > 0) {
		m_selectNo--;
	}
	if (isDown && m_selectNo < enMenu_Num - 1) {
		m_selectNo++;
	}
}

void GameOver::UpdateText() {
	//GAME OVER：ゆっくり濃くなりながら、少し上に浮かぶ
	float textRate = Clamp01((m_timer - WAIT_TIME) / TEXT_FADE_TIME);
	float textAlpha = textRate * textRate;//最初はゆっくり、だんだん濃く
	float riseRate = 1.0f - (1.0f - textRate) * (1.0f - textRate);//最初は速く、最後はゆっくり止まる
	float textY = TEXT_START_Y + (TEXT_END_Y - TEXT_START_Y) * riseRate;
	m_gameOverText.SetPosition(TEXT_X, textY, 0.0f);
	SetFontColor(m_gameOverText, TEXT_COLOR, textAlpha);

	//選択肢：GAME OVERが出きったあとに出てくる
	float menuAlpha = Clamp01((m_timer - MENU_FADE_START) / MENU_FADE_TIME);
	for (int i = 0;i < enMenu_Num;i++) {
		float alpha = menuAlpha;
		Vector3 color = UNSELECT_COLOR;
		if (i == m_selectNo) {
			color = SELECT_COLOR;
			//決定した項目は点滅させる
			if (m_isDecided && sinf(m_decideTimer * DECIDE_BLINK_SPEED) < 0.0f) {
				alpha = 0.2f;
			}
		}
		SetFontColor(m_menuText[i], color, alpha);
	}

	//カーソルは選んでいる項目の横に置く
	m_cursorText.SetPosition(CURSOR_X, MENU_TOP_Y - MENU_SPACE_Y * m_selectNo, 0.0f);
	SetFontColor(m_cursorText, SELECT_COLOR, menuAlpha);
}

void GameOver::Render(RenderContext& rc) {
	m_background.Draw(rc);
	m_gameOverText.Draw(rc);
	for (int i = 0;i < enMenu_Num;i++) {
		m_menuText[i].Draw(rc);
	}
	m_cursorText.Draw(rc);
}
