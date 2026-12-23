#pragma once
#include "sound/SoundSource.h"
#include "nature/SkyCube.h"
#include "graphics/RenderingEngine.h"
class BackGround;
class GameCamera;
class BulletManager;
class BatteryManager;
class Generator;

//タイトル。
class Title : public IGameObject
{
public:
	Title();
	~Title(); 
	bool Start();
	void Update();
	void Render(RenderContext& rc);

	SpriteRender spriteRender;
	SoundSource* titleBGM = nullptr;	//タイトルのBGM。
private:
	BackGround* m_background = nullptr;
	GameCamera* m_camera = nullptr;
	SkyCube* m_skyCube = nullptr;
	BulletManager* m_bulletManager = nullptr;
	BatteryManager* m_batteryManager = nullptr;
	Generator* m_generator = nullptr;
};