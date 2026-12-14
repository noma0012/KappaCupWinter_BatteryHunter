#pragma once
#include "nature/SkyCube.h"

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
	bool Start();

	void Render(RenderContext& rc);
	//発電所の内側にするか (true=内側・空なし / false=外側・空あり)
	void SetInside(bool isInside);
	bool IsInside() const { return m_isInside; }

	ModelRender modelRender[Max];
	PhysicsStaticObject physicsStaticObject[Max];
private:
	void ApplySky();	//空を作る/消す

	bool     m_isInside = true;	//★ここを true にすると内側から始まる
	SkyCube* m_skyCube = nullptr;
private:
	void UpdatePhysics();					//内外に合わせて当たり判定を作る/消す
	void SetPhysics(int index, bool isOn);	//1つ分の切り替え

	bool m_physicsOn[Max] = {};				//今、判定が有効か
};