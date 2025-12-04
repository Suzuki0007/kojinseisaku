#include "player.h"
#include "appframe.h"

// プレイヤーの移動
bool Player::PlayerMove(VECTOR v)
{
	_pos.x += v.x;
	_pos.z += v.z;
	return true;
}

// 初期化
bool Player::Initialize()
{
	if(!base::Initialize()) { return false; }
	_handle = MV1LoadModel("res/Player/Player.mv1");
	_attach_index = -1;
	// ステータスを「無し」に設定
	_status = STATUS::NONE;
	// 再生時間の初期化
	_total_time = 0.0f;
	_play_time = 0.0f;
	// 位置、向きの初期化
	_pos = VGet(0.0f, 0.0f, 0.0f); // 初期位置が同じだが、押し出され処理のおかげで位置がずれる
	_dir = VGet(0.0f, 0.0f, -1.0f);// キャラモデルはデフォルトで-Z方向を向いている
	// 腰位置の設定
	_col_sub_y = 40.0f;
	// コリジョン半径の設定
	_collision_r = 30.0f;
	_collision_weight = 10.0f;
	_cam = nullptr;
	_mv_speed = 6.0f;
	// ジャンプ、重力関連初期化
	_land = true;
	_jump_height = 20;
	_gravity = 0.0f;
	// ダッシュ関連初期化
	_is_dashing = false;
	_dash_speed = 30.0f;
	_dash_time = 12.0f;
	_dash_timer = 0.0f;
	_dash_direction = VGet(0.0f, 0.0f, 0.0f);

	// ドッジロール関連初期化
	_is_rolling = false;						// ドッジロール中かどうか
	_roll_speed = 14.0f;						// ドッジロール速度
	_roll_time = 14.0f;						// ドッジロール継続時間
	_roll_timer = 0.0f;						// ドッジロール残り時間
	_roll_direction = VGet(0.0f, 0.0f, 0.0f);	// ドッジロール方向

	_jump_count = true;
	_air_control = 1.0f;

	return true;
}

// 終了
bool Player::Terminate()
{
	base::Terminate();
	return true;
}

//// 攻撃用カプセル当たり判定
//bool Player::AttackCapsule(VECTOR underpos, VECTOR overpos, float r, int waittime, int activetime, int timespeed, bool follow, float damage, int framenum, VECTOR dir)
//{
//	//// 攻撃用カプセル当たり判定情報を追加
//	//ATTACKCOLLISION attackcapsule;
//	//attackcapsule.capsule.underpos = underpos;
//	//attackcapsule.capsule.overpos = overpos;
//	//attackcapsule.capsule.r = r;
//	//attackcapsule.capsule.modelhandle = _handle;
//	//attackcapsule.capsule.framenum = framenum;
//	//attackcapsule.waittime = waittime;
//}


// 計算処理
bool Player::Process()
{
	base::Process();
	int key = ApplicationBase::GetInstance()->GetKey();
	int trg = ApplicationBase::GetInstance()->GetTrg();

	// 処理前の位置を保存
	_old_pos = _pos;

	if(_land)
	{
		_gravity = 0.0f;
	}

	// 処理前のステータスを保存しておく
	CharaBase::STATUS old_status = _status;
	VECTOR v = { 0,0,0 };
	float length = 0.0f;

	// カメラの向いている角度を取得
	float sx = _cam->_v_pos.x - _cam->_v_target.x;
	float sz = _cam->_v_pos.z - _cam->_v_target.z;
	float camrad = atan2(sz, sx);
	float rad = 0.0f;

	if((key & (PAD_INPUT_7 | PAD_INPUT_8)) == 0)
	{
		// キャラ移動(カメラ設定に合わせて)

		// 移動方向を決める

		if(key & PAD_INPUT_DOWN)
		{
			v.x = 1;
		}
		if(key & PAD_INPUT_UP)
		{
			v.x = -1;
		}
		if(key & PAD_INPUT_LEFT)
		{
			v.z = -1;
		}
		if(key & PAD_INPUT_RIGHT)
		{
			v.z = 1;
		}

		// 回転前のローカル入力を保存（斜め判定に使う）
		_input_v = v;

		// vをrad分回転させる
		if(VSize(v) > 0.0f)
		{
			length = _mv_speed;
		}
		rad = atan2(v.z, v.x);
		v.x = cos(rad + camrad) * length;
		v.z = sin(rad + camrad) * length;
	}

	if(trg & PAD_INPUT_1)
	{
		if(_land == true)
		{
			// ジャンプ
			_jump_count = false;
			_gravity = _jump_height;
			_pos.y += _gravity;
			_status = STATUS::JUMP;
			_land = false;
		}
		else
		{
			// 空中かつダッシュしていない場合、ダッシュ開始
			if(!_is_dashing)
			{
				_is_dashing = true;
				_dash_timer = _dash_time;
				_status = STATUS::DASHING;
				// ダッシュ方向は現在の入力方向
				if(VSize(v) > 0.0f)
				{
					_dash_direction = v;
					_dash_direction.y = 0.0f;
					float dl = VSize(_dash_direction);
					if(dl > !0.0f)
					{
						_dash_direction.x /= dl;
						_dash_direction.z /= dl;
					}
				}
				else
				{
					_dash_direction = _dir;
					_dash_direction.y = 0.0f;
					float dl = VSize(_dash_direction);
					if(dl > !0.0f)
					{
						_dash_direction.x /= dl;
						_dash_direction.z /= dl; 
					}
					else
					{
						_dash_direction = VGet(0.0f, 0.0f, -1.0f);
					}
				}
			}

		}
	}

	// ドッジロール
	if(_land == true && (trg & PAD_INPUT_2) && !_is_rolling && !_is_dashing)
	{
		_is_rolling = true;
		_roll_timer = _roll_time;
		_status = STATUS::ROLLING;
		// ドッジロール方向は現在の入力方向
		VECTOR dir = { 0,0,0 };
		if(VSize(v) > 0.0f)
		{
			dir = v;
		}
		else
		{
			dir = _dir;
			dir.y = 0.0f;
			if(VSize(dir) <= 0.0f)
			{
				dir = VGet(0.0f, 0.0f, -1.0f);
			}
		}

		// 正規化
		float dl = VSize(dir);
		if(dl > 0.0f)
		{
			dir.x / dl;
			dir.z / dl;
		}

		_roll_direction = dir;
	}


	if(_land == false)
	{
		// 重力処理
		_gravity -= 0.98f; // 重力加速度
		_pos.y += _gravity;
		// 落下中か？
		if(_gravity < 0.0f)
		{
			_status = STATUS::FALL;
		}
		if(_pos.y <= 0.0f)
		{
			// 着地
			_pos.y = 0.0f;
			_land = true;
			_gravity = 0.0f;
			_jump_count = true;

			_is_dashing = false;
			_dash_timer = 0.0f;
		}

		// ダッシュ処理
		if(_is_dashing)
		{
			if(_dash_timer > 0.0f)
			{
				// ダッシュ継続（ダッシュ優先で移動）
				_pos.x += _dash_direction.x * _dash_speed;
				_pos.z += _dash_direction.z * _dash_speed;
				_dash_timer -= 1.0f;
			}
			else
			{
				// ダッシュ終了
				_is_dashing = false;
				_status = STATUS::FALL;
			}
		}
		else
		{
			// 空中通常移動（空中制御係数を適用）
			if(VSize(v) > 0.0f)
			{
				_pos.x += v.x * _air_control;
				_pos.z += v.z * _air_control;
				// 向き微調整（任意）
				_dir = v;
			}
		}
	}
	else
	{
		if(_is_rolling)
		{
			// ドッジロール処理
			if(_roll_timer > 0.0f)
			{
				// 減速しながら移動
				float ratio = _roll_timer / _roll_time;
				float speed = _roll_speed * (ratio * ratio);
				_pos.x += _roll_direction.x * speed;
				_pos.z += _roll_direction.z * speed;
				_dir = _roll_direction;
				_roll_timer -= 1.0f;
				_status = STATUS::ROLLING;
			}
			else
			{
				_is_rolling = false;
				_status = STATUS::WAIT;
			}
		}
		else
		{

			// 移動量をそのままキャラの向きにする
			if(VSize(v) > 0.0f)
			{
				_dir = v;
				_status = STATUS::WALK;
				PlayerMove(v);
			}
			else
			{
				_status = STATUS::WAIT;
				if(old_status == STATUS::FALL || old_status == STATUS::LANDING)
				{
					// 着地直後はWAITにしない
					_status = STATUS::LANDING;
				}
			}
		}

	}

	// ステータスが変わっていないか？
	if(old_status == _status)
	{
		//再生時間を進める
		_play_time += 0.5f;
		// 再生時間をランダムに揺らがせる
		switch(_status)
		{
			case STATUS::WAIT:
			{
				_play_time += (float)(rand() % 10) / 100.0f;// 0.00 ～ 0.09 の揺らぎ。積算するとずれが起きる
				break;
			}
		}
	}
	else
	{
		// アニメーションがアタッチされていたら、デタッチする
		if(_attach_index != -1)
		{
			MV1DetachAnim(_handle, _attach_index);
			_attach_index = -1;
		}
		// ステータスに合わせてアニメーションのアタッチ
		switch(_status)
		{
			case STATUS::WAIT:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_attack_charge_loop"), -1, FALSE);
				break;
			}
			case STATUS::WALK:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_move_run"), -1, FALSE);
				break;
			}
			case STATUS::JUMP:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_move_jump_f_start"), -1, FALSE);
				break;
			}
			case STATUS::FALL:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_move_jump_f_downloop"), -1, FALSE);
				break;
			}
			case STATUS::LANDING:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_move_land"), -1, FALSE);
				break;
			}
			case STATUS::DASHING:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_attack_charge_step"), -1, FALSE);
				break;
			}
			case STATUS::ROLLING:
			{
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_move_jump_f_uploop"), -1, FALSE);
				break;
			}
		}
		// アタッチしたアニメーションの総再生時間を取得する
		_total_time = MV1GetAttachAnimTotalTime(_handle, _attach_index);
		// 再生時間を初期化
		_play_time = 0.0f;
		// 再生時間をランダムにずらす
		switch(_status)
		{
			case STATUS::WAIT:
			{
				_play_time += rand() % 30; // 0 ～ 29 の揺らぎ
				break;
			}
		}
	}
	// 再生時間がアニメーションの総再生時間に達したら再生時間を0に戻す
	if(_play_time >= _total_time)
	{
		if(_status == STATUS::LANDING)
		{
			// 着地アニメーションが終わったらWAITに移行
			_status = STATUS::WAIT;
			// アタッチされているアニメーションをデタッチ
			if(_attach_index != -1)
			{
				MV1DetachAnim(_handle, _attach_index);
				_attach_index = -1;
			}
			// WAITアニメーションをアタッチ
			_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_attack_charge_loop"), -1, FALSE);
			// アタッチしたアニメーションの総再生時間を取得する
			_total_time = MV1GetAttachAnimTotalTime(_handle, _attach_index);
		}
		_play_time = 0.0f;
	}

	return true;
}

// 描画処理
bool Player::Render()
{
	base::Render();
	// 再生時間をセットする
	MV1SetAttachAnimTime(_handle, _attach_index, _play_time);

	// 位置
	MV1SetPosition(_handle, _pos);
	// 向きからY軸回転を算出
	VECTOR vrot = { 0,0,0, };
	vrot.y = atan2(_dir.x * -1, _dir.z * -1);// モデルが標準でどちらを向いているかで式が変わる(これは-zを向いている場合)
	MV1SetRotationXYZ(_handle, vrot);
	// 描画
	MV1DrawModel(_handle);

	return true;

}
