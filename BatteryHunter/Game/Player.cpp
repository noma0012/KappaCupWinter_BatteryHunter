#include "stdafx.h"
#include "Player.h"
#include "BulletManager.h"
#include "UI.h"

Player::Player()
{
	//プレイヤーモデルの読み込み(BulletTypeと同じ並び)
	m_modelRenders[(int)BulletType::Normal].Init("Assets/modelData/Unit/player_cube_normal.tkm");
	m_modelRenders[(int)BulletType::EMP].Init("Assets/modelData/Unit/player_cube_emp.tkm");
	m_modelRenders[(int)BulletType::Drain].Init("Assets/modelData/Unit/player_cube_drain.tkm");

	//初期地点設定
	position = { 0.0f,0.0f,3800.0f };
	//初期回転方向設定
	rotation.SetRotationDegY(180.0f);

	//3つとも初期位置・回転を反映
	for (auto& m : m_modelRenders)
	{
		m.SetPosition(position);
		m.SetRotation(rotation);
	}

	//キャラコンを初期化
	characterController.Init(25.0f, 75.0f, position);

	//初期化
	m_playerBattery = 100;
	m_playerBatteryMax = 100;

	m_hasCoreBattery = false;
	m_isEscape = false;
	m_isDead = false;

	ui = FindGO<UI>("ui");
}

Player::~Player()
{

}
//更新処理
void Player::Update()
{
	if (ui == nullptr) { ui = FindGO<UI>("ui"); }

	Move();               //移動処理
	Rotation();           //回転処理

	//バッテリー有り
	if (m_playerBattery > 0)
	{
		//射撃間隔
		if (m_shotTimer > 0.0f){ m_shotTimer -= 1.0f / 60.0f; }
		//弾切り替え
		if (g_pad[0]->IsTrigger(enButtonY)){ NextBullet(); }
		//射撃処理
		Shoot();
	}
	
	//バッテリー切れ
	if (m_playerBattery <= 0) {
		m_playerBattery = 0;
		m_isDead = true;
	}

	//現在の弾に合ったキューブだけ更新
	ModelRender& cube = m_modelRenders[(int)m_bulletType];
	cube.SetPosition(position);
	cube.SetRotation(rotation);
	cube.Update();
}
//移動処理
void Player::Move()
{
	//xzの移動速度を0.0fにする。
	moveSpeed.x = 0.0f;
	moveSpeed.z = 0.0f;

	//左スティックの入力量を取得。
	Vector3 stickL;
	stickL.x = g_pad[0]->GetLStickXF();
	stickL.y = g_pad[0]->GetLStickYF();

	//カメラの前方向と右方向のベクトルを持ってくる。
	Vector3 forward = g_camera3D->GetForward();
	Vector3 right = g_camera3D->GetRight();
	//y方向には移動させない。
	forward.y = 0.0f;
	right.y = 0.0f;

	//左スティックの入力量と120.0fを乗算。
	right *= stickL.x * 300.0f;
	forward *= stickL.y * 300.0f;

	//移動速度にスティックの入力量を加算する。
	moveSpeed += right + forward;

	//スティック入力と地面についていたら
	if ((fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f) && characterController.IsOnGround()) {
		//Bボタンが押されたらダッシュが発動する
		if (g_pad[0]->IsPress(enButtonB)) { moveSpeed.x *= 2.0f; moveSpeed.z *= 2.0f; }
	}

	//地面に付いていたら。
	if (characterController.IsOnGround())
	{
		//重力を無くす。
		moveSpeed.y = 0.0f;
		//Aボタンが押されたら。
		if (g_pad[0]->IsTrigger(enButtonA))
		{
			//ジャンプさせる。
			moveSpeed.y = 240.0f;
		}
	}
	//地面に付いていなかったら。
	else
	{
		//重力を発生させる。
		moveSpeed.y -= 5.0f;
	}

	//キャラクターコントローラーを使って座標を移動させる。
	position = characterController.Execute(moveSpeed, 1.0f / 60.0f);
}
//回転処理
void Player::Rotation()
{
	//xかzの移動速度があったら(スティックの入力があったら)。
	if (fabsf(moveSpeed.x) >= 0.001f || fabsf(moveSpeed.z) >= 0.001f)
	{
		//キャラクターの方向を変える。
		rotation.SetRotationYFromDirectionXZ(moveSpeed);
	}
}
//バッテリー回復
void Player::AddBattery(float value) {
	m_playerBattery += value;
	//回復量がMaxより大きい場合
	if (m_playerBattery > m_playerBatteryMax) {
		m_playerBattery = m_playerBatteryMax;
	}
}
//バッテリー消費
void Player::ConsumeBattery(float value) {
	m_playerBattery -= value;
	//バッテリーが0以下になったら0に調整する
	if (m_playerBattery < 0) {
		m_playerBattery = 0;
	}
}
//バッテリ切れ判定
bool Player::IsBatteryEmpty()const 
{
	return m_playerBattery <= 0;
}
//ダメージ
void Player::Damage(int value) 
{
	//バッテリ消費
	ConsumeBattery(value);
	//UIが無い
	if (ui == nullptr) { return; };
	//ダメージポップ位置
	Vector3 popupPos = position;
	//頭上
	popupPos.y += 120.0f;
	//ダメージポップ生成
	ui->CreateDamagePopup(value, popupPos);
}
//コアバッテリー取得
void Player::GetCoreBattery() 
{
	//取得してない場合終了
	if (m_hasCoreBattery) { return; }
	m_hasCoreBattery = true;
	//最大容量増加
	m_playerBatteryMax = 200;
	//全回復
	m_playerBattery = m_playerBatteryMax;
}
//弾切り替え
void Player::NextBullet()
{
	m_bulletType = (BulletType)(((int)m_bulletType + 1) % (int)BulletType::Count);
}
//射撃
void Player::Shoot()
{
	if (!g_pad[0]->IsPress(enButtonX)) { return; }
	if (m_shotTimer > 0.0f) { return; }

	BulletManager* bulletManager =
		FindGO<BulletManager>("bulletManager");

	if (bulletManager == nullptr) { return; }

	Vector3 forward = GetForward();

	//プレイヤーの右方向(GetForwardと同じ方法で回転を適用)
	Vector3 right = { 1.0f,0.0f,0.0f };
	rotation.Apply(right);

	const float sideOffset = 45.0f;  //左右: 大きいほど左右に離れる
	const float forwardOffset = 30.0f;  //前後: 大きいほど前に出る
	const float aimDistance = 800.0f;  //弾道が交差する距離

	float side = m_isShotRight ? 1.0f : -1.0f;

	//銃口位置
	Vector3 muzzlePos = position;
	muzzlePos += forward * forwardOffset;
	muzzlePos += right * (sideOffset * side);
	muzzlePos.y += 65.0f;//高さ
	
	//正面の一点に向けて撃つ(狙いの中心に当たる)
	Vector3 aimPoint = position + forward * aimDistance;
	aimPoint.y += 40.0f;
	Vector3 shotDir = aimPoint - muzzlePos;
	shotDir.Normalize();

	bool fired = bulletManager->Fire(muzzlePos, shotDir, m_bulletType);
	if (!fired) { return; }

	//左右を入れ替える
	m_isShotRight = !m_isShotRight;

	m_shotTimer = m_shotInterval;

	switch (m_bulletType)
	{
	case Player::BulletType::Normal: ConsumeBattery(0.1f); break;
	case Player::BulletType::EMP:    ConsumeBattery(0.5f); break;
	case Player::BulletType::Drain:  ConsumeBattery(0.3f); break;
	}
}
//前方向取得
Vector3 Player::GetForward() const
{
	Vector3 forward = { 0.0f,0.0f,1.0f };
	rotation.Apply(forward);
	return forward;
}
//描画処理。
void Player::Render(RenderContext& rc)
{
	m_modelRenders[(int)m_bulletType].Draw(rc);
}