#pragma once
#include "Bullet.h"
//弾管理クラス
class BulletManager:public IGameObject
{
public:
	//種類ごとの最大弾数
	static const int MAX_NORMAL = 40;
	static const int MAX_EMP = 10;
	static const int MAX_DRAIN = 20;
	//最大弾数(合計70)
	static const int MAX_BULLET = MAX_NORMAL + MAX_EMP + MAX_DRAIN;
public:
	BulletManager();
	~BulletManager();
	void Update();
	void Render(RenderContext& rc);
	///━━━━━━━━━━━━━━━
	/// 発射
	/// 
	/// 空いている弾を探して
	/// 発射する関数
	///━━━━━━━━━━━━━━━
	bool Fire(
		const Vector3& pos,
		const Vector3& dir,
		Player::BulletType type
	);
private:
	//弾配列
	Bullet m_bullets[MAX_BULLET];
	//発射間隔タイマー
	float m_shotTimer = 0.0f;
};

