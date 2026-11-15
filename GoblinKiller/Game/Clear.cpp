#include "stdafx.h"
#include "Clear.h"
#include "Title.h"

bool Clear::Start() {
	m_background.Init("Assets/sprite/hpbar.dds", 1920.0f, 1080.0f);
	m_clearText.SetText(L"GAME CLEAR");
	//文字は左上が基準なので、幅の半分だけ左、高さの半分だけ上にずらして中央にする
	//（GAME CLEARの幅225×拡大2.5、高さ36×2.5）
	m_clearText.SetPosition(-281.0f, 196.0f, 0.0f);
	m_clearText.SetScale(2.5f);
	m_clearText.SetColor(0.0f, 0.0f, 0.0f, 1.0f);
	m_pressText.SetText(L"PRESS A TO TITLE");
	m_pressText.SetPosition(-178.0f, -132.0f, 0.0f);//幅357、高さ37
	m_pressText.SetColor(0.0f, 0.0f, 0.0f, 1.0f);
	return true;
}

void Clear::Update() {
	if (g_pad[0]->IsTrigger(enButtonA)) {
		NewGO<Title>(0, "title");
		DeleteGO(this);
	}
}

void Clear::Render(RenderContext& rc) {
	m_background.Draw(rc);
	m_clearText.Draw(rc);
	m_pressText.Draw(rc);
}