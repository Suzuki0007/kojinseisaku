#pragma once
#include "playerbase.h"
#include "camera.h"
class Player : public PlayerBase
{
	typedef PlayerBase base;
public:
	virtual bool Initialize();
	virtual bool Terminate();
	virtual bool Process();
	virtual bool Render();


	const VECTOR& GetInputVector() const { return _input_v; }
	float GetMoveSpeed() const { return _mv_speed; }
	auto GetLand() const { return _land; }
	void SetLand(bool land) { _land = land; }

	void SetCamera(Camera* cam)  override { _cam = cam; }

	bool AttackCapsule
	(
		VECTOR underpos,	// カプセルの下端座標
		VECTOR overpos,		// カプセルの上端座標
		float r,			// カプセルの半径
		int waittime,		// 攻撃が有効になるまでの時間
		int activetime,		// 攻撃が有効な時間
		int timespeed,		// 攻撃の進み時間
		bool follow,		// カメラ方向に追従するかどうか
		float damage,
		int framenum,
		VECTOR dir
	);

	bool PlayerMove(VECTOR v);

protected:
	Camera* _cam;
	float _mv_speed;
	VECTOR _input_v;
	// ジャンプ、重力関連
	bool _land; // 着地しているかどうか
	float _jump_height; // ジャンプの高さ
	float _gravity; // 重力

	bool _is_dashing;// ダッシュ中かどうか
	float _dash_speed;// ダッシュ速度
	float _dash_time;// ダッシュ継続時間
	float _dash_timer;// ダッシュ残り時間
	VECTOR _dash_direction;// ダッシュ方向

	// ドッジロール
	bool _is_rolling; // ドッジロール中かどうか
	float _roll_speed; // ドッジロール速度
	float _roll_time; // ドッジロール継続時間
	float _roll_timer; // ドッジロール残り時間
	VECTOR _roll_direction; // ドッジロール方向

	bool _jump_count; // ジャンプ回数
	float _air_control; // 空中制御力
};

