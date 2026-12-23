#pragma once
#include "BatteryManager.h"

class Player;
class UI;

class BatteryItem:public IGameObject
{
public:
	BatteryItem();
	~BatteryItem();

	void SetPosition(const Vector3& pos);
	void SetRotation(const Quaternion& rot);
	void SetActive(bool flag);
	bool IsActive() const { return m_isActive; }
	void SetType(BatteryType type);
private:
	void Update();
	void Render(RenderContext& rc);

	ModelRender modelRender;       //通常バッテリー
	ModelRender coreModelRender;   //コアバッテリー
	bool m_normalInited = false;   //通常モデルを初期化済みか
	bool m_coreInited = false;     //コアモデルを初期化済みか
	ModelRender& CurrentModel();   //今の種類のモデル

	Vector3 position;
	Quaternion rotation;
	
	float radius = 30.0f;

	bool m_isActive = false;

	BatteryType batteryType=BatteryType::normal;

	Player* player = nullptr;
	UI* ui = nullptr;
};

