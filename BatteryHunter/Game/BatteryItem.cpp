#include "stdafx.h"
#include "BatteryItem.h"
#include "Player.h"
#include "UI.h"

//バッテリーを管理するクラス
BatteryItem::BatteryItem() 
{
	modelRender.SetRaytracingWorld(false);

	player = FindGO<Player>("player");
	ui = FindGO<UI>("ui");
}

BatteryItem::~BatteryItem()
{

}
void BatteryItem::SetPosition(const Vector3& pos)
{
	position = pos;
	modelRender.SetPosition(position);
}
void BatteryItem::SetRotation(const Quaternion& rot)
{
	rotation = rot;
	modelRender.SetRotation(rotation);
}
void BatteryItem::Update()
{
	if (!m_isActive) { return; }
	if (player == nullptr) 
	{
		player = FindGO<Player>("player");
		return;
	}
	if (ui == nullptr)
	{
		ui = FindGO<UI>("ui");
		return;
	}
	//プレイヤーとの距離
	Vector3 diff = player->GetPosition() - position;
	float distanceSq = diff.LengthSq();
	float limit = radius + 30.0f;
	//取得判定
	if (distanceSq < limit * limit)
	{
		if (batteryType == BatteryType::normal)
		{
			//回復
			player->AddBattery(10);
			ui->CreateHealPopup(
				10,
				player->GetPosition()
			);
		}
		else
		{
			//回復量を表示するため、取得前の残量を覚えておく
			float before = player->GetBattery();

			//コア取得(所持フラグON・最大容量200・全回復)
			player->GetCoreBattery();

			//実際に回復した量をポップアップ表示
			int healed = (int)(player->GetBattery() - before);
			if (healed > 0)
			{
				ui->CreateHealPopup(healed, player->GetPosition());
			}
		}
		//非表示化
		SetActive(false);
		return;
	}

	modelRender.Update();
}
void BatteryItem::SetActive(bool flag)
{
	m_isActive = flag;
	if (!flag)
	{
		position = Vector3(0.0f, -10000.0f, 0.0f);
		modelRender.SetPosition(position);
		modelRender.Update();
	}
}
void BatteryItem::SetType(BatteryType type)
{
	batteryType = type;
	//モデル設定
	switch (batteryType)
	{
	case BatteryType::normal:
		//通常バッテリー読み込み
		modelRender.Init("Assets/modelData/Battery/normal_battery.tkm");
		break;
	case BatteryType::core:
		//コアバッテリー読み込み
		modelRender.Init("Assets/modelData/Battery/core_battery.tkm");
		break;
	}
}
void BatteryItem::Render(RenderContext& rc)
{
	if (!m_isActive)
	{
		return;
	}
	modelRender.Draw(rc);
}