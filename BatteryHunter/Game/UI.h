#pragma once
#include "Gauge.h"
#include "TextPopupManager.h"
using namespace std::chrono;

class Player;
class Game;
class Generator;
class UnitManager;

class UI : public IGameObject
{
public:
    //UI種類
    enum UITopic {
        Time,      //時間
        PlayerPos, //プレイヤー位置座標
        PlayerBattery,//プレイヤー電力残量
        MaxUI
    };
    //UIゲージ用バッテリー
    enum UIBattery {
        Player_Gauge,
        Boss_Gauge,
        Generator_Gauge,
        Max_Gauge
    };
    //UI装飾
    enum UIframe {
        Time_frame,
        Gauge_frame,
        Background_frame,
        Max_frame
    };
    UI();
    ~UI();
    //更新管理
    void Update();
    //その他更新管理
    void SetTime();
    void SetPlayerPos();
    void SetBattery();
    //その他
    void SetGame(Game* g);
    void Render(RenderContext& rc);//描画
    bool Finished;//終了状態

public:
    //ダメージ表示
    void CreateDamagePopup(int damage, const Vector3& pos);
    //回復表示
    void CreateHealPopup(int Heal, const Vector3& pos);
private:
    steady_clock::time_point startTime;//開始時間
    int remain;//現在の時間
    wchar_t buffer[MaxUI][32];// 表示用
    //フォント描画（既存のクラス）48px
    FontRender font[MaxUI];
    FontRender Line[3];
    //画像描画
    SpriteRender frame[Max_frame];
    //インスタンス
    Player* player;
    Game* game;

    Gauge Gauge[Max_Gauge];

    // ポップアップ管理
    TextPopupManager m_textPopupManager;

    Generator* generator = nullptr;
    UnitManager* unitManager = nullptr;

    float bossBatteryRate = 1.0f;   //ボスの残量の割合(0〜1)
};
