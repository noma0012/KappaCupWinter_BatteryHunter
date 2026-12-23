#include "stdafx.h"
#include "Unit.h"

#include "Player.h"
#include "UI.h"
#include "Generator.h"
#include "BatteryManager.h"
#include "sound/SoundSource.h"
#include "sound/SoundEngine.h"


#pragma region コンストラクタ

Unit::Unit()
{

}

Unit::~Unit()
{
	StopBeamSound();
	StopChargeSound();
}
//ユニットの停止音を鳴らす
static void PlayUnitStopSound()
{
	SoundSource* stopSound = NewGO<SoundSource>(0);
	stopSound->Init(24);
	//ユニットは数が多いので小さめにする(1.0が標準)。
	stopSound->SetVolume(0.2f);
	stopSound->Play(false);
}

//ユニットの起動音を鳴らす。
static void PlayUnitStartSound()
{
	SoundSource* startSound = NewGO<SoundSource>(0);
	startSound->Init(25);
	startSound->SetVolume(0.2f);
	startSound->Play(false);
}
//番号と音量を指定して、ワンショットで鳴らす。
static void PlaySE(int number, float volume)
{
	SoundSource* se = NewGO<SoundSource>(0);
	se->Init(number);
	se->SetVolume(volume);
	se->Play(false);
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

	//基本ユニットの攻撃音を読み込む。
	if (type == Type::Basic)
	{
		g_soundEngine->ResistWaveFileBank(22, "Assets/sound/audiostock_1291202.wav");
	}

	//作業ユニットを待機登録
	if (type == Type::Charger || type == Type::Repair)
	{
		unitManager->RegisterIdleUnit(this);
	}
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

	//ボスの見た目
	if (IsBoss()) { UpdateBossEffect(); }

	//ボスが通常状態でなくなったら攻撃を中断
	if (IsBoss() && status != Status::Normal &&
		bossAction != BossAction::Idle)
	{
		ResetBossAction();
	}

	//EMPで気絶中
	if (stunTimer > 0.0f)
	{
		stunTimer -= g_gameTime->GetFrameDeltaTime();
		PushPlayer();
		return;
	}

	//緊急充電で停止中
	if (frozen)
	{
		PushPlayer();
		return;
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
	case Status::Repairing:
		//修理中
		Repair();
		break;
	}

	//押し出し処理
	PushPlayer();
}
//通常状態更新
void Unit::UpdateNormal()
{
	//方向計算
	Direction();

	if (IsBoss())
	{
		//ボス専用行動
		UpdateBoss();
	}
	else if (distance <= param->attackRange)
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
		//0%設定
		battery = 0.0f;
		//機能停止状態
		status = Status::Stop;
		if (IsBoss()) { PlaySE(35, 0.7f); }
		else { PlayUnitStopSound(); }
		//仕事依頼
		unitManager->AddJob(JobType::StopUnit,this);
		//担当解除
		unitManager->WorkerStopped(this);
	}
}
//機能停止状態更新
void Unit::UpdateStop()
{
	//停止タイマー
	stopTimer += g_gameTime->GetFrameDeltaTime();

	//押し出し処理
	PushUnit();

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
		unitManager->WorkerStopped(this);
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

//ボス行動更新
void Unit::UpdateBoss()
{
	if (player == nullptr || param == nullptr) { return; }

	const float dt = g_gameTime->GetFrameDeltaTime();

	//クールタイム減算
	if (beamCooldown > 0.0f) { beamCooldown -= dt; }
	if (empCooldown > 0.0f) { empCooldown -= dt; }
	if (emergencyCooldown > 0.0f) { emergencyCooldown -= dt; }
	if (attackGap > 0.0f) { attackGap -= dt; }

	switch (bossAction)
	{
	case BossAction::Idle:
		//緊急充電(最優先)
		if (emergencyCooldown <= 0.0f &&
			battery <= param->battery * EMERGENCY_START_RATE &&
			HasAbsorbTarget())
		{
			StartEmergency();
			break;
		}
		//索敵範囲外
		if (distance > param->searchRange) { break; }

		//前の攻撃の直後は待つ(1回ずつ攻撃する)
		if (attackGap > 0.0f || pulseTimer >= 0.0f) { break; }

		//EMPパルス
		if (empCooldown <= 0.0f)
		{
			rotation.SetRotationYFromDirectionXZ(direction);
			battery -= EMP_BATTERY_COST;
			empCooldown = EMP_COOLDOWN;
			pulseTimer = 0.0f;
			empHit = false;
			empReleased = false;
			unitManager->PlayEmpEffect(position, param->searchRange);
			attackGap = ATTACK_GAP;
			break;
		}
		//ビーム溜め開始
		if (beamCooldown <= 0.0f)
		{
			bossAction = BossAction::BeamCharge;
			beamTimer = 0.0f;

			//最初の向きを決めてエフェクト再生
			beamDir = Vector3(direction.x, 0.0f, direction.z);
			if (beamDir.LengthSq() > 0.0001f) { beamDir.Normalize(); }
			ApplyBeamEffect(true);
			StopChargeSound();
			m_chargeSound = NewGO<SoundSource>(0);
			m_chargeSound->Init(29);
			m_chargeSound->SetVolume(0.6f);
			m_chargeSound->Play(true);
		}
		break;

	case BossAction::BeamCharge:
	{
		//時間はエフェクトの進み具合に合わせる(FPSが落ちてもずれない)
		const float t = unitManager->GetBeamEffectTime();

		//固定前はプレイヤーを追う
		if (t < BEAM_LOCK_TIME)
		{
			beamDir = Vector3(direction.x, 0.0f, direction.z);
			if (beamDir.LengthSq() > 0.0001f) { beamDir.Normalize(); }
			rotation.SetRotationYFromDirectionXZ(beamDir);
		}
		//予告線(細く床に近い線)
		ShowBeamVisual(20.0f, 4.0f, 5.0f);

		if (t >= BEAM_CHARGE_TIME)
		{
			bossAction = BossAction::BeamFire;
			beamHit = false;
			battery -= BEAM_BATTERY_COST;
			StopChargeSound();
			StopBeamSound();
			m_beamSound = NewGO<SoundSource>(0);
			m_beamSound->Init(30);
			m_beamSound->SetVolume(0.7f);
			m_beamSound->Play(true);
		}
	}
	break;

	case BossAction::BeamFire:
	{
		const float t = unitManager->GetBeamEffectTime();

		//ビーム本体(太い)
		ShowBeamVisual(BEAM_WIDTH, 60.0f, 60.0f);
		if (!beamHit && IsBeamHit())
		{
			player->Damage(param->attackPower);
			beamHit = true;
		}
		//照射終了(エフェクトの照射が終わる時間)
		if (t >= BEAM_CHARGE_TIME + BEAM_FIRE_TIME)
		{
			beamCooldown = param->attackInterval;
			attackGap = ATTACK_GAP;
			bossAction = BossAction::Idle;
			unitManager->HideBeam();
			StopBeamSound();
		}
	}
	break;
	case BossAction::Emergency:
		UpdateEmergency();
		break;
	}
}

//ビーム命中判定(XZ平面の線分と円)
bool Unit::IsBeamHit() const
{
	if (player == nullptr) { return false; }

	Vector3 v = player->GetPosition() - position;
	v.y = 0.0f;

	//ビーム方向への距離
	float t = v.x * beamDir.x + v.z * beamDir.z;
	// ビームの射程で判定
	if (t < 0.0f || t > BEAM_RANGE) { return false; }

	//ビーム中心線からの距離
	Vector3 perp = v - beamDir * t;
	float limit = BEAM_WIDTH * 0.5f + playerRadius;
	return perp.LengthSq() <= limit * limit;
}

//緊急充電開始
void Unit::StartEmergency()
{
	bossAction = BossAction::Emergency;
	//TODO: 緊急充電のエフェクト
	PlaySE(32, 0.6f);
	if (unitManager != nullptr) { unitManager->PlayAbsorbOrb(position); }
}

//緊急充電更新
void Unit::UpdateEmergency()
{
	if (unitManager == nullptr) { EndEmergency(); return; }
	unitManager->UpdateAbsorbOrb(position);
	const float dt = g_gameTime->GetFrameDeltaTime();
	const float absorb = EMERGENCY_ABSORB * dt;
	bool absorbed = false;

	//GetNearUnits は周囲9マス(約1200)しか見ないため、全ユニットを走査する
	for (auto other : unitManager->GetUnits())
	{
		if (other == this || other->IsBoss()) { continue; }
		//機能停止中は対象外
		if (other->status == Status::Stop) { continue; }

		Vector3 diff = other->position - position;
		if (diff.LengthSq() > EMERGENCY_RANGE * EMERGENCY_RANGE) { continue; }

		//周囲のユニットを停止
		other->frozen = true;

		//電力吸収
		float take = absorb;
		if (take > other->battery) { take = other->battery; }
		if (take > 0.0f)
		{
			other->battery -= take;
			battery += take;
			absorbed = true;
			unitManager->AddAbsorbLine(other->position, position);
		}

		//吸い切られたら機能停止
		if (other->battery <= 0.0f)
		{
			other->battery = 0.0f;
			other->frozen = false;
			other->status = Status::Stop;
			PlayUnitStopSound();
			unitManager->AddJob(JobType::StopUnit, other);
			unitManager->WorkerStopped(other);
		}
	}
	
	//ボスが規定量まで回復、または吸える相手がいない
	if (battery >= param->battery * EMERGENCY_END_RATE || !absorbed)
	{
		if (battery > param->battery) { battery = param->battery; }
		EndEmergency();
	}
}

//緊急充電終了
void Unit::EndEmergency()
{
	if (unitManager != nullptr)
	{
		unitManager->StopAbsorbOrb();
		for (auto other : unitManager->GetUnits())
		{
			other->frozen = false;
		}
	}
	emergencyCooldown = EMERGENCY_COOLDOWN;
	attackGap = ATTACK_GAP;
	bossAction = BossAction::Idle;
}

//ボス行動リセット
void Unit::ResetBossAction()
{
	if (bossAction == BossAction::Emergency)
	{
		EndEmergency();
	}
	//ビームの途中で中断されたらエフェクトも止める
	if ((bossAction == BossAction::BeamCharge ||
		bossAction == BossAction::BeamFire) && unitManager != nullptr)
	{
		unitManager->StopBeamEffect();
	}
	StopBeamSound();
	StopChargeSound();
	bossAction = BossAction::Idle;
}

//範囲内味方存在判定
bool Unit::HasAbsorbTarget() const
{
	if (unitManager == nullptr) { return false; }
	for (auto other : unitManager->GetUnits())
	{
		if (other == this || other->IsBoss()) { continue; }
		if (other->status == Status::Stop || other->battery <= 0.0f) { continue; }
		Vector3 diff = other->position - position;
		if (diff.LengthSq() <= EMERGENCY_RANGE * EMERGENCY_RANGE) { return true; }
	}
	return false;
}

//ビームの見た目
void Unit::ShowBeamVisual(float width, float thickness, float y)
{
	ApplyBeamEffect(false);
}
bool Unit::IsShieldActive() const
{
	return IsBoss() &&
		status != Status::Stop &&
		generator != nullptr &&
		generator->GetState() == GeneratorState::Running;
}
//ボスの見た目更新
void Unit::UpdateBossEffect()
{
	if (unitManager == nullptr || param == nullptr) { return; }

	//EMPパルス
	if (pulseTimer >= 0.0f)
	{
		//時間はエフェクトの進み具合に合わせる(FPSが落ちてもずれない)
		const float t = unitManager->GetEmpEffectTime();

		//溜めが終わって放出した瞬間に音
		if (!empReleased && t >= EMP_RELEASE_TIME)
		{
			empReleased = true;
			PlaySE(31, 0.6f);
		}

		//波の先端がプレイヤーに届いた瞬間にダメージ
		if (!empHit && t >= EMP_RELEASE_TIME && player != nullptr)
		{
			//波の進み具合(0〜1)
			float u = (t - EMP_RELEASE_TIME) / EMP_WAVE_TIME;
			if (u > 1.0f) { u = 1.0f; }

			//波の先端の半径
			const float front = param->searchRange *
				(EMP_WAVE_START_RATE + (1.0f - EMP_WAVE_START_RATE) * u);

			Vector3 d = player->GetPosition() - position;
			d.y = 0.0f;
			const float dist = d.Length();

			if (dist <= front)
			{
				empHit = true;
				if (dist <= param->searchRange)
				{
					player->Damage(EMP_DAMAGE);
				}
			}
			else if (u >= 1.0f)
			{
				empHit = true;
			}
		}

		//エフェクトが終わったら、次の攻撃を許可
		if (!unitManager->IsEmpEffectPlaying())
		{
			pulseTimer = -1.0f;
		}
	}

	//緊急充電の範囲
	if (bossAction == BossAction::Emergency)
	{
		unitManager->ShowRing(1, position, EMERGENCY_RANGE, 30.0f);
	}
	else
	{
		unitManager->HideRing(1);
	}
	//シールド(発電機が起動中の間)
	if (IsShieldActive()) { unitManager->ShowShield(position); }
	else { unitManager->HideShield(); }
}
//ビームエフェクトの位置・向き・大きさを反映
void Unit::ApplyBeamEffect(bool isPlay)
{
	if (unitManager == nullptr || param == nullptr) { return; }

	//ボスの前面から出す(ボスの中に埋まらないように)
	Vector3 pos = position + beamDir * BEAM_EFFECT_START;
	pos.y = position.y + BEAM_EFFECT_HEIGHT;

	Quaternion rot;
	rot.SetRotationYFromDirectionXZ(beamDir);

	//当たり判定の幅・長さに合わせて拡大
	const float length = param->searchRange - BEAM_EFFECT_START;
	const float widthScale = BEAM_WIDTH / BEAM_EFFECT_WIDTH;
	Vector3 scale(widthScale, widthScale, length / BEAM_EFFECT_LENGTH);

	if (isPlay) { unitManager->PlayBeamEffect(pos, rot, scale); }
	else { unitManager->UpdateBeamEffect(pos, rot, scale); }
}
//ビーム音を止める
void Unit::StopBeamSound()
{
	if (m_beamSound != nullptr)
	{
		//先に停止して、すぐ音を止める。
		m_beamSound->Stop();
		DeleteGO(m_beamSound);
		m_beamSound = nullptr;
	}
}
//溜め音を止める
void Unit::StopChargeSound()
{
	if (m_chargeSound != nullptr)
	{
		m_chargeSound->Stop();
		DeleteGO(m_chargeSound);
		m_chargeSound = nullptr;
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
		//自分の電力不足
		if (battery <= 20.0f)
		{
			Escape();
			break;
		}
		//仕事優先
		if (target != nullptr)
		{
			Charge();
		}
		else
		{
			Patrol();
		}

		break;
	case Type::Repair:

		if (target != nullptr ||
			currentJob == JobType::Generator)
		{
			status = Status::Repairing;
		}
		if (status == Status::Normal)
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
			unitManager->GetNearUnits(
					nextPos,
					80.0f,
					nearUnitsCache,
					2);

			for (auto other : nearUnitsCache)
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
	unitManager->GetNearUnits(
		position,
		80.0f,
		nearUnitsCache,
		4);;
	//近距離ユニットのみ処理
	for (auto other : nearUnitsCache)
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
	//攻撃エフェクト(ユニットの前面から)
	if (unitManager != nullptr)
	{
		Vector3 front(direction.x, 0.0f, direction.z);
		if (front.LengthSq() > 0.0001f) { front.Normalize(); }
		Vector3 fxPos = position + front * 30.0f;
		fxPos.y += 25.0f;
		unitManager->PlayFx(FxType::UnitAttack, fxPos, rotation, 50.0f);
	}
	//攻撃音を鳴らす(ワンショット)。
	SoundSource* attackSound = NewGO<SoundSource>(0);
	attackSound->Init(22);
	//音量(1.0が標準)。大きければ下げてください。
	attackSound->SetVolume(0.3f);
	attackSound->Play(false);
	//攻撃時バッテリー消費
	battery -= param->attackBatteryCost;
}

#pragma endregion

#pragma region 状態

//ダメージ処理
void Unit::TakeDamage(int damage)
{
	if (IsShieldActive()) { return; }
	hp -= damage;

	//ダメージ音を鳴らす(ワンショット)。
	SoundSource* damageSound = NewGO<SoundSource>(0);
	damageSound->Init(26);
	damageSound->SetVolume(0.3f);
	damageSound->Play(false);

	if (hp <= 0)
	{
		hp = 0;

		//機能停止状態
		if (status == Status::Stop){ return;}

		//自己修復状態へ
		status = Status::SelfRepair;
		PlayUnitStopSound();
		
		//仕事依頼
		unitManager->
			AddJob(JobType::SelfRepairUnit,this);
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
		if (IsBoss()) { PlaySE(35, 0.7f); }
		else { PlayUnitStopSound(); }
		//仕事依頼
		unitManager->AddJob(JobType::StopUnit, this);
		//担当解除
		unitManager->WorkerStopped(this);
		return;
	}
	//修復完了
	if (hp >= param->hp)
	{
		hp = param->hp;
		status = Status::Normal;
		PlayUnitStartSound();
		//自己修復ジョブ完了
		unitManager->FinishJob(this, this);
		//仕事解除
		currentJob = JobType::None;
		//対象解除
		target = nullptr;
	}
}
//仕事設定
void Unit::SetJob(JobType jobType)
{
	currentJob = jobType;
}
//EMP: 気絶
void Unit::Stun(float time)
{
	//ボスは無効(攻撃が止まると強すぎるため)
	if (IsBoss()) { return; }
	//機能停止中は不要
	if (status == Status::Stop) { return; }
	//重ねがけで延びず、長いほうを優先
	if (time > stunTimer) { stunTimer = time; }
}
//ドレイン: バッテリーを吸われる
float Unit::DrainBattery(float amount)
{
	if (IsShieldActive()) { return 0.0f; }
	if (battery <= 0.0f) { return 0.0f; }
	float take = amount;
	if (take > battery) { take = battery; }
	battery -= take;
	return take;
}
//電力回復
void Unit::RecoverBattery(float amount)
{
	if (param == nullptr) { return; }
	battery += amount;
	if (battery > param->battery) { battery = param->battery; }
}
//電力消費
bool Unit::UseBattery(float amount)
{
	if (battery < amount) { return false; }
	battery -= amount;
	return true;
}
//仕事・対象解除
void Unit::ResetJob()
{
	target = nullptr;
	currentJob = JobType::None;
	repairTimer = 0.0f;
	repairFxTimer = 0.0f;
	if (status == Status::Repairing) { status = Status::Normal; }
}
void Unit::PlayHitEffect(const Vector3& bulletPos, const Vector3& bulletDir)
{
	if (unitManager == nullptr || IsShieldActive()) { return; }

	Vector3 dir(bulletDir.x, 0.0f, bulletDir.z);
	if (dir.LengthSq() <= 0.0001f) { return; }
	dir.Normalize();

	//見た目の表面までの距離
	const float r = IsBoss() ? 150.0f : 38.0f;

	//弾の通り道が、中心から左右にどれだけずれているか
	Vector3 side(bulletPos.x - position.x, 0.0f, bulletPos.z - position.z);
	const float along = side.x * dir.x + side.z * dir.z;
	side.x -= dir.x * along;
	side.z -= dir.z * along;
	float s = side.Length();
	if (s > r)
	{
		side.x *= r / s;
		side.z *= r / s;
		s = r;
	}
	const float back = sqrtf(r * r - s * s);

	//高さは弾の高さ(ユニットからはみ出さない範囲)
	const float low = position.y + (IsBoss() ? 30.0f : 15.0f);
	const float high = position.y + (IsBoss() ? 90.0f : 45.0f);
	float y = bulletPos.y;
	if (y < low) { y = low; }
	if (y > high) { y = high; }

	Vector3 hitPos(
		position.x + side.x - dir.x * back,
		y,
		position.z + side.z - dir.z * back);

	//破片が撃った側へ向くようにする
	Quaternion rot;
	rot.SetRotationYFromDirectionXZ(Vector3(-dir.x, 0.0f, -dir.z));

	unitManager->PlayFx(FxType::UnitHit, hitPos, rot, IsBoss() ? 14.0f : 8.0f);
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

//充電処理
void Unit::Charge()
{
	//対象が消えていたら仕事をやめる
	if (target != nullptr && !unitManager->IsAlive(target))
	{
		ResetJob();
		unitManager->RegisterIdleUnit(this);
		return;
	}
	//対象なし
	if (target == nullptr) { return; }
	if (target->param == nullptr)
	{
		target = nullptr;
		currentJob = JobType::None;
		status = Status::Normal;
		unitManager->RegisterIdleUnit(this);
		return;
	}
	//発電機停止中なら充電しない
	if (GeneratorState::Stopped == 
		generator->GetState())
	{
		return;
	}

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
	//充電ライン
	unitManager->AddChargeLine(position, target->GetPosition());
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
		PlayUnitStartSound();
		if (target->hp <= 0)
		{
			target->status = Status::SelfRepair;
		}
		else
		{
			target->status = Status::Normal;
		}
		target->stopTimer = 0.0f;
		//仕事完了通知
		unitManager->FinishJob(this, target);
		//リセット
		target = nullptr;
		currentJob = JobType::None;
		status = Status::Normal;
		//待機登録
		unitManager->RegisterIdleUnit(this);
		return;
	}
	//充電完了
	if (target->GetBattery() >= target->param->battery)
	{
		//仕事完了通知
		unitManager->FinishJob(this,target);
		//リセット
		target = nullptr;
		currentJob = JobType::None;
		status = Status::Normal;
		//待機登録
		unitManager->RegisterIdleUnit(this);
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

//修理処理
void Unit::Repair()
{
	//対象が消えていたら仕事をやめる
	if (target != nullptr && !unitManager->IsAlive(target))
	{
		ResetJob();
		unitManager->RegisterIdleUnit(this);
		return;
	}
	//対象なし
	if (target == nullptr &&
		currentJob != JobType::Generator)
	{
		target = nullptr;
		currentJob = JobType::None;
		status = Status::Normal;
		
		unitManager->RegisterIdleUnit(this);
		return;
	}

	//--------------------------------------------------
	// 修理時間設定
	//--------------------------------------------------

	float repairTime = 10.0f;

	switch (currentJob)
	{
	case JobType::StopUnit:

		repairTime = 10.0f;

		break;

	case JobType::SelfRepairUnit:

		repairTime = 15.0f;

		break;

	case JobType::Generator:

		repairTime = 20.0f;

		break;
	}

	//--------------------------------------------------
	// 対象へ移動
	//--------------------------------------------------

	Vector3 targetPos;

	float repairRange = 150.0f;

	switch (currentJob)
	{
	case JobType::Generator:

		targetPos = generator->GetPosition();
		repairRange = 200.0f;

		break;

	default:

		targetPos = target->GetPosition();

		break;
	}

	Vector3 dir = targetPos - position;

	float dist =
		dir.Length();

	if (dist > repairRange)
	{
		dir.Normalize();

		MoveDirection(dir);

		return;
	}

	//--------------------------------------------------
	// 修理タイマー
	//--------------------------------------------------

	repairTimer += g_gameTime->GetFrameDeltaTime();

	//修理エフェクト(約70フレームごと)
	repairFxTimer -= g_gameTime->GetFrameDeltaTime();
	if (repairFxTimer <= 0.0f)
	{
		repairFxTimer = 70.0f / 60.0f;
		//発電機の修理は、修理ユニット自身に出す
		const Vector3 fxPos =
			(currentJob == JobType::Generator) ? position : targetPos;
		unitManager->PlayFx(FxType::Repair, fxPos, Quaternion(), 10.0f);
	}

	if (repairTimer < repairTime){ return; }

	//--------------------------------------------------
	// 修理完了
	//--------------------------------------------------

	repairTimer = 0.0f;
	repairFxTimer = 0.0f;

	switch (currentJob)
	{
	case JobType::StopUnit:

		target->battery = 20.0f;

		target->status =
			Status::Normal;
		PlayUnitStartSound();

		break;

	case JobType::SelfRepairUnit:

		target->hp += target->param->hp / 2;

		if (target->hp > target->param->hp)
		{
			target->hp = target->param->hp;
		}

		target->status = Status::Normal;
		PlayUnitStartSound();

		break;

	case JobType::Generator:
		generator->RestartGenerator();

		break;
	}
	//--------------------------------------------------
	// リセット
	//--------------------------------------------------

	//仕事完了通知
	unitManager->FinishJob(this, target);
	//リセット
	target = nullptr;
	currentJob = JobType::None;
	status = Status::Normal;
	//待機登録
	unitManager->RegisterIdleUnit(this);
}

#pragma endregion