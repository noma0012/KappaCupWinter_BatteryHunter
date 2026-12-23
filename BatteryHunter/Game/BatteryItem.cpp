#include "stdafx.h"
#include "BatteryItem.h"
#include "Player.h"
#include "UI.h"
#include "sound/SoundSource.h"
#include "sound/SoundEngine.h"

//バッテリーを管理するクラス
BatteryItem::BatteryItem() 
{
	modelRender.SetRaytracingWorld(false);
	coreModelRender.SetRaytracingWorld(false);

	player = FindGO<Player>("player");
	ui = FindGO<UI>("ui");
}

BatteryItem::~BatteryItem()
{

}
ModelRender& BatteryItem::CurrentModel()
{
	return (batteryType == BatteryType::core) ? coreModelRender : modelRender;
}

void BatteryItem::SetPosition(const Vector3& pos)
{
	position = pos;
	modelRender.SetPosition(position);
	coreModelRender.SetPosition(position);
}
void BatteryItem::SetRotation(const Quaternion& rot)
{
	rotation = rot;
	modelRender.SetRotation(rotation);
	coreModelRender.SetRotation(rotation);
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
		//取得音を鳴らす(ワンショット)。
		SoundSource* getSound = NewGO<SoundSource>(0);
		getSound->Init(32);
		getSound->SetVolume(0.5f);
		getSound->Play(false);
		//非表示化
		SetActive(false);
		return;
	}

	CurrentModel().Update();
}
void BatteryItem::SetActive(bool flag)
{
	m_isActive = flag;
	if (!flag)
	{
		position = Vector3(0.0f, -10000.0f, 0.0f);
		modelRender.SetPosition(position);
		coreModelRender.SetPosition(position);
		//初期化済みのモデルだけ更新する
		if (m_normalInited) { modelRender.Update(); }
		if (m_coreInited) { coreModelRender.Update(); }
	}
}
void BatteryItem::SetType(BatteryType type)
{
	batteryType = type;
	//モデルは種類ごとに最初の1回だけ読み込む
	switch (batteryType)
	{
	case BatteryType::normal:
		if (!m_normalInited)
		{
			modelRender.Init("Assets/modelData/Battery/normal_battery.tkm");
			m_normalInited = true;
		}
		break;
	case BatteryType::core:
		if (!m_coreInited)
		{
			coreModelRender.Init("Assets/modelData/Battery/core_battery.tkm");
			m_coreInited = true;
		}
		break;
	}
}
void BatteryItem::Render(RenderContext& rc)
{
	if (!m_isActive)
	{
		return;
	}
	CurrentModel().Draw(rc);
}