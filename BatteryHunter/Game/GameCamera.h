#pragma once

class Player;
//ゲーム中のカメラを制御する。
class GameCamera : public IGameObject
{
public:
	GameCamera();
	~GameCamera();
	bool Start() override;
	void Update();
	Player* m_player;	//プレイヤー。
	Vector3 m_toCameraPos;	//注視点から視点に向かうベクトル。
public:
	//タイトル用回転モード
	void SetTitleMode(bool isTitle) { m_isTitleMode = isTitle; }

private:
	void UpdateTitleCamera();	//タイトル用:円周上を回る

	bool    m_isTitleMode = false;
	float   m_angle = 0.0f;			//現在の角度(ラジアン)
	float   m_radius = 6000.0f;		//円の半径
	float   m_height = 3000.0f;		//視点の高さ
	float   m_rotSpeed = 0.2f;			//回転速度(ラジアン/秒)
	Vector3 m_center = Vector3::Zero;	//ステージ中心
};
