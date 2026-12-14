#pragma once
class BackGround : public IGameObject
{
public:
	enum stage {
		stage,         //ステージ
		shield,        //シールド
		gaiso_building,//発電所
		room_complete, //発電所内
		Max
	};
	BackGround();
	~BackGround();

	void Render(RenderContext& rc);

	ModelRender modelRender[Max];
	PhysicsStaticObject physicsStaticObject[Max];
};