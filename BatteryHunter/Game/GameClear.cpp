#include "stdafx.h"
#include "GameClear.h"
#include "Title.h"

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
    }
    //ゲームオーバー画面読み込み
    else
    {
        spriteRender.Init("Assets/sprite/GameOver.DDS", 1920.0f, 1080.0f);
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