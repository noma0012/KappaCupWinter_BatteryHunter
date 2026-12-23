#pragma once

#include "Level3DRender/LevelRender.h"
#include "UnitManager.h"
#include "nature/SkyCube.h"
#include "graphics/RenderingEngine.h"
#include "sound/SoundSource.h"

using namespace std;

class Player;
class BackGround;
class GameCamera;
class GameClear;
class UI;
class UnitManager;
class Generator;
class BulletManager;
class BatteryManager;
class EscapePoint;

class Game : public IGameObject
{
public:
	Game();
	~Game();
	bool Start();
	void Update();
	void Render(RenderContext& rc);
	void SetUnit(Type type, float x, float y, float z);
	void RemoveUnit(Unit* unit);
	//空生成
	void InitSky();
	
public:
	//タイトルで作成したオブジェクトの引継ぎ
	void SetBackGround(BackGround* bg) { background_Ins = bg; }
	void SetCamera(GameCamera* camera) { camera_Ins = camera; }
	void SetSkyCube(SkyCube* sky) { m_skyCube = sky; }
	void SetBulletManager(BulletManager* m) { bulletManager_Ins = m; }
	void SetBatteryManager(BatteryManager* m) { batteryManager_Ins = m; }
	void SetGenerator(Generator* g) { generator_Ins = g; }
private:
	//nullptrで初期化しておく(引き継ぎ有無の判定に使う)
	BackGround* background_Ins = nullptr;
	GameCamera* camera_Ins = nullptr;
	BulletManager* bulletManager_Ins = nullptr;
	BatteryManager* batteryManager_Ins = nullptr;
private:

	ModelRender m_modelRender;
	Vector3 m_pos;
	//ゲームのBGM
	SoundSource* m_gameBGM = nullptr;

	//インスタンス
	Player*     player_Ins;
	UI*         ui_Ins;
	GameClear* gameclear_Ins;
	UnitManager* unitManager_Ins;
	Generator* generator_Ins;
	EscapePoint* escapePoint_Ins = nullptr;
	//スカイキューブ
	SkyCube* m_skyCube = nullptr;
};

