#pragma once
class Title: public IGameObject
{
private:
	SpriteRender m_background;
	FontRender m_titleText;
	FontRender m_pressText;

public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc);
};

