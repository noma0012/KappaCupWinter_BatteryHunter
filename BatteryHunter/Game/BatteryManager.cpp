#include "stdafx.h"
#include "BatteryManager.h"
#include "BatteryItem.h"

BatteryManager::BatteryManager()
{
	for (int i = 0; i < POOL_SIZE; i++)
	{
		auto item = NewGO<BatteryItem>( 0,"batteryItem" );
		item->SetActive(false);
		m_pool.push_back(item);
	}
}
BatteryManager::~BatteryManager()
{
	// 管理しているバッテリーをすべて削除
	for (BatteryItem* battery : m_pool)
	{
		if (battery != nullptr)
		{
			DeleteGO(battery);
		}
	}

	// 配列を空にする
	m_pool.clear();
}
void BatteryManager::SpawnBattery(const BatteryType& type, const Vector3& pos, const Quaternion& rot)
{
	for (auto item : m_pool)
	{
		if (item->IsActive())
		{
			continue;
		}
		item->SetType(type);
		item->SetPosition(pos);
		item->SetRotation(rot);
		item->SetActive(true);

		return;
	}
}