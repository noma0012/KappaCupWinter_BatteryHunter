#include "stdafx.h"
#include "GameCamera.h"
#include "Player.h"
#include "BackGround.h"

//カメラを管理するクラス
GameCamera::GameCamera()
{
}


GameCamera::~GameCamera()
{
}
bool GameCamera::Start()
{
	//プレイヤーのインスタンスを探す。
	m_player = FindGO<Player>("player");

	//タイトルモードのときはPlayerがいないので、Player依存の初期化をしない
	if (m_player != nullptr) {
		//注視点から視点までのベクトルを設定。
		m_toCameraPos.Set(0.0f, 125.0f, -250.0f);
		//初期カメラ位置変更
		Vector3 forward =
			m_player->GetForward();

		m_toCameraPos =
		{
			-forward.x * 250.0f,
			 125.0f,
			-forward.z * 250.0f
		};
	}


	//カメラのニアクリップとファークリップを設定する。
	g_camera3D->SetNear(1.0f);
	g_camera3D->SetFar(25000.0f);

	//ばねカメラの初期化。
	m_springCamera.Init(
		*g_camera3D,	//ばねカメラの処理を行うカメラ
		1000.0f,		//カメラの移動速度の最大値
		true,			//地形とのあたり判定を取るか
		5.0f			//カメラの球体コリジョンの半径
	);
	m_springInited = true;

	return true;
}
void GameCamera::Update()
{
	if (m_isTitleMode) {
		UpdateTitleCamera();
		return;		//通常のカメラ処理は行わない
	}
	//Playerを引き継ぎ後に取得し直す
	if (m_player == nullptr) {
		m_player = FindGO<Player>("player");
		if (m_player == nullptr) {
			return;		//まだPlayerがいない
		}
		//ここで、Start()で飛ばしたPlayer依存の初期化を行う
		//注視点から視点までのベクトルを設定。
		m_toCameraPos.Set(0.0f, 125.0f, -250.0f);
		//初期カメラ位置変更
		Vector3 forward =
			m_player->GetForward();

		m_toCameraPos =
		{
			-forward.x * 250.0f,
			 125.0f,
			-forward.z * 250.0f
		};
	}
	//カメラを更新。
	//注視点を計算する。
	Vector3 target = m_player->GetPosition();
	//プレイヤの足元からちょっと上を注視点とする。
	target.y += 80.0f;

	Vector3 toCameraPosOld = m_toCameraPos;
	//パッドの入力を使ってカメラを回す。
	float x = g_pad[0]->GetRStickXF();
	float y = g_pad[0]->GetRStickYF();
	//Y軸周りの回転
	Quaternion qRot;
	qRot.SetRotationDeg(Vector3::AxisY, 1.3f * x);
	qRot.Apply(m_toCameraPos);
	//X軸周りの回転。
	Vector3 axisX;
	axisX.Cross(Vector3::AxisY, m_toCameraPos);
	axisX.Normalize();
	qRot.SetRotationDeg(axisX, 1.3f * y);
	qRot.Apply(m_toCameraPos);
	//カメラの回転の上限をチェックする。
	//注視点から視点までのベクトルを正規化する。
	//正規化すると、ベクトルの大きさが１になる。
	//大きさが１になるということは、ベクトルから強さがなくなり、方向のみの情報となるということ。
	Vector3 toPosDir = m_toCameraPos;
	toPosDir.Normalize();
	if (toPosDir.y < -0.2f) {
		//カメラが上向きすぎ。
		m_toCameraPos = toCameraPosOld;
	}
	else if (toPosDir.y > 0.9f) {
		//カメラが下向きすぎ。
		m_toCameraPos = toCameraPosOld;
	}

	//視点を計算する。
	Vector3 pos = target + m_toCameraPos;

	//ばねカメラに注視点と視点を設定する。
	m_springCamera.SetPosition(pos);
	m_springCamera.SetTarget(target);

	//ばねカメラを更新する。
	m_springCamera.Update();
}
//タイトル用カメラ
void GameCamera::UpdateTitleCamera()
{
	//BackGroundを探す(最初の1回だけ)
	if (m_background == nullptr) {
		m_background = FindGO<BackGround>("background");
	}
	bool isInside = (m_background != nullptr) && m_background->IsInside();

	//内外に合わせて設定を選ぶ
	float   radius = isInside ? m_radiusInside : m_radiusOutside;
	float   height = isInside ? m_heightInside : m_heightOutside;
	Vector3 center = isInside ? m_centerInside : m_centerOutside;

	m_angle += m_rotSpeed * g_gameTime->GetFrameDeltaTime();

	Vector3 pos;
	pos.x = center.x + radius * cosf(m_angle);
	pos.y = height;
	pos.z = center.z + radius * sinf(m_angle);

	g_camera3D->SetPosition(pos);
	g_camera3D->SetTarget(center);
	g_camera3D->Update();
}