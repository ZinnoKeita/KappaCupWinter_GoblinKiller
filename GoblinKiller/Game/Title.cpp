#include "stdafx.h"
#include "Title.h"
#include "Game.h"

bool Title::Start() {
	m_background.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_titleText.SetText(L"GOBLIN KILLER");
	//文字は左上が基準なので、幅の半分だけ左、高さの半分だけ上にずらして中央にする
	//（GOBLIN KILLERの幅291×拡大2.5、高さ37×2.5）
	m_titleText.SetPosition(-364.0f, 196.0f, 0.0f);
	m_titleText.SetScale(2.5f);
	m_titleText.SetColor(0.0f, 0.0f, 0.0f, 1.0f);
	m_pressText.SetText(L"PRESS A");
	m_pressText.SetPosition(-80.0f, -132.0f, 0.0f);//幅160、高さ36
	m_pressText.SetColor(0.0f, 0.0f, 0.0f, 1.0f);
	return true;
}

void Title::Update() {
	if (g_pad[0]->IsTrigger(enButtonA)) {
		NewGO<Game>(0, "game");
		DeleteGO(this);
	}
}

void Title::Render(RenderContext& rc) {
	m_background.Draw(rc);
	m_titleText.Draw(rc);
	m_pressText.Draw(rc);
}