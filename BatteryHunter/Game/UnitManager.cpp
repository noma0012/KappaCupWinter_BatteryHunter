#include "stdafx.h"
#include "UnitManager.h"
#include "Unit.h"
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
		2000.0f,//索敵範囲
		100.0f, //攻撃範囲
		3.0f,   //攻撃間隔
		5,      //攻撃力
		240.0f, //移動速度
		1.0f,   //移動消費
		1.0f,   //攻撃消費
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
		1.0f,   //移動消費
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
		5000.0f, //索敵範囲
		1000.0f, //攻撃範囲
		15.0f,   //攻撃間隔
		50,      //攻撃力
		0.0f,    //移動速度
		0.0f,    //移動消費
		5.0f,    //攻撃消費
		10.0f    //自己修復消費
	};

	//ユニットモデル読み込み
	//基本ユニット
	basicModel.Init("Assets/modelData/Unit/Unit_Normal.tkm",nullptr,0,enModelUpAxisZ,true,50);
	basicStopModel.Init("Assets/modelData/Unit/Stop_Unit_Normal.tkm", nullptr, 0, enModelUpAxisZ, true, 50);
	//充電ユニット
	chargerModel[0].Init("Assets/modelData/Unit/Unit_charge_pack_0.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	chargerModel[1].Init("Assets/modelData/Unit/Unit_charge_pack_1.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	chargerModel[2].Init("Assets/modelData/Unit/Unit_charge_pack_2.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	chargerModel[3].Init("Assets/modelData/Unit/Unit_charge_pack_3.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	chargerModel[4].Init("Assets/modelData/Unit/Unit_charge_pack_4.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	chargerModel[5].Init("Assets/modelData/Unit/Unit_charge_pack_5.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	//修理ユニット
	repairModel.Init("Assets/modelData/Unit/Unit_repair.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	repairStopModel.Init("Assets/modelData/Unit/Stop_Unit_repair.tkm", nullptr, 0, enModelUpAxisZ, true, 10);
	//ボスユニット
	bossModel.Init("Assets/modelData/Unit/Unit_Boss.tkm",nullptr, 0, enModelUpAxisZ, true);
	bossStopModel.Init("Assets/modelData/Unit/Stop_Unit_Boss.tkm", nullptr, 0, enModelUpAxisZ, true);

}
UnitManager::~UnitManager()
{

}
void UnitManager::Update()
{
    //未担当ジョブへ担当者割り当て
    AssignJobs();

    BuildGrid();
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
	auto it = std::find(
		m_units.begin(),
		m_units.end(),
		unit
	);
	if (it != m_units.end())
	{
		DeleteGO(unit);
		m_units.erase(it);
	}
    if (unit == bossUnit)
    {
        bossUnit = nullptr;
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
    // 前フレームのインスタンス情報を消す
    //=================================================

    for (int i = 0; i < 50; i++)
    {
        basicModel.RemoveInstance(i);
        basicStopModel.RemoveInstance(i);
    }

    for (int lv = 0; lv < 6; lv++)
    {
        for (int i = 0; i < 10; i++)
        {
            chargerModel[lv].RemoveInstance(i);
        }
    }

    for (int i = 0; i < 10; i++)
    {
        repairModel.RemoveInstance(i);
        repairStopModel.RemoveInstance(i);
    }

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
                basicStopModel.UpdateInstancingData(
                    basicStopIndex++,
                    unit->GetPosition(),
                    unit->GetRotation(),
                    g_vec3One
                );
            }
            else
            {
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
                repairStopModel.UpdateInstancingData(
                    repairStopIndex++,
                    unit->GetPosition(),
                    unit->GetRotation(),
                    g_vec3One
                );
            }
            else
            {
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