#pragma once

//ゲームクリア。
class GameClear : public IGameObject
{
public:
    GameClear();
    ~GameClear();
    bool Start();//初期化
    void Update();//更新処理
    void Render(RenderContext& rc);//描画処理
    bool m_isGameClear = false;
private:
    SpriteRender spriteRender;

};