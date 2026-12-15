#include "stdafx.h"
#include "BulletManager.h"

BulletManager::BulletManager()
{
	//弾ごとに種類を決めて、その種類のモデルを読み込む
	for (int i = 0; i < MAX_BULLET; i++)
	{
		Player::BulletType type = Player::BulletType::Normal;
		if (i >= MAX_NORMAL + MAX_EMP) { type = Player::BulletType::Drain; }
		else if (i >= MAX_NORMAL) { type = Player::BulletType::EMP; }
		m_bullets[i].Init(type);
	}
}
BulletManager::~BulletManager()
{

}
//更新処理
void BulletManager::Update()
{
	//発射タイマー更新
	if (m_shotTimer > 0.0f)
	{
		m_shotTimer -=
			g_gameTime->GetFrameDeltaTime();
	}
	//弾更新
	for (int i = 0; i < MAX_BULLET; i++) 
	{
		if (m_bullets[i].IsActive())
		{
			m_bullets[i].Update();
		}
	}
}
//描画処理
void BulletManager::Render(RenderContext& rc)
{
	for (int i = 0; i < MAX_BULLET; i++)
	{
		if (m_bullets[i].IsActive())
		{
			m_bullets[i].Render(rc);
		}
	}
}
//発射
bool BulletManager::Fire(
	const Vector3& pos,
	const Vector3& dir,
	Player::BulletType type
)
{
	//発射間隔中(クールタイム)
	if (m_shotTimer > 0.0f)
	{
		return false;
	}

	//この種類の弾の範囲だけ探す
	int begin = 0;
	int end = MAX_NORMAL;
	float interval = 0.15f;
	switch (type)
	{
	case Player::BulletType::Normal:
		begin = 0;
		end = MAX_NORMAL;
		interval = 0.15f;
		break;
	case Player::BulletType::EMP:
		begin = MAX_NORMAL;
		end = MAX_NORMAL + MAX_EMP;
		interval = 1.0f;
		break;
	case Player::BulletType::Drain:
		begin = MAX_NORMAL + MAX_EMP;
		end = MAX_BULLET;
		interval = 0.5f;
		break;
	default:
		return false;
	}

	//空きを探す
	for (int i = begin; i < end; i++)
	{
		if (!m_bullets[i].IsActive())
		{
			m_bullets[i].Fire(pos, dir, type);
			//撃てたときだけクールタイムを開始する
			m_shotTimer = interval;
			return true;
		}
	}
	return false;
}