#pragma once
#include "UnitManager.h"
#include "sound/SoundSource.h"

using namespace std;

class Player;
class UI;
class Generator;

class Unit : public IGameObject
{
public:
	///--------------------
	///　 コンストラクト
	///--------------------
	Unit();
	~Unit();

	///--------------------
	///　　　 初期化
	///--------------------
	
	/// <summary>
	/// 初期設定
	/// </summary>
	/// <param name="type">ユニットの種類</param>
	/// <param name="x">X座標</param>
	/// <param name="y">Y座標</param>
	/// <param name="z">Z座標</param>
	void SetUp(
		Type type,
		float x,
		float y,
		float z
	);
	///--------------------
	///　　 ダメージ
	///--------------------
	
	/// <summary>
	/// ダメージ処理
	/// </summary>
	void TakeDamage(int damage);

	///--------------------
	///　　　 取得
	///--------------------

	/// <summary>
	/// 種類取得
	/// </summary>
	Type GetType() const
	{
		return type;
	}
	
	/// <summary>
	/// 座標取得
	/// </summary>
	Vector3 GetPosition() const
	{
		return position;
	}

	/// <summary>
	/// 半径取得
	/// </summary>
	float GetRadius() const
	{
		return radius;
	}

	/// <summary>
	/// 状態取得
	/// </summary>
	Status GetStatus() const
	{
		return status;
	}

	/// <summary>
	/// バッテリー取得
	/// </summary>
	float GetBattery() const
	{
		return battery;
	}
	/// <summary>
	/// 回転取得
	/// </summary>
	Quaternion GetRotation()const
	{
		return rotation;
	}
	/// <summary>
	/// バッテリーレベル取得
	/// </summary>
	int GetBatteryLevel()const
	{
		return batteryLevel;
	}
	/// <summary>
	/// 対象設定
	/// </summary>
	void SetTarget(Unit* target)
	{
		this->target = target;
	}
	/// <summary>
	/// 対象取得
	/// </summary>
	Unit* GetTarget()const
	{
		return target;
	}
	/// <summary>
	/// 仕事設定
	/// </summary>
	void SetJob(JobType jobType);
	/// <summary>
	/// EMP: 一定時間行動を止める
	/// </summary>
	void Stun(float time);

	/// <summary>
	/// ドレイン: バッテリーを吸われる(実際に吸えた量を返す)
	/// </summary>
	float DrainBattery(float amount);

	/// <summary>
	/// 気絶中か
	/// </summary>
	bool IsStunned() const
	{
		return stunTimer > 0.0f;
	}
	//電力回復(上限まで)
	void RecoverBattery(float amount);
	//電力消費(足りなければ消費せず false)
	bool UseBattery(float amount);
	void ResetJob();   //仕事・対象を解除
	void StopBeamSound();
	void StopChargeSound();
	//シールド発動中か
	bool IsShieldActive() const;
	//弾が当たった位置にヒットエフェクトを出す
	void PlayHitEffect(const Vector3& bulletPos, const Vector3& bulletDir);
private:
#pragma region 初期化

	//性能初期化
	void InitParameter();

#pragma endregion

#pragma region 更新

	//更新処理
	void Update();

	//通常状態更新
	void UpdateNormal();

	//停止状態更新
	void UpdateStop();

	//重力処理
	void UpdateGravity();

#pragma endregion

#pragma region 移動

	//方向計算
	void Direction();

	//移動処理
	void Move();

	//共通移動処理
	void MoveDirection(
		const Vector3& dir
	);

	//巡回
	void Patrol();

	//追跡
	void Chase();

	//退避
	void Escape();

	//プレイヤー押し出し
	void PushPlayer();

	//ユニット押し出し
	void PushUnit();
#pragma endregion

#pragma region 戦闘

	//攻撃処理
	void Attack();

	//ボス行動更新
	void UpdateBoss();
	//ボス行動リセット
	void ResetBossAction();
	//緊急充電開始/更新/終了
	void StartEmergency();
	void UpdateEmergency();
	void EndEmergency();
	//ビームが当たっているか
	bool IsBeamHit() const;
	//味方がいるか
	bool HasAbsorbTarget() const;
	//ビームの見た目(width=幅, thickness=厚み, y=高さ)
	void ShowBeamVisual(float width, float thickness, float y);
	//ボスの見た目更新
	void UpdateBossEffect();
	//ビームエフェクトの反映(true=再生開始 / false=更新)
	void ApplyBeamEffect(bool isPlay);
#pragma endregion

#pragma region 状態

	//自己修復
	void SelfRepair();

	//ボス判定
	bool IsBoss()const
	{
		return type == Type::Boss;
	}

#pragma endregion

#pragma region 充電

	//バックパック更新処理
	void UpdateBatteryPack();

	//充電処理
	void Charge();

	//発電機充電処理
	void ChargeGenerator();

#pragma endregion

#pragma region 修理

	//修理処理
	void Repair();

#pragma endregion

private:
	///--------------------
	///　　　　基本
	///--------------------
	
	Vector3 position;      //座標
	Vector3 direction;     //方向
	Vector3 patrolTarget;  //巡回地点

	Quaternion rotation;   //回転

	///--------------------
	///　　 当たり判定
	///--------------------
	
	float radius = 30.0f;       //ユニット半径
	float playerRadius = 30.0f; //プレイヤー半径

	///--------------------
	///　　 ステータス
	///--------------------
	
	//ユニット種類
	Type type;
	//保有体力
	int hp = 100;
	//保有バッテリー
	float battery = 100.0f;
	//対象との距離
	float distance;
	//状態
	Status status = Status::Normal;
	//性能
	const UnitParam* param = nullptr;
	//現在担当中の仕事
	JobType currentJob = JobType::None;
	//対象
	Unit* target = nullptr;
	std::vector<Unit*> nearUnitsCache;

	///--------------------
	///　　  タイマー
	///--------------------

	//巡回
	float patrolTimer = 0.0f;
	//攻撃
	float attackTimer = 0.0f;
	//自己修復
	float selfRepairTimer = 0.0f;
	//停止
	float stopTimer = 0.0f;
	//修理
	float repairTimer = 0.0f;
	//EMP気絶
	float stunTimer = 0.0f;
	//修理エフェクトの次の再生まで
	float repairFxTimer = 0.0f;

	///--------------------
	///　　   充電
	///--------------------

	//表示レベル
	int batteryLevel = 5;

	///--------------------
	///　　 ボス攻撃
	///--------------------

	enum class BossAction
	{
		Idle,        //待機
		BeamCharge,  //ビーム溜め(予告線)
		BeamFire,    //ビーム照射
		Emergency    //緊急充電
	};
	BossAction bossAction = BossAction::Idle;

	float beamCooldown = 15.0f;      //ビームCT
	float empCooldown = 10.0f;       //EMPCT
	float emergencyCooldown = 0.0f;  //緊急充電の再発動待ち
	float beamTimer = 0.0f;          //溜め/照射の経過時間
	float pulseTimer = -1.0f;        //EMPパルスの見た目(-1=非表示)
	float attackGap = 0.0f;          //次の攻撃までの待ち時間
	Vector3 beamDir;                 //ビームの方向(XZ)
	bool beamHit = false;            //照射中に命中済みか
	bool frozen = false;             //緊急充電で停止中
	bool empHit = false;             //EMPのダメージを与えたか
	bool empReleased = false;        //EMPの放出音を鳴らしたか

	//調整用の定数
	static constexpr float BEAM_CHARGE_TIME = 2.0f;
	static constexpr float BEAM_LOCK_TIME = 1.5f;     //この時間以降は方向固定
	static constexpr float BEAM_FIRE_TIME = 0.3f;
	static constexpr float BEAM_WIDTH = 100.0f;
	static constexpr float BEAM_BATTERY_COST = 5.0f;
	static constexpr float EMP_COOLDOWN = 10.0f;
	static constexpr int   EMP_DAMAGE = 10;           //バッテリー10%
	static constexpr float EMP_BATTERY_COST = 5.0f;
	static constexpr float EMERGENCY_START_RATE = 0.2f;
	static constexpr float EMERGENCY_END_RATE = 0.5f;
	static constexpr float EMERGENCY_RANGE = 2000.0f; //20m
	static constexpr float EMERGENCY_ABSORB = 10.0f;  //1体あたり毎秒
	static constexpr float EMERGENCY_COOLDOWN = 10.0f;
	static constexpr float EMP_RELEASE_TIME = 100.0f / 60.0f;  //溜めが終わり、放出する時間
	static constexpr float EMP_WAVE_TIME = 55.0f / 60.0f;     //波が広がる時間
	static constexpr float EMP_WAVE_START_RATE = 1.0f / 6.667f; //波の最初の大きさ(最大に対する割合)
	static constexpr float ATTACK_GAP = 3.0f;

	//ビームエフェクトの調整用
	static constexpr float BEAM_EFFECT_START = 150.0f;   //ボス中心から前へずらす距離(ボスの前面は約50)
	static constexpr float BEAM_EFFECT_HEIGHT = 50.0f;  //ボスの中心の高さ
	static constexpr float BEAM_EFFECT_LENGTH = 100.0f; //★Effekseerで作ったビームの長さ(要調整)
	static constexpr float BEAM_EFFECT_WIDTH = 10.0f;   //★Effekseerで作ったビームの太さ(要調整)
	// ビーム専用の射程
	static constexpr float BEAM_RANGE = 8000.0f;

	///--------------------
	///　　	　物理
	///--------------------

	CharacterController characterController;
	
	///--------------------
	///　　   参照
	///--------------------

	Player* player = nullptr;
	UI* ui;
	UnitManager* unitManager = nullptr;
	Generator* generator = nullptr;
	SoundSource* m_beamSound = nullptr;   //ビーム音(終了で止める)
	SoundSource* m_chargeSound = nullptr;   //溜め音(終了で止める)
};