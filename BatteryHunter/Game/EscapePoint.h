#pragma once

class Player;

//脱出地点。コア所持中のみ出現し、触れるとクリア
class EscapePoint : public IGameObject
{
public:
	EscapePoint();
	~EscapePoint();
	void Update();
	void Render(RenderContext& rc);
	//設置位置(床の上の中心)
	void SetPosition(const Vector3& pos);
	//出現中か
	bool IsActive() const { return m_isActive; }
private:
	//プレイヤーが触れているか
	bool IsTouched() const;

	ModelRender m_modelRender;
	Vector3     m_position;
	Player* m_player = nullptr;
	bool        m_isActive = false;

	//パッドの半分の幅(モデルは200×200)
	static constexpr float HALF_SIZE = 100.0f;
	//プレイヤーの半径(キャラコンと同じ値)
	static constexpr float PLAYER_RADIUS = 25.0f;
};