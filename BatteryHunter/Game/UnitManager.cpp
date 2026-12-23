#include "stdafx.h"
#include "UnitManager.h"
#include "Unit.h"
#include "Generator.h"
//ユニット管理クラス
UnitManager::UnitManager()
{
	///━━━━━━━
	/// 通常ユニット
	///━━━━━━━
	
	//基本ユニット
	m_unitParam[(int)Type::Basic] = {
		100,    //HP(耐久力)
		100.0f, //バッテリー
		1000.0f,//索敵範囲
		100.0f, //攻撃範囲
		5.0f,   //攻撃間隔
		5,      //攻撃力
		240.0f, //移動速度
		1.0f,   //移動消費
		2.0f,   //攻撃消費
		2.0f    //自己修復消費
	};
	//充電ユニット
	m_unitParam[(int)Type::Charger] = {
		100,    //HP(耐久力)
		100.0f, //バッテリー
		2000.0f,//索敵範囲
		0.0f,   //攻撃範囲
		0.0f,   //攻撃間隔
		0,      //攻撃力
		180.0f, //移動速度
		2.0f,   //移動消費
		0.0f,   //攻撃消費
		1.0f    //自己修復消費
	};

	///━━━━━━━
	/// 特殊ユニット
	///━━━━━━━

	//修理ユニット
	m_unitParam[(int)Type::Repair] = {
		100,    //HP(耐久力)
		100.0f, //バッテリー
		2000.0f,//索敵範囲
		0.0f,   //攻撃範囲
		0.0f,   //攻撃間隔
		0,      //攻撃力
		180.0f, //移動速度
		1.0f,   //移動消費
		0.0f,   //攻撃消費
		1.0f    //自己修復消費
	};

	///━━━━━━━
	/// ボスユニット
	///━━━━━━━
	
	//ボスユニット
	m_unitParam[(int)Type::Boss] = {
		1000,    //HP(耐久力)
		200.0f,  //バッテリー
		2500.0f, //索敵範囲
		1000.0f, //攻撃範囲
		15.0f,   //攻撃間隔
		50,      //攻撃力
		0.0f,    //移動速度
		0.0f,    //移動消費
		5.0f,    //攻撃消費
		10.0f    //自己修復消費
	};
    //レイトレーシング登録OFF
    basicModel.SetRaytracingWorld(false);
    basicStopModel.SetRaytracingWorld(false);
    for (int i = 0; i < 6; i++) { chargerModel[i].SetRaytracingWorld(false); }
    repairModel.SetRaytracingWorld(false);
    repairStopModel.SetRaytracingWorld(false);
    absorbLineModel.SetRaytracingWorld(false);
    ringModel[0].SetRaytracingWorld(false);
    ringModel[1].SetRaytracingWorld(false);
    beamModel.SetRaytracingWorld(false);

	//ユニットモデル読み込み
	//基本ユニット
    basicModel.Init("Assets/modelData/Unit/Unit_Normal.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_BASIC);
    basicStopModel.Init("Assets/modelData/Unit/Stop_Unit_Normal.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_BASIC);
    //充電ユニット(6個とも 10 → MAX_CHARGER)
    chargerModel[0].Init("Assets/modelData/Unit/Unit_charge_pack_0.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_CHARGER);
	chargerModel[1].Init("Assets/modelData/Unit/Unit_charge_pack_1.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_CHARGER);
	chargerModel[2].Init("Assets/modelData/Unit/Unit_charge_pack_2.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_CHARGER);
	chargerModel[3].Init("Assets/modelData/Unit/Unit_charge_pack_3.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_CHARGER);
	chargerModel[4].Init("Assets/modelData/Unit/Unit_charge_pack_4.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_CHARGER);
	chargerModel[5].Init("Assets/modelData/Unit/Unit_charge_pack_5.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_CHARGER);
	//修理ユニット
    repairModel.Init("Assets/modelData/Unit/Unit_repair.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_REPAIR);
    repairStopModel.Init("Assets/modelData/Unit/Stop_Unit_repair.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_REPAIR);
	//ボスユニット
	bossModel.Init("Assets/modelData/Unit/Unit_Boss.tkm",nullptr, 0, enModelUpAxisZ, false);
	bossStopModel.Init("Assets/modelData/Unit/Stop_Unit_Boss.tkm", nullptr, 0, enModelUpAxisZ, false);

    //ボスビーム(仮: 基本ユニットのモデルを伸ばして使う)
    beamModel.Init("Assets/modelData/Unit/Box.tkm", nullptr, 0, enModelUpAxisZ, false);
    //EMPパルス・緊急充電の範囲(仮: 基本ユニットのモデルを伸ばして使う)
    ringModel[0].Init("Assets/modelData/Unit/Box.tkm", nullptr, 0, enModelUpAxisZ, false, 4);
    ringModel[1].Init("Assets/modelData/Unit/Box.tkm", nullptr, 0, enModelUpAxisZ, false, 4);
    //電力吸収ライン
    absorbLineModel.Init("Assets/modelData/Unit/Box.tkm", nullptr, 0, enModelUpAxisZ, false, MAX_ABSORB_LINES);

    //ボスビームのエフェクト
    EffectEngine::GetInstance()->ResistEffect(
        BEAM_EFFECT_ID, u"Assets/modelData/effect/Boss_Attack_Beam.efkefc");
    beamEffect.Init(BEAM_EFFECT_ID);

    //緊急充電のエフェクト
    EffectEngine::GetInstance()->ResistEffect(
        ORB_EFFECT_ID, u"Assets/modelData/effect/Absorb_Orb.efkefc");
    absorbOrbEffect.Init(ORB_EFFECT_ID);

    EffectEngine::GetInstance()->ResistEffect(
        LINE_EFFECT_ID, u"Assets/modelData/effect/Absorb_Line.efkefc");
    for (int i = 0; i < MAX_LINE_EFFECT; i++)
    {
        absorbLineEffect[i].Init(LINE_EFFECT_ID);
    }
    //EMPパルスのエフェクト
    EffectEngine::GetInstance()->ResistEffect(
        EMP_EFFECT_ID, u"Assets/modelData/effect/Boss_Attack_EMP.efkefc");
    empEffect.Init(EMP_EFFECT_ID);
    InitFx();
}
UnitManager::~UnitManager()
{
    // 管理しているユニットをすべて削除
    for (Unit* unit : m_units)
    {
        if (unit != nullptr)
        {
            DeleteGO(unit);
        }
    }

    // 登録情報を破棄
    m_units.clear();
    m_grid.clear();
    m_jobs.clear();
    m_idleChargers.clear();
    m_idleRepairs.clear();

    bossUnit = nullptr;
    StopAllFx();
}
void UnitManager::Update()
{
    //ビームのエフェクトは1フレームにつき1コマ進むので、同じ数を数える
    if (beamEffectPlaying) { beamFrame++; }
    //未担当ジョブへ担当者割り当て
    AssignJobs();

    BuildGrid();

    //ユニット生産
    UpdateProduction();

    UpdateFx();
}
//生成
Unit* UnitManager::SpawnUnit(Type type,float x,float y,float z)
{
	Unit* unit =
		NewGO<Unit>(0, "unit");
	unit->SetUp(type, x, y, z);
	m_units.push_back(unit);

    if (type == Type::Boss)
    {
        bossUnit = unit;
    }
	return unit;
}
//削除
void UnitManager::RemoveUnit(Unit* unit)
{
    auto it = std::find(m_units.begin(), m_units.end(), unit);
    if (it == m_units.end()) { return; }   //二重削除防止

    //①待機リストから外す
    RemoveIdleUnit(unit);

    //②このユニットを対象にしたジョブを消し、担当者は待機に戻す
    for (auto jobIt = m_jobs.begin(); jobIt != m_jobs.end(); )
    {
        if (jobIt->type != JobType::Generator && jobIt->target == unit)
        {
            Unit* worker = jobIt->worker;
            if (worker != nullptr && worker != unit)
            {
                worker->ResetJob();
                if (worker->GetStatus() == Status::Normal) { RegisterIdleUnit(worker); }
            }
            jobIt = m_jobs.erase(jobIt);
        }
        else { ++jobIt; }
    }

    //③このユニットが担当だったジョブは担当なしに戻す
    for (auto& job : m_jobs)
    {
        if (job.worker == unit) { job.worker = nullptr; }
    }

    //④ほかのユニットの target に残っていたら外す
    for (auto other : m_units)
    {
        if (other != unit && other->GetTarget() == unit)
        {
            other->ResetJob();
            if (other->GetStatus() == Status::Normal) { RegisterIdleUnit(other); }
        }
    }

    DeleteGO(unit);
    m_units.erase(it);

    if (unit == bossUnit)
    {
        bossUnit = nullptr;
        HideBossEffects();
    }
}
//近くのユニット取得
void UnitManager::GetNearUnits(
    const Vector3& pos,
    float range,
    std::vector<Unit*>& result,
    int maxCount)
{
    result.clear();

    const float rangeSq =
        range * range;

    int cellX =
        (int)floor(pos.x / CELL_SIZE);

    int cellZ =
        (int)floor(pos.z / CELL_SIZE);

    for (int z = -1; z <= 1; z++)
    {
        for (int x = -1; x <= 1; x++)
        {
            CellKey key;

            key.x = cellX + x;
            key.z = cellZ + z;

            auto it =
                m_grid.find(key);

            if (it == m_grid.end())
            {
                continue;
            }

            for (auto unit : it->second)
            {
                if (unit == nullptr)
                {
                    continue;
                }

                Vector3 diff =
                    unit->GetPosition() -
                    pos;

                if (diff.LengthSq() <= rangeSq)
                {
                    result.push_back(unit);

                    if ((int)result.size()
                        >= maxCount)
                    {
                        return;
                    }
                }
            }
        }
    }
}
//種類別パラメーター取得
const UnitParam& UnitManager::GetParam(Type type)const
{
	return m_unitParam[(int)type];
}
//描画処理
void UnitManager::Render(RenderContext& rc)
{
    //=================================================
    // インスタンス番号
    //=================================================

    int basicIndex = 0;
    int basicStopIndex = 0;

    int chargerIndex[6] = {};

    int repairIndex = 0;
    int repairStopIndex = 0;

    //=================================================
    // インスタンス登録
    //=================================================

    for (auto unit : m_units)
    {
        switch (unit->GetType())
        {
        case Type::Basic:
        {
            if (unit->GetStatus() == Status::Stop)
            {
                if (basicStopIndex >= MAX_BASIC) { break; }
                basicStopModel.UpdateInstancingData(
                    basicStopIndex++,
                    unit->GetPosition(),
                    unit->GetRotation(),
                    g_vec3One
                );
            }
            else
            {
                if (basicIndex >= MAX_BASIC) { break; }
                basicModel.UpdateInstancingData(
                    basicIndex++,
                    unit->GetPosition(),
                    unit->GetRotation(),
                    g_vec3One
                );
            }
        }
        break;

        case Type::Charger:
        {
            int level = unit->GetBatteryLevel();

            if (level < 0) level = 0;
            if (level > 5) level = 5;

            if (chargerIndex[level] >= MAX_CHARGER) { break; }
            chargerModel[level].UpdateInstancingData(
                chargerIndex[level]++,
                unit->GetPosition(),
                unit->GetRotation(),
                g_vec3One
            );
        }
        break;

        case Type::Repair:
        {
            if (unit->GetStatus() == Status::Stop)
            {
                if (repairStopIndex >= MAX_REPAIR) { break; }
                repairStopModel.UpdateInstancingData(
                    repairStopIndex++,
                    unit->GetPosition(),
                    unit->GetRotation(),
                    g_vec3One
                );
            }
            else
            {
                if (repairIndex >= MAX_REPAIR) { break; }
                repairModel.UpdateInstancingData(
                    repairIndex++,
                    unit->GetPosition(),
                    unit->GetRotation(),
                    g_vec3One
                );
            }
        }
        break;
        }
    }

    //=================================================
    // 描画
    //=================================================

    if (basicIndex > 0)
    {
        basicModel.Draw(rc);
    }

    if (basicStopIndex > 0)
    {
        basicStopModel.Draw(rc);
    }

    for (int i = 0; i < 6; i++)
    {
        if (chargerIndex[i] > 0)
        {
            chargerModel[i].Draw(rc);
        }
    }

    if (repairIndex > 0)
    {
        repairModel.Draw(rc);
    }

    if (repairStopIndex > 0)
    {
        repairStopModel.Draw(rc);
    }
    if (bossUnit != nullptr)
    {
        ModelRender* model = nullptr;

        if (bossUnit->GetStatus() == Status::Stop)
        {
            model = &bossStopModel;
        }
        else
        {
            model = &bossModel;
        }

        model->SetPosition(
            bossUnit->GetPosition()
        );

        model->SetRotation(
            bossUnit->GetRotation()
        );
        model->Update();

        model->Draw(rc);
    }

    //リング(正方形の枠を4本の辺で描く)
    for (int id = 0; id < 2; id++)
    {
        const RingData& ring = m_rings[id];
        if (!ring.visible) { continue; }

        const float s = 50.0f;              //モデルの大きさ
        const float r = ring.radius;
        const float len = (r * 2.0f + ring.width) / s;
        const float w = ring.width / s;
        const float t = 10.0f / s;          //厚み
        const float y = 10.0f;              //高さ
        const Vector3 c = ring.center;
        Quaternion noRot;                   //回転なし

        //X方向の辺(手前・奥)
        ringModel[id].UpdateInstancingData(0, Vector3(c.x, y, c.z - r), noRot, Vector3(len, t, w));
        ringModel[id].UpdateInstancingData(1, Vector3(c.x, y, c.z + r), noRot, Vector3(len, t, w));
        //Z方向の辺(左・右)
        ringModel[id].UpdateInstancingData(2, Vector3(c.x - r, y, c.z), noRot, Vector3(w, t, len));
        ringModel[id].UpdateInstancingData(3, Vector3(c.x + r, y, c.z), noRot, Vector3(w, t, len));

        ringModel[id].Draw(rc);
    }

    //電力吸収ライン
    int lineCount = 0;
    //吸収ラインのエフェクト
    UpdateAbsorbLineEffects();
    if (empEffectPlaying)
    {
        empEffect.Update();
        empFrame++;
        //エフェクトが最後まで進んだら終わり
        if (empFrame >= EMP_EFFECT_FRAMES) { empEffectPlaying = false; }
    }
    if (lineCount > 0)
    {
        absorbLineModel.Draw(rc);
    }
    m_absorbLines.clear();
}
//ジョブ追加
void UnitManager::AddJob(JobType type,Unit* target)
{
    if (target == nullptr && type != JobType::Generator)
    {
        return;
    }

    //--------------------------------
    // 重複防止
    //--------------------------------

    for (auto& job : m_jobs)
    {
        if (job.type == type && job.target == target)
        {
            return;
        }
    }

    //--------------------------------
    // ジョブ作成
    //--------------------------------

    Job job;

    job.type = type;
    job.target = target;

    m_jobs.push_back(job);
}
//ジョブ完了
void UnitManager::FinishJob(Unit* worker,Unit* target)
{
    auto it = std::remove_if(
            m_jobs.begin(),
            m_jobs.end(),
            [worker, target]
            (const Job& job)
            {
                if (job.type == JobType::Generator)
                {
                    return
                        job.worker == worker;
                }

                return
                    job.worker == worker &&
                    job.target == target;
            });

    m_jobs.erase(it,m_jobs.end());
}
//待機ユニット登録
void UnitManager::RegisterIdleUnit(Unit* unit)
{
    if (unit == nullptr){ return; }

    switch (unit->GetType())
    {
    case Type::Charger:
        for (auto idle : m_idleChargers)
        {
            if (idle == unit) { return; }
        }
        m_idleChargers.push_back(unit);
        break;

    case Type::Repair:
        for (auto idle : m_idleRepairs)
        {
            if (idle == unit) { return; }
        }
        m_idleRepairs.push_back(unit);
        break;
    }
}
//担当ユニット停止
void UnitManager::WorkerStopped(Unit* worker)
{
    RemoveIdleUnit(worker);
    for (auto& job : m_jobs)
    {
        if (job.worker == worker)
        {
            //担当解除
            job.worker = nullptr;
        }
    }
}
//ジョブ割り当て
void UnitManager::AssignJobs()
{
    for (auto& job : m_jobs)
    {
        //--------------------------------
        // 既に担当あり
        //--------------------------------

        if (job.worker != nullptr)
        {
            continue;
        }
        //対象が消えているジョブは担当させない
        if (job.type != JobType::Generator && !IsAlive(job.target)) { continue; }
        //発電機担当
        if (job.type == JobType::Generator)
        {
            if (m_idleRepairs.empty())
            {
                continue;
            }

            Unit* repair = m_idleRepairs.back();

            m_idleRepairs.pop_back();

            job.worker = repair;

            repair->SetTarget(nullptr);

            repair->SetJob(job.type);
        }

        //--------------------------------
        // 充電ユニット担当
        //--------------------------------

        else if (job.type ==
            JobType::StopUnit)
        {
            if (m_idleChargers.empty())
            {
                continue;
            }

            Unit* charger =
                m_idleChargers.back();

            m_idleChargers.pop_back();

            job.worker =
                charger;

            charger->SetTarget(job.target);
            charger->SetJob(job.type);
        }

        //--------------------------------
        // 修理ユニット担当
        //--------------------------------

        else if (job.type ==
            JobType::SelfRepairUnit)
        {
            if (m_idleRepairs.empty())
            {
                continue;
            }

            Unit* repair =
                m_idleRepairs.back();

            m_idleRepairs.pop_back();

            job.worker =
                repair;

            repair->SetTarget(job.target);
            repair->SetJob(job.type);
        }
    }
}

void UnitManager::BuildGrid()
{
    m_grid.clear();

    for (auto unit : m_units)
    {
        CellKey key;

        key.x =
            (int)floor(
                unit->GetPosition().x /
                CELL_SIZE);

        key.z =
            (int)floor(
                unit->GetPosition().z /
                CELL_SIZE);

        m_grid[key].push_back(unit);
    }
}

void UnitManager::ShowBeam(
    const Vector3& pos,
    const Quaternion& rot,
    const Vector3& scale)
{
    beamModel.SetPosition(pos);
    beamModel.SetRotation(rot);
    beamModel.SetScale(scale);
    beamModel.Update();
    beamVisible = true;
}

void UnitManager::HideBeam()
{
    beamVisible = false;
}

void UnitManager::ShowRing(int id, const Vector3& center, float radius, float width)
{
    if (id < 0 || id >= 2) { return; }
    m_rings[id].visible = true;
    m_rings[id].center = center;
    m_rings[id].radius = radius;
    m_rings[id].width = width;
}
void UnitManager::HideRing(int id)
{
    if (id < 0 || id >= 2) { return; }
    m_rings[id].visible = false;
}
void UnitManager::AddAbsorbLine(const Vector3& from, const Vector3& to)
{
    if ((int)m_absorbLines.size() >= MAX_ABSORB_LINES) { return; }
    m_absorbLines.push_back({ from, to });
}
void UnitManager::HideBossEffects()
{
    StopBeamEffect();
    StopEmpEffect();
    beamVisible = false;
    m_rings[0].visible = false;
    m_rings[1].visible = false;
    m_absorbLines.clear();
    HideShield();
}
//種類ごとの数(停止中も枠を使うので含める)
int UnitManager::CountUnits(Type type) const
{
    int count = 0;
    for (auto unit : m_units)
    {
        if (unit->GetType() == type) { count++; }
    }
    return count;
}
//出現位置(マップ外周寄りの円周上)
Vector3 UnitManager::GetSpawnPosition() const
{
    const float angle = (rand() % 3600) / 3600.0f * 2.0f * 3.14159265f;
    const float radius = 3000.0f + (float)(rand() % 700);
    return Vector3(cosf(angle) * radius, 0.0f, sinf(angle) * radius);
}
//通常ユニット生産(基本・充電)
bool UnitManager::TryProduceNormal()
{
    const bool wantCharger = (m_normalCount % CHARGER_EVERY) == (CHARGER_EVERY - 1);
    Type type = wantCharger ? Type::Charger : Type::Basic;

    auto isFull = [this](Type t)
        {
            if (t == Type::Basic) { return CountUnits(t) >= LIMIT_BASIC; }
            if (t == Type::Charger) { return CountUnits(t) >= LIMIT_CHARGER; }
            return true;
        };

    //上限なら、もう一方の種類を試す
    if (isFull(type))
    {
        type = (type == Type::Basic) ? Type::Charger : Type::Basic;
        if (isFull(type)) { return false; } //両方上限なら生産停止
    }

    const Vector3 pos = GetSpawnPosition();
    SpawnUnit(type, pos.x, pos.y, pos.z);
    PlayFx(FxType::Summon, pos, Quaternion(), 10.0f);
    m_normalCount++;
    return true;
}
//特殊ユニット生産(修理)
bool UnitManager::TryProduceSpecial(bool generatorRunning)
{
    //上限
    if (CountUnits(Type::Repair) >= LIMIT_REPAIR) { return false; }

    //停止中はボスの電力を消費(足りなければ待つ。ボス不在なら消費なし)
    if (!generatorRunning && bossUnit != nullptr)
    {
        const float cost = GetParam(Type::Boss).battery * SPECIAL_POWER_COST_RATE;
        if (!bossUnit->UseBattery(cost)) { return false; }
    }

    const Vector3 pos = GetSpawnPosition();
    SpawnUnit(Type::Repair, pos.x, pos.y, pos.z);
    PlayFx(FxType::Summon, pos, Quaternion(), 10.0f);
    return true;
}
//ユニット生産
void UnitManager::UpdateProduction()
{
    if (m_generator == nullptr)
    {
        m_generator = FindGO<Generator>("generator");
        if (m_generator == nullptr) { return; }
    }

    const float dt = g_gameTime->GetFrameDeltaTime();
    const bool running = (m_generator->GetState() == GeneratorState::Running);

    //起動中はボスの電力が回復(停止中は回復しない)
    if (running && bossUnit != nullptr && bossUnit->GetStatus() != Status::Stop)
    {
        bossUnit->RecoverBattery(
            GetParam(Type::Boss).battery * POWER_RECOVER_RATE * dt);
    }

    //----- 通常ユニット(起動中のみ) -----
    if (running)
    {
        m_normalTimer += dt;
        if (m_normalTimer >= NORMAL_INTERVAL)
        {
            //成功したらリセット。上限のときは待機して、空いたらすぐ生産
            if (TryProduceNormal()) { m_normalTimer = 0.0f; }
            else { m_normalTimer = NORMAL_INTERVAL; }
        }
    }
    else
    {
        //停止中は止める(再起動直後にまとめて出ないようにリセット)
        m_normalTimer = 0.0f;
    }

    //----- 特殊ユニット -----
    const float interval = running ? SPECIAL_INTERVAL_RUN : SPECIAL_INTERVAL_STOP;
    m_specialTimer += dt;
    if (m_specialTimer >= interval)
    {
        if (TryProduceSpecial(running)) { m_specialTimer = 0.0f; }
        else { m_specialTimer = interval; }
    }
}
//存在確認
bool UnitManager::IsAlive(const Unit* unit) const
{
    if (unit == nullptr) { return false; }
    return std::find(m_units.begin(), m_units.end(), unit) != m_units.end();
}
//待機リストから外す
void UnitManager::RemoveIdleUnit(Unit* unit)
{
    m_idleChargers.erase(
        std::remove(m_idleChargers.begin(), m_idleChargers.end(), unit),
        m_idleChargers.end());
    m_idleRepairs.erase(
        std::remove(m_idleRepairs.begin(), m_idleRepairs.end(), unit),
        m_idleRepairs.end());
}
//ビームエフェクト再生(溜め開始時)
void UnitManager::PlayBeamEffect(const Vector3& pos, const Quaternion& rot, const Vector3& scale)
{
    beamEffect.SetPosition(pos);
    beamEffect.SetRotation(rot);
    beamEffect.SetScale(scale);
    beamEffect.Play();
    beamEffect.Update();
    beamFrame = 1;
    beamEffectPlaying = true;
}
//位置・向きの更新(毎フレーム)
void UnitManager::UpdateBeamEffect(const Vector3& pos, const Quaternion& rot, const Vector3& scale)
{
    if (!beamEffectPlaying) { return; }
    beamEffect.SetPosition(pos);
    beamEffect.SetRotation(rot);
    beamEffect.SetScale(scale);
    beamEffect.Update();
}
//停止
void UnitManager::StopBeamEffect()
{
    if (!beamEffectPlaying) { return; }
    beamEffect.Stop();
    beamEffectPlaying = false;
    StopAbsorbOrb();
    for (int i = 0; i < MAX_LINE_EFFECT; i++)
    {
        if (absorbLinePlaying[i])
        {
            absorbLineEffect[i].Stop();
            absorbLinePlaying[i] = false;
        }
    }
}
//吸収の玉を出す(緊急充電の開始時)
void UnitManager::PlayAbsorbOrb(const Vector3& bossPos)
{
    Vector3 pos = bossPos;
    pos.y += ORB_EFFECT_HEIGHT;
    absorbOrbEffect.SetPosition(pos);
    absorbOrbEffect.SetScale(Vector3(ORB_EFFECT_SCALE, ORB_EFFECT_SCALE, ORB_EFFECT_SCALE));
    absorbOrbEffect.Play();
    absorbOrbEffect.Update();
    absorbOrbPlaying = true;
}
//玉の位置更新(毎フレーム)
void UnitManager::UpdateAbsorbOrb(const Vector3& bossPos)
{
    if (!absorbOrbPlaying) { return; }
    Vector3 pos = bossPos;
    pos.y += ORB_EFFECT_HEIGHT;
    absorbOrbEffect.SetPosition(pos);
    absorbOrbEffect.SetScale(Vector3(ORB_EFFECT_SCALE, ORB_EFFECT_SCALE, ORB_EFFECT_SCALE));
    absorbOrbEffect.Update();
}
//玉を消す
void UnitManager::StopAbsorbOrb()
{
    if (!absorbOrbPlaying) { return; }
    absorbOrbEffect.Stop();
    absorbOrbPlaying = false;
}
//吸収ラインのエフェクト(その フレームの吸収ラインに合わせて出す)
void UnitManager::UpdateAbsorbLineEffects()
{
    const int count = (int)m_absorbLines.size();

    for (int i = 0; i < MAX_LINE_EFFECT; i++)
    {
        //使うライン
        if (i < count)
        {
            //ユニット側(低い位置)から、玉の上端へ向ける
            const Vector3 from = m_absorbLines[i].first + Vector3(0.0f, LINE_EFFECT_HEIGHT, 0.0f);
            Vector3 to = m_absorbLines[i].second;
            to.y += ORB_TOP_HEIGHT;

            Vector3 diff = to - from;
            const float len = diff.Length();   //高さも含めた長さ

            //近すぎるときは消す
            if (len < 1.0f)
            {
                if (absorbLinePlaying[i])
                {
                    absorbLineEffect[i].Stop();
                    absorbLinePlaying[i] = false;
                }
                continue;
            }
            Vector3 dir = diff;
            dir.Normalize();

            //左右の向き
            Vector3 flat = dir;
            flat.y = 0.0f;
            const float flatLen = flat.Length();

            Quaternion rot;
            if (flatLen > 0.0001f)
            {
                flat /= flatLen;
                rot.SetRotationYFromDirectionXZ(flat);

                //上向きの傾き(横向きの軸まわりに回す)
                Vector3 right = { 1.0f, 0.0f, 0.0f };
                rot.Apply(right);
                Quaternion pitch;
                pitch.SetRotation(right, -atan2f(dir.y, flatLen));
                rot.Multiply(pitch);
            }
            else
            {
                //真上の場合
                rot.SetRotationDegX(-90.0f);
            }

            Vector3 pos = from;

            //太さは設定した値に、長さは距離に合わせて拡大
            const float widthScale = LINE_WIDTH / LINE_EFFECT_WIDTH;
            Vector3 scale(widthScale, widthScale, len / LINE_EFFECT_LENGTH);
            absorbLineEffect[i].SetPosition(pos);
            absorbLineEffect[i].SetRotation(rot);
            absorbLineEffect[i].SetScale(scale);

            if (!absorbLinePlaying[i])
            {
                absorbLineEffect[i].Play();
                absorbLinePlaying[i] = true;
            }
            absorbLineEffect[i].Update();
        }
        //使わないラインは止める
        else if (absorbLinePlaying[i])
        {
            absorbLineEffect[i].Stop();
            absorbLinePlaying[i] = false;
        }
    }
}
//EMPパルスのエフェクトを出す(radius=広がる最大の半径)
void UnitManager::PlayEmpEffect(const Vector3& pos, float radius)
{
    Vector3 p = pos;
    p.y += EMP_EFFECT_HEIGHT;
    //エフェクトの最大半径が、ゲームの半径に合うように拡大する
    const float s = radius / EMP_EFFECT_RADIUS;
    empEffect.SetPosition(p);
    empEffect.SetScale(Vector3(s, s, s));
    empEffect.Play();
    empEffect.Update();
    empFrame = 1;
    empEffectPlaying = true;
}
//EMPパルスのエフェクトを止める
void UnitManager::StopEmpEffect()
{
    if (!empEffectPlaying) { return; }
    empEffect.Stop();
    empEffectPlaying = false;
}
void UnitManager::InitFx()
{
    const char16_t* path[FX_COUNT] = {
        u"Assets/modelData/effect/Muzzle_Ring.efkefc",
        u"Assets/modelData/effect/Unit_Attack_Square.efkefc",
        u"Assets/modelData/effect/Repair_Scan.efkefc",
        u"Assets/modelData/effect/Summon_Instant.efkefc",
        u"Assets/modelData/effect/Unit_Hit.efkefc",
    };
    for (int t = 0; t < FX_COUNT; t++)
    {
        EffectEngine::GetInstance()->ResistEffect(FX_FIRST_ID + t, path[t]);
        for (int i = 0; i < FX_POOL; i++) { fxEffect[t][i].Init(FX_FIRST_ID + t); }
    }
    EffectEngine::GetInstance()->ResistEffect(
        SHIELD_ID, u"Assets/modelData/effect/Boss_Shield_Hex.efkefc");
    shieldEffect.Init(SHIELD_ID);
}

void UnitManager::PlayFx(FxType type, const Vector3& pos, const Quaternion& rot, float scale)
{
    //寿命(フレーム)
    const int life[FX_COUNT] = { 36, 50, 70, 40, 45 };
    const int t = (int)type;

    //空いている枠。なければ残りが一番短いもの
    int use = 0;
    for (int i = 0; i < FX_POOL; i++)
    {
        if (fxLeft[t][i] <= 0) { use = i; break; }
        if (fxLeft[t][i] < fxLeft[t][use]) { use = i; }
    }
    Effect& e = fxEffect[t][use];
    if (fxLeft[t][use] > 0) { e.Stop(); }

    e.SetPosition(pos);
    e.SetRotation(rot);
    e.SetScale(Vector3(scale, scale, scale));
    e.Play();
    e.Update();
    fxLeft[t][use] = life[t];
}

void UnitManager::UpdateFx()
{
    for (int t = 0; t < FX_COUNT; t++)
    {
        for (int i = 0; i < FX_POOL; i++)
        {
            if (fxLeft[t][i] <= 0) { continue; }
            fxEffect[t][i].Update();
            if (--fxLeft[t][i] <= 0) { fxEffect[t][i].Stop(); }
        }
    }
}

void UnitManager::ShowShield(const Vector3& pos)
{
    shieldEffect.SetPosition(pos);
    shieldEffect.SetScale(Vector3(SHIELD_SCALE, SHIELD_SCALE, SHIELD_SCALE));
    if (!shieldPlaying)
    {
        shieldEffect.Play();
        shieldPlaying = true;
    }
    shieldEffect.Update();
}

void UnitManager::HideShield()
{
    if (!shieldPlaying) { return; }
    shieldEffect.Stop();
    shieldPlaying = false;
}

void UnitManager::StopAllFx()
{
    for (int t = 0; t < FX_COUNT; t++)
    {
        for (int i = 0; i < FX_POOL; i++)
        {
            if (fxLeft[t][i] > 0) { fxEffect[t][i].Stop(); }
            fxLeft[t][i] = 0;
        }
    }
    HideShield();
}

//充電ライン(吸収ラインのエフェクトを使う)
void UnitManager::AddChargeLine(const Vector3& from, const Vector3& to)
{
    const float height = 70.0f; //線の高さ
    //吸収ライン側で足される高さを、先に引いておく
    AddAbsorbLine(
        from + Vector3(0.0f, height - LINE_EFFECT_HEIGHT, 0.0f),
        to + Vector3(0.0f, height - ORB_TOP_HEIGHT, 0.0f));
}