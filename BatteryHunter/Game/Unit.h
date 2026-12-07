#pragma once
#include "UnitManager.h"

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

	///--------------------
	///　　   充電
	///--------------------

	//表示レベル
	int batteryLevel = 5;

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
};