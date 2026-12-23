#include "stdafx.h"
#include "Title.h"
#include "Game.h"
#include "sound/SoundEngine.h"
#include "BackGround.h"
#include "GameCamera.h"
#include "nature/SkyCube.h"
#include "graphics/RenderingEngine.h"
#include "BulletManager.h"
#include "BatteryManager.h"
#include "Generator.h"

bool Title::Start()
{
	//既存のスカイキューブを削除
	DeleteGO(m_skyCube);
	//空
	m_skyCube = NewGO<SkyCube>(0, "skycube");
	m_skyCube->SetLuminance(0.5f);
	m_skyCube->SetType(enSkyCubeType_Night);

	//ライト
	g_renderingEngine->SetDirectionLight(0, g_vec3Zero, g_vec3Zero);

	m_background = NewGO<BackGround>(0, "background");
	m_camera = NewGO<GameCamera>(0, "gamecamera");
	m_camera->SetTitleMode(true);
	m_bulletManager = NewGO<BulletManager>(0, "bulletManager");
	m_batteryManager = NewGO<BatteryManager>(0, "batteryManager");
	m_generator = NewGO<Generator>(0, "generator");

	spriteRender.Init("Assets/sprite/Title.DDS",900.0f,400.0f);
	spriteRender.SetPosition({ -500.0f,300.0f,0.0f });

	//タイトルのBGMを読み込む。
	g_soundEngine->ResistWaveFileBank(10, "Assets/sound/audiostock_143571.wav");
	//タイトルのBGMを再生する(ループ)。
	titleBGM = NewGO<SoundSource>(0);
	titleBGM->Init(10);
	titleBGM->Play(true);

	return true;
}
Title::Title()
{
	//タイトル画面(仮)
	//spriteRender.Init("Assets/sprite/title001.dds", 1920.0f, 1080.0f);

	//タイトルのBGMを読み込む。
	//g_soundEngine->ResistWaveFileBank(0, "Assets/sound/titlebgm.wav");
	//タイトルのBGMを再生する。
	//titleBGM = NewGO<SoundSource>(0);
	//titleBGM->Init(0);
	//titleBGM->Play(true);
}

Title::~Title()
{
	//タイトルのBGMを削除する(再生も止まる)。
	if (titleBGM != nullptr) {
		DeleteGO(titleBGM);
		titleBGM = nullptr;
	}

	//引き継いでいない場合だけ削除する
	if (m_background != nullptr) {
		DeleteGO(m_background);
	}
	if (m_camera != nullptr) {
		DeleteGO(m_camera);
	}
	if (m_skyCube != nullptr) {
		DeleteGO(m_skyCube);
	}
	if (m_bulletManager != nullptr) { DeleteGO(m_bulletManager); }
	if (m_batteryManager != nullptr) { DeleteGO(m_batteryManager); }
	if (m_generator != nullptr) { DeleteGO(m_generator); }
}

void Title::Update()
{
	if (g_pad[0]->IsTrigger(enButtonA))
	{
		//タイトル用の回転を止めて通常カメラに戻す
		m_camera->SetTitleMode(false);

		//ステージとカメラをGameに渡す
		Game* game = NewGO<Game>(0, "game");
		game->SetBackGround(m_background);
		game->SetCamera(m_camera);

		//渡したので、Title側では消さない
		m_background = nullptr;
		m_camera = nullptr;
		game->SetSkyCube(m_skyCube);
		m_skyCube = nullptr;
		game->SetBulletManager(m_bulletManager);
		game->SetBatteryManager(m_batteryManager);
		game->SetGenerator(m_generator);
		m_bulletManager = nullptr;
		m_batteryManager = nullptr;
		m_generator = nullptr;

		DeleteGO(this);
	}
	spriteRender.Update();
}

void Title::Render(RenderContext& rc)
{
	spriteRender.Draw(rc);
}