#include "stdafx.h"
#include "Generator.h"
#include "Player.h"
#include "UnitManager.h"
#include "sound/SoundEngine.h"

//発電機を管理するクラス
Generator::Generator()
{
	//発電機ONモデル読み込み
	generatorONmodel.Init("Assets/modelData/Battery/generator_on.tkm", nullptr, 0, enModelUpAxisZ, false);
	//発電機OFFモデル読み込み
	generatorOFFmodel.Init("Assets/modelData/Battery/generator_off.tkm", nullptr, 0, enModelUpAxisZ, false);

	generatorONmodel.SetPosition(position);
	generatorOFFmodel.SetPosition(position);

	generatorONmodel.Update();
	generatorOFFmodel.Update();

	//物理
	physicsStaticObject.CreateFromModel(generatorONmodel.GetModel(), generatorONmodel.GetModel().GetWorldMatrix());

	player = FindGO<Player>("player");

	//稼働音/停止音/起動音読み込み
	g_soundEngine->ResistWaveFileBank(23, "Assets/sound/audiostock_385996.wav");
	g_soundEngine->ResistWaveFileBank(24, "Assets/sound/audiostock_118077.wav");
	g_soundEngine->ResistWaveFileBank(25, "Assets/sound/audiostock_1498489.wav");
	//最初は音量0でループ再生しておく(近づいたら聞こえる)。
	m_runSound = NewGO<SoundSource>(0);
	m_runSound->Init(23);
	m_runSound->SetVolume(0.0f);
	m_runSound->Play(true);
}
Generator::~Generator()
{
	//稼働音を削除する(再生も止まる)。
	if (m_runSound != nullptr) {
		DeleteGO(m_runSound);
		m_runSound = nullptr;
	}
}
//更新処理
void Generator::Update()
{
	if (player == nullptr) { player = FindGO<Player>("player"); }

	//範囲判定更新
	IsPlayerInRange();

	switch (state)
	{
	case GeneratorState::Running:
	{
		//発電機停止処理
		if (IsPlayerInRange())
		{
			stopGauge += 5.0f * g_gameTime->GetFrameDeltaTime();
		}
		else
		{
			//リセットなし
			stopGauge -= 2.0f * g_gameTime->GetFrameDeltaTime();
			if (stopGauge < 0.0f)
			{
				stopGauge = 0.0f;
			}
		}
		if (stopGauge >= stopGaugeMax)
		{
			stopGauge = stopGaugeMax;

			state = GeneratorState::Stopped;

			//停止音を鳴らす(ワンショット)。
			SoundSource* stopSound = NewGO<SoundSource>(0);
			stopSound->Init(24);
			stopSound->SetVolume(0.5f);
			stopSound->Play(false);

			stopTimer = 0.0f;

			needRepair = true;

			auto unitManager = FindGO<UnitManager>("unitManager");
			if (unitManager)
			{
				unitManager->AddJob(JobType::Generator, nullptr);
			}
		}
	}
	break;
	case GeneratorState::Stopped:
	{
		//停止中
		stopTimer += g_gameTime->GetFrameDeltaTime();

		//時間経過で自動復旧させたい場合はここ
	}
	break;
	case GeneratorState::Restarting:
		break;
	default:
		break;
	}
	//稼働音の音量を、プレイヤーとの距離で決める。
	if (m_runSound != nullptr)
	{
		float volume = 0.0f;
		//稼働中で、プレイヤーがいるときだけ鳴らす。
		if (state == GeneratorState::Running && player != nullptr)
		{
			Vector3 diff = player->GetPosition() - position;
			float dist = diff.Length();
			if (dist < hearRange)
			{
				//近いほど大きく、範囲の端で0になる。
				volume = (1.0f - dist / hearRange) * maxVolume;
			}
		}
		m_runSound->SetVolume(volume);
	}
	generatorONmodel.Update();
	generatorOFFmodel.Update();
}
//プレイヤー範囲取得
bool Generator::IsPlayerInRange()
{
	if (player == nullptr)
	{ isPlayerInRange = false; return false; }

	Vector3 diff = player->GetPosition() - position;
	isPlayerInRange = 
		diff.LengthSq() <=
		interactRange * interactRange;
	return isPlayerInRange;
}
//再起動
void Generator::RestartGenerator()
{
	state = GeneratorState::Running;

	//起動音を鳴らす(ワンショット)。
	SoundSource* startSound = NewGO<SoundSource>(0);
	startSound->Init(25);
	startSound->SetVolume(0.5f);
	startSound->Play(false);

	stopGauge = 0.0f;
	stopTimer = 0.0f;

	needRepair = false;

	//停止時間増加
	stopTime += 5.0f;

	if (stopTime > stopTimeMax)
	{
		stopTime = stopTimeMax;
	}
}
//描画処理
void Generator::Render(RenderContext& rc)
{
	switch (state)
	{
	case GeneratorState::Running:
		generatorONmodel.Draw(rc);
		break;
	case GeneratorState::Stopped:
		generatorOFFmodel.Draw(rc);
		break;
	case GeneratorState::Restarting:
		generatorOFFmodel.Draw(rc);
		break;
	default:
		break;
	}
}