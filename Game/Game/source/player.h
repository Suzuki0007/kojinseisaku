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

	// 攻撃用カプセル当たり判定
	bool AttackCapsule
	(
		VECTOR underpos,	// カプセルの下位置
		VECTOR overpos,		// カプセルの上下位置
		float r,			// 半径
		int waittime,		// 発生までの時間
		int activetime,		// 有効時間
		int timespeed,		// カプセルの伸縮速度
		bool follow,		// カプセルがキャラに追従するか		
		float damage,		// ダメージ量
		int framenum,		// ノックバックフレーム数
		VECTOR dir
	);

	bool PlayerMove(VECTOR v);

protected:
	Camera* _cam;
	float _mv_speed;
	VECTOR _input_v;
	
	bool _land;// 着地しているかどうか 
	float _jump_height; // ジャンプの高さ
	float _gravity; // 重力の強さ

	bool _is_dashing;// ダッシュ中かどうか
	float _dash_speed;
	float _dash_time;
	float _dash_timer;
	VECTOR _dash_direction;

	
	bool _is_rolling; 
	float _roll_speed; 
	float _roll_time; 
	float _roll_timer; 
	VECTOR _roll_direction; 

	bool _jump_count; 
	float _air_control; 

};

