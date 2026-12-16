#pragma once
class Unit;
class Generator;
#include <unordered_map>
#include <cmath>

struct CellKey
{
	int x;
	int z;

	bool operator==(const CellKey& other) const
	{
		return x == other.x &&
			z == other.z;
	}
};

struct CellHash
{
	size_t operator()(const CellKey& key) const
	{
		return
			std::hash<int>()(key.x)
			^
			(std::hash<int>()(key.z) << 1);
	}
};

//ユニット性能データ
struct UnitParam
{
	//ステータス
	int hp;
	float battery;
	///索敵範囲
	float searchRange;
	///攻撃
	float attackRange;
	float attackInterval;
	int attackPower;
	///移動速度
	float moveSpeed;
	//消費
	float moveBatteryCost;
	float attackBatteryCost;
	float selfRepairBatteryCost;

};
//ユニット種類
enum class Type { 
	Basic,     //基本ユニット
	Charger,   //充電ユニット
	Repair,    //修理ユニット
	Boss,      //ボス
	Max
};
//ユニット状態
enum class Status {
	Normal,       //通常
	SelfRepair,   //自己修復中
	Stop,         //機能停止
	Charging,     //充電中
	Repairing,    //修理中
};
//仕事種類
enum class JobType
{
	None,          //仕事なし
	StopUnit,      //機能停止ユニット(残量電力0%)
	SelfRepairUnit,//自己修復ユニット(HP0%)
	Generator      //発電機(修理ユニット専用)
};
//仕事割り当て
struct Job
{
	//仕事種類
	JobType type;
	//対象
	Unit* target = nullptr;
	//担当者
	Unit* worker = nullptr;
};

///━━━━━━━━━━
/// ユニット管理クラス
/// 
/// ・生成
/// ・削除
/// ・検索
/// ・管理
///━━━━━━━━━━
class UnitManager :public IGameObject
{
public:
	UnitManager();
	~UnitManager();

	void Update();
	void Render(RenderContext& rc);

	//ユニット生成
	Unit* SpawnUnit(
		Type type,
		float x,
		float y,
		float z
	);
	//ユニット削除
	void RemoveUnit(Unit* unit);
	//全ユニット取得
	const std::vector<Unit*>& GetUnits()const
	{
		return m_units;
	}
	/// <summary>
	/// ユニット性能取得
	/// </summary>
	const UnitParam& GetParam(
		Type type
	)const;

	void BuildGrid();

	void GetNearUnits(
		const Vector3& pos,
		float range,
		std::vector<Unit*>& result,
		int maxCount = 4);

	/// <summary>
	/// ジョブ追加
	/// </summary>
	void AddJob(JobType type, Unit* target);
	/// <summary>
	/// ジョブ完了
	/// </summary>
	void FinishJob(Unit*worker,Unit* target);
	/// <summary>
	/// ジョブ割り当て
	/// </summary>
	void AssignJobs();
	/// <summary>
	/// 待機登録
	/// </summary>
	void RegisterIdleUnit(Unit* unit);
	/// <summary>
	/// 停止通知
	/// </summary>
	/// <param name="worker"></param>
	void WorkerStopped(Unit* worker);
	//ボスビーム表示
	void ShowBeam(
		const Vector3& pos,
		const Quaternion& rot,
		const Vector3& scale);
	void HideBeam();
	ModelRender beamModel;
	bool beamVisible = false;
	//リング表示(0=EMPパルス, 1=緊急充電の範囲)
	void ShowRing(int id, const Vector3& center, float radius, float width);
	void HideRing(int id);
	//電力吸収ライン(1フレームだけ表示)
	void AddAbsorbLine(const Vector3& from, const Vector3& to);
	//ボスの見た目をすべて消す
	void HideBossEffects();
	//ユニット生産(発電機の状態で変わる)
	void UpdateProduction();
	struct RingData
	{
		bool visible = false;
		Vector3 center;
		float radius = 0.0f;
		float width = 0.0f;
	};
	RingData m_rings[2];
	std::vector<std::pair<Vector3, Vector3>> m_absorbLines;

	ModelRender ringModel[2];   //リング(辺4本をインスタンスで描く)
	ModelRender absorbLineModel; //吸収ライン
	bool IsAlive(const Unit* unit) const;   //まだ存在するか
	void RemoveIdleUnit(Unit* unit);        //待機リストから外す
	//ボスビームのエフェクト
	void PlayBeamEffect(const Vector3& pos, const Quaternion& rot, const Vector3& scale);
	void UpdateBeamEffect(const Vector3& pos, const Quaternion& rot, const Vector3& scale);
	void StopBeamEffect();
	Effect beamEffect;
	bool beamEffectPlaying = false;
	static constexpr int BEAM_EFFECT_ID = 1;   //登録番号(重複しない番号に)
private:
	//ユニット一覧
	std::vector<Unit*>m_units;
	//仕事一覧
	std::vector<Job> m_jobs;
	//待機ユニット
	std::vector<Unit*>m_idleChargers;
	std::vector<Unit*>m_idleRepairs;
	//--------生産--------
	int CountUnits(Type type) const;
	bool TryProduceNormal();
	bool TryProduceSpecial(bool generatorRunning);
	Vector3 GetSpawnPosition() const;

	Generator* m_generator = nullptr;
	float m_normalTimer = 0.0f;
	float m_specialTimer = 0.0f;
	int   m_normalCount = 0;

	//生産の調整用
	static constexpr float NORMAL_INTERVAL = 15.0f;          //通常ユニット(起動中)
	static constexpr float SPECIAL_INTERVAL_RUN = 20.0f;    //特殊ユニット(起動中)
	static constexpr float SPECIAL_INTERVAL_STOP = 30.0f;   //特殊ユニット(停止中)
	static constexpr float SPECIAL_POWER_COST_RATE = 0.05f; //停止中の生産1回: 最大電力の5%
	static constexpr float POWER_RECOVER_RATE = 0.10f;      //起動中の回復: 毎秒 最大電力の10%
	static constexpr int   CHARGER_EVERY = 4;               //4体に1体が充電ユニット
	static constexpr int   LIMIT_BASIC = 100;
	static constexpr int   LIMIT_CHARGER = 50;
	static constexpr int   LIMIT_REPAIR = 10;

	//種別パラメーター
	UnitParam m_unitParam[(int)Type::Max];
private:

	static constexpr float CELL_SIZE = 400.0f;

	std::unordered_map<
		CellKey,
		std::vector<Unit*>,
		CellHash
	> m_grid;

	//インスタンス描画の上限(ここを変えれば増やせる)
	static constexpr int MAX_BASIC = 150;
	static constexpr int MAX_CHARGER = 40;   //充電ユニットは各レベルのモデルごとの上限
	static constexpr int MAX_REPAIR = 30;
	static constexpr int MAX_ABSORB_LINES = 100;
public:
	//ユニットモデル読み込み
	//基本ユニット
	ModelRender basicModel;
	ModelRender basicStopModel;
	//充電ユニット
	ModelRender chargerModel[6];
	//修理ユニット
	ModelRender repairModel;
	ModelRender repairStopModel;
	//ボスユニット
	ModelRender bossModel;
	ModelRender bossStopModel;
	Unit* bossUnit = nullptr;
};