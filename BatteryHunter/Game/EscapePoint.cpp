#include "stdafx.h"
#include "EscapePoint.h"
#include "Player.h"

EscapePoint::EscapePoint()
{
	//脱出パッド
	m_modelRender.Init("Assets/modelData/stage/escape_pad.tkm");
	m_modelRender.Update();
}
EscapePoint::~EscapePoint()
{
}
void EscapePoint::SetPosition(const Vector3& pos)
{
	m_position = pos;
	m_modelRender.SetPosition(m_position);
	m_modelRender.Update();
}
//触れているか(XZは四角の範囲、高さは床の近く)
bool EscapePoint::IsTouched() const
{
	Vector3 p = m_player->GetPosition();
	float range = HALF_SIZE + PLAYER_RADIUS;

	bool inX = fabsf(p.x - m_position.x) <= range;
	bool inZ = fabsf(p.z - m_position.z) <= range;
	bool inY = fabsf(p.y - m_position.y) <= 80.0f;
	return inX && inZ && inY;
}
void EscapePoint::Update()
{
	if (m_player == nullptr) { m_player = FindGO<Player>("player"); }
	if (m_player == nullptr) { m_isActive = false; return; }

	//コアを持っている間だけ出現
	m_isActive = m_player->HasCoreBattery();
	if (!m_isActive) { return; }
	//脱出済みなら何もしない
	if (m_player->IsEscape()) { return; }

	//触れたら脱出(クリア判定はGame側)
	if (IsTouched()) {
		m_player->SetEscape(true);
	}
}
void EscapePoint::Render(RenderContext& rc)
{
	if (!m_isActive) { return; }
	m_modelRender.Draw(rc);
}