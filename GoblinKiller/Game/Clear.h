#pragma once
class Clear:public IGameObject
{
private:
	SpriteRender m_background;
	FontRender m_clearText;
	FontRender m_pressText;

public:
	bool Start()override;
	void Update()override;
	void Render(RenderContext& rc);
};

