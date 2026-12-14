#pragma once
#include "camera/SpringCamera.h"
class Player;
class BackGround;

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
	//タイトル用回転モード
	void SetTitleMode(bool isTitle) { m_isTitleMode = isTitle; }
private:
	void UpdateTitleCamera();	//タイトル用:円周上を回る

	bool        m_isTitleMode = false;
	BackGround* m_background = nullptr;	//内外の判定に使う
	float       m_angle = 0.0f;		    //現在の角度(ラジアン)
	float       m_rotSpeed = 0.2f;		//回転速度(ラジアン/秒)

	//外側用
	float   m_radiusOutside = 6000.0f;				//円の半径
	float   m_heightOutside = 3000.0f;				//視点の高さ
	Vector3 m_centerOutside = Vector3::Zero;		//注視点

	//内側用(仮の値。見ながら調整してください)
	float   m_radiusInside = 4000.0f;				//円の半径(部屋の壁より内側)
	float   m_heightInside = 1500.0f;				//視点の高さ(天井4000より下)
	Vector3 m_centerInside = Vector3(0.0f, 1500.0f, 0.0f);	//注視点(少し上を見る)

	SpringCamera m_springCamera;	//ばねカメラ
	bool m_springInited = false;	//ばねカメラを初期化済みか
};
