#include "stdafx.h"
#include "Bullet.h"
#include "Player.h"
#include "Unit.h"
#include "UnitManager.h"

//弾を管理するクラス

//弾ごとの設定
struct BulletParam
{
	float speed;     //弾速
	float radius;    //当たり判定
	float lifeTime;  //生存時間
	int   damage;    //ダメージ
	float stunTime;  //敵を止める時間(0なら止めない)
	float drainAmount; //敵から吸うバッテリー量(0なら吸わない)
};
static const BulletParam kBulletParams[(int)Player::BulletType::Count] =
{
	//speed  radius life dmg stun drain
	{ 1500.0f, 20.0f, 3.0f, 10, 0.0f, 0.0f }, //通常
	{ 1200.0f, 25.0f, 3.0f,  3, 2.0f, 0.0f }, //EMP
	{ 1500.0f, 20.0f, 3.0f,  5, 0.0f, 3.0f }, //ドレイン
};
//表の行数がBulletTypeの数と合っているかをビルド時に確認
static_assert(sizeof(kBulletParams) / sizeof(kBulletParams[0]) == (int)Player::BulletType::Count,
	"kBulletParamsの数がBulletTypeと合っていません");

Bullet::Bullet()
{

}
Bullet::~Bullet() 
{

}
//種類ごとの初期化(BulletManagerから1回だけ呼ぶ)
void Bullet::Init(Player::BulletType type)
{
	m_bulletType = type;
	switch (type)
	{
	case Player::BulletType::Normal:
		m_modelRender.Init("Assets/modelData/Battery/bullet_normal.tkm"); break;
	case Player::BulletType::EMP:
		m_modelRender.Init("Assets/modelData/Battery/bullet_emp.tkm");    break;
	case Player::BulletType::Drain:
		m_modelRender.Init("Assets/modelData/Battery/bullet_drain.tkm");  break;
	}
	m_unitManager = FindGO<UnitManager>("unitManager");
}
//発射
void Bullet::Fire(
	const Vector3& pos,
	const Vector3& dir,
	Player::BulletType type
) 
{
	m_position = pos;        //初期座標
	//発射方向
	m_direction = dir;
	m_direction.Normalize();

	//進行方向へ回転
	m_rotation.SetRotationYFromDirectionXZ(m_direction);

	m_modelRender.SetRotation(m_rotation);

	m_bulletType = type;     //弾種類
	const BulletParam& p = kBulletParams[(int)type];
	m_speed = p.speed;
	m_radius = p.radius;
	m_lifeTime = p.lifeTime;
	m_isActive = true;       //使用開始
	//座標設定
	m_modelRender.SetPosition(m_position);
}
//更新管理
void Bullet::Update() 
{
	//再取得
	if (m_unitManager == nullptr) { m_unitManager = FindGO<UnitManager>("unitManager"); }

	//無効の場合
	if (!m_isActive) { return; }
	//生存時間(寿命減少)
	m_lifeTime -=
		g_gameTime->GetFrameDeltaTime();
	//寿命切れ
	if (m_lifeTime <= 0.0f)
	{
		m_isActive = false;
		return;
	}
	//前フレームの位置を保存
	Vector3 prevPos = m_position;

	//移動量計算
	m_position += m_direction * m_speed *
		g_gameTime->GetFrameDeltaTime();

	//ユニット当たり判定
	if (m_unitManager)
	{
		//今回動いた線分
		Vector3 seg = m_position - prevPos;
		float segLenSq = seg.LengthSq();

		//検索範囲: 線分の中点から、移動距離の半分+最大の敵半径+弾半径
		const float kMaxUnitRadius = 200.0f; //一番大きい敵(ボス)の半径に合わせる
		Vector3 mid = (prevPos + m_position) * 0.5f;
		float searchRadius = sqrtf(segLenSq) * 0.5f + kMaxUnitRadius + m_radius;

		m_unitManager->GetNearUnits(
			mid,
			searchRadius,
			m_nearUnitsCache,
			16);

		for (auto unit : m_nearUnitsCache)
		{
			Vector3 center = unit->GetPosition();

			//線分上で敵の中心に一番近い点を求める
			float t = 0.0f;
			if (segLenSq > 0.0001f)
			{
				t = (center - prevPos).Dot(seg) / segLenSq;
				if (t < 0.0f) { t = 0.0f; }
				if (t > 1.0f) { t = 1.0f; }
			}
			Vector3 closest = prevPos + seg * t;

			Vector3 diff = center - closest;
			float limit = unit->GetRadius() + m_radius;

			if (diff.LengthSq() < limit * limit)
			{
				const BulletParam& p = kBulletParams[(int)m_bulletType];

				unit->PlayHitEffect(closest, m_direction);

				unit->TakeDamage(p.damage);

				//EMP: 敵を止める
				if (p.stunTime > 0.0f) { unit->Stun(p.stunTime); }

				//ドレイン: 敵のバッテリーを吸って、自分に足す
				if (p.drainAmount > 0.0f)
				{
					float taken = unit->DrainBattery(p.drainAmount);
					if (taken > 0.0f)
					{
						if (m_player == nullptr) { m_player = FindGO<Player>("player"); } //登録名は実際の名前に合わせる
						if (m_player) { m_player->AddBattery(taken); }
					}
				}

				m_isActive = false;
				return;
			}
		}
	}
	
	//座標更新
	m_modelRender.SetPosition(m_position);
	//モデル更新
	m_modelRender.Update();
}
//描画処理
void Bullet::Render(RenderContext& rc)
{
	//無効の場合
	if (!m_isActive) { return; }
	m_modelRender.Draw(rc);
}