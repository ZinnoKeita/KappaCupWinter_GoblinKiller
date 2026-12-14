#pragma once
#include <vector>
#include <memory>

//洞窟の明るさと明かりの設定（ゲームとタイトルで同じ見た目にするため、まとめておく）
namespace CaveLighting {
	//環境光などをセットして、結晶の明かりをlightsに作る
	//（lightsを持っているオブジェクトが消えると、明かりも一緒に消える）
	void Init(std::vector<std::unique_ptr<PointLight>>& lights);
}

