#include "stdafx.h"
#include "Unit.h"

#include "Player.h"
#include "UI.h"
#include "Generator.h"
#include "BatteryManager.h"

#pragma region コンストラクタ

Unit::Unit()
{

}

Unit::~Unit()
{

}

#pragma endregion

#pragma region 初期化

//初期設定
void Unit::SetUp(Type type,float x,float y,float z)
{
	//種類設定
	this->type = type;

	//初期座標設定
	position = { x,y,z };

	player = FindGO<Player>("player");
	ui = FindGO<UI>("ui");
	unitManager = FindGO<UnitManager>("unitManager");
	generator = FindGO<Generator>("generator");

	//性能設定
	InitParameter();
}
//性能初期化
void Unit::InitParameter()
{
	//管理クラスなし
	if (unitManager == nullptr) { return; }

	//性能取得
	param = &unitManager->GetParam(type);

	//初期HP
	hp = param->hp;

	//初期バッテリー
	battery = param->battery;

	//当たり判定半径
	switch (type)
	{
	case Type::Basic:
		radius = 30.0f;
		break;
	case Type::Charger:
		radius = 35.0f;
		break;
	case Type::Repair:
		radius = 35.0f;
		break;
	case Type::Boss:
		radius = 150.0f;
		break;
	}
}

#pragma endregion

#pragma region 更新
//更新処理
void Unit::Update()
{
	if(player==nullptr){ player = FindGO<Player>("player"); }
	if(generator==nullptr){ generator = FindGO<Generator>("generator"); }
	if(ui==nullptr){ ui = FindGO<UI>("ui"); }
	if(unitManager==nullptr){ unitManager = FindGO<UnitManager>("unitManager"); }

	//重力処理
	UpdateGravity();

	//充電ユニット専用
	if (type == Type::Charger)
	{
		UpdateBatteryPack();
	}

	//状態更新
	switch (status)
	{
	case Status::Normal:
		//通常
		UpdateNormal();
		break;
	case Status::SelfRepair:
		//自己修復
		SelfRepair();
		break;
	case Status::Stop:
		//機能停止
		UpdateStop();
		break;
	case Status::Charging:
		//発電機充電中
		ChargeGenerator();
		break;
	case Status::ChargingUnit:
		//充電中ユニット
		//この状態時は全行動停止
		break;
	case Status::Repairing:
		//修理中ユニット
		Repair();
		break;
	case Status::RepairingUnit:
		//修理中のため何もしない
		break;
	}

	//押し出し処理
	PushPlayer();
	PushUnit();
}
//通常状態更新
void Unit::UpdateNormal()
{
	//方向計算
	Direction();

	//攻撃判定
	if (distance <= param->attackRange)
	{
		Attack();
	}
	else
	{
		Move();
	}
	//バッテリー切れ
	if (battery <= 0.0f)
	{
		battery = 0.0f;
		status = Status::Stop;
	}
}

//機能停止状態更新
void Unit::UpdateStop()
{
	//停止タイマー
	stopTimer += g_gameTime->GetFrameDeltaTime();

	//60秒経過
	if (stopTimer < 60.0f) { return; }
	//バッテリードロップ
	auto batteryManager = FindGO<BatteryManager>("batteryManager");

	if (batteryManager != nullptr)
	{
		//ボス以外
		if (type != Type::Boss)
		{
			batteryManager->SpawnBattery(BatteryType::normal,position, rotation);
		}
		else
		{
			batteryManager->SpawnBattery(BatteryType::core, position, rotation);
		}
	}


	//ユニット削除
	if (unitManager != nullptr)
	{
		unitManager->RemoveUnit(this);
	}
}

//重力処理
void Unit::UpdateGravity()
{
	//接地中
	if (characterController.IsOnGround())
	{
		position.y = 0.0f;
	}
	else
	{
		//落下
		position.y -= 5.0f;
	}
}

#pragma endregion

#pragma region 移動

//方向処理
void Unit::Direction() {
	if (player == nullptr) { return; }
	//方向計算
	direction = player->GetPosition() - position;

	distance = direction.Length();
	direction.Normalize();

	//方向変更
	//rotation.SetRotationYFromDirectionXZ(direction);
}

//移動処理
void Unit::Move() {

	if (param == nullptr) { return; }

	switch (type)
	{
	case Type::Basic:
		if (distance <= param->searchRange)
		{
			Chase();
		}
		else
		{
			Patrol();
		}
		break;
	case Type::Charger:
		//自身の電力残量不足
		if (battery <= 20.0f)
		{
			Escape();
		}
		else
		{
			//対象検索
			{
				searchTimer += g_gameTime->GetFrameDeltaTime();

				if (searchTimer >= 0.5f)
				{

					SearchChargeTarget();
					searchTimer = 0.0f;
				}
			}

			//対象あり
			if (target != nullptr)
			{
				Charge();
			}
			else
			{
				Patrol();
			}
		}
		break;
	case Type::Repair:
		searchTimer += g_gameTime->GetFrameDeltaTime();
		if (searchTimer >= 0.5f)
		{
			SearchRepairTarget();
			searchTimer = 0.0f;
		}
		else
		{
			Patrol();
		}
		break;
	}
}

//移動共通処理
void Unit::MoveDirection(const Vector3& dir)
{
	//停止
	if (dir.LengthSq() <= 0.0001f) { return; }
	//移動予定位置
	Vector3 nextPos = position + dir * param->moveSpeed / 60.0;

	//発電機台座めり込み防止
	{
		if (generator != nullptr)
		{
			Vector3 diff = nextPos - generator->GetPosition();
			const float generatorRadius = 110.0f + radius;
			float distSq = diff.LengthSq();
			if (distSq <= generatorRadius * generatorRadius)
			{
				//発電機台座範囲
				float dist = sqrtf(distSq);
				if (dist > 0.0001f)
				{
					diff /= dist;
					nextPos = generator->GetPosition() + diff * generatorRadius;
				}
			}
		}
	}

	//マップ外補正
	{
		const float mapLimit = 3950.0f - radius;
		//x座標補正
		if (nextPos.x > mapLimit)
		{
			nextPos.x = mapLimit;
		}
		else if (nextPos.x < -mapLimit)
		{
			nextPos.x = -mapLimit;
		}
		//z座標補正
		if (nextPos.z > mapLimit)
		{
			nextPos.z = mapLimit;
		}
		else if (nextPos.z < -mapLimit)
		{
			nextPos.z = -mapLimit;
		}
	}
	//ユニットめり込み防止
	{
		if (unitManager)
		{
			auto nearUnits =
				unitManager->GetNearUnits(
					nextPos,
					80.0f
				);

			for (auto other : nearUnits)
			{
				if (other == this)
				{
					continue;
				}

				Vector3 diff =
					nextPos - other->GetPosition();

				float limit =
					radius +
					other->GetRadius();

				float distSq =
					diff.LengthSq();

				if (distSq < limit * limit)
				{
					//ボスは壁扱い
					if (other->IsBoss()) { return; }

					float dist = sqrtf(distSq);

					if (dist > 0.0001f)
					{
						diff /= dist;

						nextPos =
							other->GetPosition() +
							diff * limit;
					}
				}
			}
		}
	}
	//移動
	position = nextPos;

	//向き変更
	rotation.SetRotationYFromDirectionXZ(dir);
	//電力消費
	battery -= param->moveBatteryCost * g_gameTime->GetFrameDeltaTime();
}

//巡回
void Unit::Patrol()
{
	//タイマー加算
	patrolTimer += g_gameTime->GetFrameDeltaTime();
	//巡回地点未設定または到着した場合
	Vector3 dir = patrolTarget - position;
	if (patrolTimer >= 5.0f || dir.LengthSq() <= 100.0f)
	{
		//タイマーリセット
		patrolTimer = 0.0f;
		//新しい巡回地点を決定
		patrolTarget.x = position.x + (rand() % 400 - 200);

		patrolTarget.y = 0.0f;

		patrolTarget.z = position.z + (rand() % 400 - 200);

		//方向再計算
		dir = patrolTarget - position;
	}
	//移動方向
	if (dir.LengthSq() <= 0.0001f) { return; }
	dir.Normalize();
	//共通移動処理
	MoveDirection(dir);
}

//プレイヤー追跡
void Unit::Chase()
{
	//攻撃範囲
	if (distance <= param->attackRange)
	{
		return;
	}
	//プレイヤーへ向く
	rotation.SetRotationYFromDirectionXZ(direction);

	MoveDirection(direction);
}

//発電機へ移動
void Unit::Escape()
{
	if (generator == nullptr) { return; }

	Vector3 generatorPos = generator->GetPosition();

	Vector3 dir = generatorPos - position;

	float dist = dir.Length();

	//到着
	if (dist <= 150.0f)
	{
		status = Status::Charging;
		return;
	}

	dir.Normalize();

	MoveDirection(dir);
}

//プレイヤー押し出し処理
void Unit::PushPlayer() {
	//ボスは押し出されない
	if (IsBoss()) { return; }
	//プレイヤーが存在しない場合は終了
	if (player == nullptr) { return; }
	//プレイヤーとの距離ベクトル
	Vector3 diff = position - player->GetPosition();
	//接触判定距離
	float limit = radius + playerRadius;
	//距離の二乗
	float distSq = diff.LengthSq();
	//接触しているか判定
	if (distSq < limit * limit) {
		//実際の距離
		float dist = sqrtf(distSq);
		//ゼロ除算防止
		if (dist > 0.01f) {
			//方向を正規化
			diff.Normalize();
			//めり込み量
			float push = limit - dist;
			//ユニットのみ押し出す
			position += diff * push;
			// お互い半分ずつ押し出す(強くする場合0.5fを0.8fへ・弱くする場合は0.5fを0.2fへ)
			//position += diff * (push * 0.5f);//プレイヤー押し出し量
			//player->position -= diff * (push * 0.5f);//ユニット押し出し量
		}
	}
}

//ユニット押し出し処理
void Unit::PushUnit()
{
	//ボス自身は動かない
	if (IsBoss()) { return; }
	//ユニット管理クラスが存在しない場合
	if (unitManager == nullptr) { return; }

	//近くのユニットのみ取得( 例：検索範囲 = 200.0f )
	auto nearUnits = unitManager->GetNearUnits(position, 80.0f);
	//近距離ユニットのみ処理
	for (auto other : nearUnits)
	{
		//自分自身は除外
		if (other == this) { continue; }
		//相手との距離ベクトル
		Vector3 diff = position - other->position;
		//接触距離
		float limit = radius + other->radius;
		//距離の二乗
		float distSq = diff.LengthSq();
		//接触判定
		if (distSq < limit * limit)
		{
			//ゼロ除算防止
			if (distSq > 0.0001f)
			{
				float dist = sqrtf(distSq);
				//方向を正規化
				diff /= dist;
				//押し出し量
				float push = (limit - dist) * 0.5f;

				//対象がボスの場合
				if (other->IsBoss())
				{
					position += diff * push;
				}
				else
				{
					//お互い半分ずつ押し出す
					position += diff * push;
					other->position -= diff * push;
				}
			}
		}
	}
}
#pragma endregion

#pragma region 戦闘

//攻撃処理
void Unit::Attack()
{
	//プレイヤーが存在しない
	if (player == nullptr) { return; }
	//基本ユニット以外の場合
	if (type != Type::Basic) { return; }
	//プレイヤーへ向く
	rotation.SetRotationYFromDirectionXZ(direction);
	//攻撃タイマー加算
	attackTimer += g_gameTime->GetFrameDeltaTime();
	//攻撃間隔チェック
	if (attackTimer < param->attackInterval) { return; }
	//タイマーリセット
	attackTimer = 0.0f;
	//プレイヤーへダメージ
	player->Damage(param->attackPower);
	//攻撃時バッテリー消費
	battery -= param->attackBatteryCost;

}

#pragma endregion

#pragma region 状態

//ダメージ処理
void Unit::TakeDamage(int damage)
{
	hp -= damage;
	if (hp <= 0)
	{
		hp = 0;

		//機能停止状態
		if (status == Status::Stop){ return;}

		//自己修復状態へ
		status = Status::SelfRepair;
		return;
	}
	Vector3 popupPos = position;

	//頭上へ表示
	//種類ごとに表示位置変更
	switch (type)
	{
	case Type::Basic:
		popupPos.y += 100.0f;
		break;
	case Type::Charger:
		popupPos.y += 120.0f;
		break;
	case Type::Repair:
		popupPos.y += 120.0f;
		break;
	case Type::Boss:
		popupPos.y += 300.0f;
		break;
	}


	ui->CreateDamagePopup(
		damage,
		popupPos
	);
}
//自己修復
void Unit::SelfRepair()
{
	//一秒計測
	selfRepairTimer += g_gameTime->GetFrameDeltaTime();
	if (selfRepairTimer >= 1.0f)
	{
		selfRepairTimer = 0.0f;

		int Heal = 5;
		//HP回復量
		switch (type)
		{
		case Type::Basic:
			Heal = 10;
			break;
		case Type::Charger:
			Heal = 5;
			break;
		case Type::Repair:
			Heal = 5;
			break;
		case Type::Boss:
			Heal = 100;
			break;
		}
		//HP回復
		hp += Heal;

		//バッテリー消費
		battery -= param->selfRepairBatteryCost;
	}

	//バッテリー切れ
	if (battery <= 0.0f) {
		battery = 0.0f;
		status = Status::Stop;
		return;
	}
	//修復完了
	if (hp >= param->hp)
	{
		hp = param->hp;
		status = Status::Normal;
	}
}

#pragma endregion

#pragma region 充電

//バックパック更新処理
void Unit::UpdateBatteryPack()
{
	//充電ユニット以外の場合
	if (type != Type::Charger) { return; }
	int level = 0;

	//残量判定
	if (battery >= 80.0f) { level = 5; }
	else if (battery >= 60.0f) { level = 4; }
	else if (battery >= 40.0f) { level = 3; }
	else if (battery >= 20.0f) { level = 2; }
	else if (battery > 0.0f) { level = 1; }
	else { level = 0; }
	//変更なし
	if (batteryLevel == level) { return; }
	batteryLevel = level;
}

//充電対象検索
void Unit::SearchChargeTarget()
{
	//初期化
	target = nullptr;
	//管理クラスなし
	if (unitManager == nullptr) { return; }
	float nearestDistSq = FLT_MAX;
	//全ユニット検索
	for (auto unit : unitManager->GetUnits())
	{
		//自分自身の除外
		if (unit == this) { continue; }
		//停止ユニットまたは電力残量20%以下
		if (unit->GetStatus() == Status::Stop || unit->GetBattery() <= 20.0f)
		{
			Vector3 diff = unit->GetPosition() - position;
			float distSq = diff.LengthSq();
			if (distSq < nearestDistSq)
			{
				nearestDistSq = distSq;
				target = unit;
			}
			continue;
		}
	}
}

//充電処理
void Unit::Charge()
{
	//対象なし
	if (target == nullptr) { return; }
	//方向計算
	Vector3 dir = target->GetPosition() - position;
	float dist = dir.Length();
	//充電範囲外
	if (dist > 150.0f)
	{
		dir.Normalize();
		MoveDirection(dir);

		return;
	}
	//充電量
	float chargeAmount = 10.0f * g_gameTime->GetFrameDeltaTime();
	//対象へ充電
	target->battery += chargeAmount;
	//自身の電力消費
	battery -= chargeAmount;
	//対象バッテリー上限
	if (target->battery > param->battery)
	{
		target->battery = param->battery;
	}
	//自身の下限
	if (battery < 0.0f)
	{
		battery = 0.0f;
	}
	//機能停止ユニットの再起動
	if (target->GetStatus() == Status::Stop && target->battery >= 100.0f)
	{
		target->status = Status::Normal;
		target->stopTimer = 0.0f;
	}
	//充電完了
	if (target->GetBattery() >= 100.0f)
	{
		target = nullptr;
	}

}

//発電機充電処理
void Unit::ChargeGenerator()
{
	//発電機停止中
	if (GeneratorState::Stopped == 
		generator->GetState()) { return; }

	//充電
	battery += 10.0f * g_gameTime->GetFrameDeltaTime();

	//満タン
	if (battery >= 100.0f)
	{
		battery = 100.0f;
		//通常状態へ戻る
		status = Status::Normal;
	}
}

#pragma endregion

#pragma region 修理

//修理対象検索処理
void Unit::SearchRepairTarget()
{
	//すでに対象がいる場合
	if (target != nullptr) { return; }
	//発電機停止
	if (generator->IsStop())
	{
		repairType = RepairType::Generator;
		status = Status::Repairing;
		return;
	}
	//機能停止・自己修復ユニット検索
	for (auto unit : unitManager->GetUnits())
	{
		//自分自身を除外
		if (unit == this) { continue; }
		//修理中のユニットは対象外
		if (unit->GetStatus() == Status::RepairingUnit) { continue; }
		//機能停止ユニット検索
		if (unit->GetStatus() == Status::Stop)
		{
			target = unit;
			repairType = RepairType::StopUnit;
			target->status = Status::RepairingUnit;
			status = Status::Repairing;
			return;
		}
		//自己修復ユニット検索
		if (unit->GetStatus() == Status::SelfRepair)
		{
			target = unit;
			repairType = RepairType::SelfRepairUnit;
			target->status = Status::RepairingUnit;
			status = Status::Repairing;
			return;
		}
	}

	//対象なし
	Patrol();
}

//修理処理
void Unit::Repair()
{
	//対象なし
	if (target == nullptr &&
		repairType != RepairType::Generator)
	{
		repairType =RepairType::None;

		repairTimer = 0.0f;

		status =Status::Normal;

		return;
	}

	//--------------------------------------------------
	// 修理時間設定
	//--------------------------------------------------

	float repairTime = 10.0f;

	switch (repairType)
	{
	case RepairType::StopUnit:

		repairTime = 10.0f;

		break;

	case RepairType::SelfRepairUnit:

		repairTime = 15.0f;

		break;

	case RepairType::Generator:

		repairTime = 10.0f;

		break;
	}

	//対象へ移動
	Vector3 targetPos;
	float repairRange = 150.0f;
	switch (repairType)
	{
	case RepairType::Generator:
		targetPos = generator->GetPosition();
		repairRange = 200.0f;
		break;
	default:
		targetPos = target->GetPosition();
		break;
	}
	Vector3 dir = targetPos - position;
	float dist = dir.Length();

	if (dist > repairRange)
	{
		dir.Normalize();
		MoveDirection(dir);
		return;
	}


	//修理タイマー
	repairTimer += g_gameTime->GetFrameDeltaTime();

	if (repairTimer < repairTime){ return; }

	//--------------------------------------------------
	// 修理完了
	//--------------------------------------------------

	repairTimer = 0.0f;

	switch (repairType)
	{
	case RepairType::StopUnit:

		target->battery = 20.0f;

		target->status = Status::Normal;

		break;

	case RepairType::SelfRepairUnit:

		target->hp += target->param->hp / 2;

		if (target->hp >target->param->hp)
		{
			target->hp = target->param->hp;
		}

		target->status = Status::Normal;

		break;

	case RepairType::Generator:

		generator->RestartGenerator();

		break;
	}

	target = nullptr;

	repairType =
		RepairType::None;

	status =
		Status::Normal;
}

#pragma endregion