#include "stdafx.h"
#include "BackGround.h"
//ステージを管理するクラス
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
		physicsStaticObject[i].CreateFromModel(modelRender[i].GetModel(), modelRender[i].GetModel().GetWorldMatrix());
	}
}

BackGround::~BackGround()
{

}

void BackGround::Render(RenderContext& rc)
{
	modelRender[stage].Draw(rc);
	modelRender[shield].Draw(rc);
	modelRender[gaiso_building].Draw(rc);
	modelRender[room_complete].Draw(rc);
}