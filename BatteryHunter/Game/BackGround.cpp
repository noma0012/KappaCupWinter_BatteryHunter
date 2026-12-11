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
	modelRender.Init("Assets/modelData/stage/stage_Ver1.0.0.tkm");
	modelRender.Update();
	physicsStaticObject.CreateFromModel(modelRender.GetModel(), modelRender.GetModel().GetWorldMatrix());
}

BackGround::~BackGround()
{

}

void BackGround::Render(RenderContext& rc)
{
	modelRender.Draw(rc);
}