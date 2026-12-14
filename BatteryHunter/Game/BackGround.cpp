#include "stdafx.h"
#include "BackGround.h"
//ステージを管理するクラス
bool BackGround::Start()
{
	ApplySky();
	return true;
}
BackGround::BackGround()
{
	//コメントアウトする。
	//PhysicsWorld::GetInstance()->EnableDrawDebugWireFrame();
	
	//ステージ(仮)を読み込む
	//modelRender.Init("Assets/modelData/ground.tkm");
	//ステージ読み込み
	//modelRender.Init("Assets/modelData/stage/stage_8000.tkm");
	modelRender[stage].Init("Assets/modelData/stage/stage_Ver1.0.0.tkm");
	modelRender[shield].Init("Assets/modelData/stage/shield.tkm");
	modelRender[gaiso_building].Init("Assets/modelData/stage/gaiso_building.tkm");
	modelRender[room_complete].Init("Assets/modelData/stage/room_complete.tkm");

	for (int i = 0; i < Max; i++) {
		modelRender[i].Update();
	}
	//当たり判定は内外に合わせて作る
	UpdatePhysics();
}

BackGround::~BackGround()
{
	if (m_skyCube != nullptr) {
		DeleteGO(m_skyCube);
		m_skyCube = nullptr;
	}
}
void BackGround::SetInside(bool isInside)
{
	m_isInside = isInside;
	UpdatePhysics();
	ApplySky();
}

void BackGround::ApplySky()
{
	if (!m_isInside) {
		//外側:空がなければ作る
		if (m_skyCube == nullptr) {
			m_skyCube = NewGO<SkyCube>(0, "skycube");
			m_skyCube->SetLuminance(0.5f);
			m_skyCube->SetType(enSkyCubeType_Night);
		}
	}
	else {
		//内側:空があれば消す
		if (m_skyCube != nullptr) {
			DeleteGO(m_skyCube);
			m_skyCube = nullptr;	//忘れると二重削除になる
		}
	}
}
void BackGround::SetPhysics(int index, bool isOn)
{
	if (isOn && !m_physicsOn[index]) {
		physicsStaticObject[index].CreateFromModel(
			modelRender[index].GetModel(),
			modelRender[index].GetModel().GetWorldMatrix());
		m_physicsOn[index] = true;
	}
	else if (!isOn && m_physicsOn[index]) {
		physicsStaticObject[index].Release();
		m_physicsOn[index] = false;
	}
}

void BackGround::UpdatePhysics()
{
	bool isOutside = !m_isInside;

	//外側:ステージ・シールド・外装
	SetPhysics(stage, isOutside);
	SetPhysics(shield, isOutside);
	SetPhysics(gaiso_building, isOutside);
	//内側:部屋
	SetPhysics(room_complete, m_isInside);
}
void BackGround::Render(RenderContext& rc)
{
	if (!m_isInside) {
		modelRender[stage].Draw(rc);
		modelRender[shield].Draw(rc);
		modelRender[gaiso_building].Draw(rc);
	}
	else {
		modelRender[room_complete].Draw(rc);
	}
}