#pragma once

//エフェクト用のモデル
//ライトの影響を受けず、加算合成（色を足す）で描くので、暗い洞窟でも光って見える
//模様のテクスチャは白なので、色はSetColorで付ける
class EffectModel
{
public:
	void Init(const char* tkmFilePath);

	void SetPosition(const Vector3& pos) { m_model.SetPosition(pos); }
	void SetRotation(const Quaternion& rot) { m_model.SetRotation(rot); }
	void SetScale(float x, float y, float z) { m_model.SetScale(x, y, z); }
	void SetScale(float scale) { m_model.SetScale(scale, scale, scale); }

	//色（rgbは1より大きくすると明るく光る）と濃さ（0で見えない、1でそのまま）
	void SetColor(const Vector3& color, float alpha) {
		m_effectCB.color = Vector4(color.x, color.y, color.z, alpha);
	}
	//模様をずらす量（毎フレーム増やすと模様が流れて見える）
	void SetUVOffset(float u, float v) {
		m_effectCB.uvOffset.x = u;
		m_effectCB.uvOffset.y = v;
	}

	void Update() { m_model.Update(); }
	void Draw(RenderContext& rc) { m_model.Draw(rc); }

private:
	//シェーダーに送るデータ（effectModel.fx の EffectCb と同じ並び）
	struct SEffectCB {
		Vector4 color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
		Vector4 uvOffset = Vector4(0.0f, 0.0f, 0.0f, 0.0f);
	};
	SEffectCB m_effectCB;
	ModelRender m_model;
};
