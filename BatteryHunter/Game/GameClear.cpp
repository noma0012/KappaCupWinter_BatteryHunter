#include "stdafx.h"
#include "GameClear.h"
#include "Title.h"
#include "sound/SoundSource.h"
#include "sound/SoundEngine.h"

GameClear::GameClear()
{

}

GameClear::~GameClear()
{

}
bool GameClear::Start()
{
    //ゲームクリア画面読み込み
    if (m_isGameClear)
    {
        spriteRender.Init("Assets/sprite/GameClear.DDS", 1920.0f, 1080.0f);

        //勝利音を読み込む。26番までは使用済みなので、27番にする。
        g_soundEngine->ResistWaveFileBank(27, "Assets/sound/audiostock_885265.wav");
        //勝利音を鳴らす(ワンショット)。
        SoundSource* winSound = NewGO<SoundSource>(0);
        winSound->Init(27);
        winSound->SetVolume(0.5f);
        winSound->Play(false);
    }
    //ゲームオーバー画面読み込み
    else
    {
        spriteRender.Init("Assets/sprite/GameOver.DDS", 1920.0f, 1080.0f);

        //敗北音を読み込む。28番にする。
        g_soundEngine->ResistWaveFileBank(28, "Assets/sound/audiostock_327307.wav");
        //敗北音を鳴らす(ワンショット)。
        SoundSource* loseSound = NewGO<SoundSource>(0);
        loseSound->Init(28);
        loseSound->SetVolume(0.5f);
        loseSound->Play(false);
    }
    return true;
}
//更新処理。
void GameClear::Update()
{
    //Aボタンが押されたら。
    if (g_pad[0]->IsTrigger(enButtonA))
    {
        //タイトルのオブジェクトをつくる。
        NewGO<Title>(0, "title");
        //自身を削除する。
        DeleteGO(this);
    }
}

//描画処理。
void GameClear::Render(RenderContext& rc)
{
    spriteRender.Draw(rc);
}