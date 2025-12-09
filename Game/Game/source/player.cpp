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
	_collision_weight = 20.0f;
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
	_roll_speed = 20.0f;						// ドッジロール速度
	_roll_time = 14.0f;						// ドッジロール継続時間
	_roll_timer = 0.0f;						// ドッジロール残り時間
	_roll_direction = VGet(0.0f, 0.0f, 0.0f);	// ドッジロール方向

	_jump_count = true;
	_air_control = 1.0f;

	_air_attack_used = false;	// 空中攻撃フラグ初期化

	_axis_hold_count = 0;		// 十字キー水平入力保持カウント初期化
	_axis_lock = false;			// 十字キー水平入力ロックフラグ初期化
	_is_attack = false;			// 攻撃中フラグ初期化
	_hold_threshold = 15;		// 十字キー水平入力保持閾値設定
	return true;
}

// 終了
bool Player::Terminate()
{
	base::Terminate();
	return true;
}

// 攻撃アクション
bool Player::Attack()
{
	AttackCapsule
	(
		VGet(0.0f, 0.0f, 0.0f),		// カプセルの下位置(剣の根元)
		VGet(0.0f, 0.0f, 150.0f),	// カプセルの上位置(剣の先端)
		50.0f,						// 半径
		15,							// 発生までの時間
		10,							// 有効時間
		0,							// カプセルの伸縮速度
		true,						// カプセルがキャラに追従するか
		10.0f,						// ダメージ量
		10,							// ノックバックフレーム数
		_dir						// 攻撃方向
	);

	return true;
}

// 攻撃用カプセル当たり判定登録
bool Player::AttackCapsule(VECTOR underpos, VECTOR overpos, float r, int waittime, int activetime, int timespeed, bool follow, float damage, int framenum, VECTOR dir)
{
	// 攻撃用カプセル当たり判定情報を追加
	ATTACKCOLLISION attackcollision;
	attackcollision.capsule.underpos = underpos;
	attackcollision.capsule.overpos = overpos;
	attackcollision.capsule.r = r;
	if(follow)
	{
		attackcollision.capsule.modelhandle = _handle;
		attackcollision.capsule.framenum = MV1SearchFrame(_handle, "Character1_RightHandMiddle1"); // 右手中指先端に追従
	}
	attackcollision.waittime = waittime;		// 発生までの時間
	attackcollision.activetime = activetime;	// 有効時間
	attackcollision.damage = damage;			// ダメージ量
	attackcollision.follow = follow;			// 追従するかどうか
	attackcollision.attackChara = "Player";		// 攻撃をしたキャラクターの名前
	attackcollision.isHit = false;				// 当たっていない状態で追加

	_attack_collision.push_back(attackcollision);
	return true;
}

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

	// ヘルパー：角度を -PI..PI に丸める
	const float TWO_PI = PI * 2.0f;
	auto NormalizeAngle = [&](float a)->float {
		// a を -PI .. PI の範囲にする
		while(a > PI) a -= TWO_PI;
		while(a < -PI) a += TWO_PI;
		return a;
		};

	// 補間ターン速度（ラジアン／フレーム）: 小さくするとゆっくり回る
	const float AXIS_TURN_SPEED = 0.12f; // 調整可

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

		if(key & PAD_INPUT_5)
		{
			_axis_hold_count++;
			if(_axis_hold_count >= _hold_threshold)
			{
				_axis_lock = true;
			}
		}
		else
		{
			_axis_hold_count = 0;
			_axis_lock = false;
		}

		// vをrad分回転させる
		if(VSize(v) > 0.0f)
		{
			// 軸ロック中は移動速度を遅くする（倍率は調整可）
			const float AXIS_MOVE_MULT = 0.5f; // 例: 0.5 -> 半分の速さ
			length = _axis_lock ? _mv_speed * AXIS_MOVE_MULT : _mv_speed;
		}
		rad = atan2(v.z, v.x);

		// 十字キー水平入力ロック処理
		if(_axis_lock)
		{
			// 軸ロック：カメラ回転を無視してワールド軸（X,Z）に沿って移動させる
			// 十字キー入力から直接軸ベクトルを作成（X:左右, Z:前後）
			VECTOR axis_v = VGet(0.0f, 0.0f, 0.0f);
			if(key & PAD_INPUT_LEFT) axis_v.x = -0.1f;
			if(key & PAD_INPUT_RIGHT) axis_v.x = 0.1f;
			if(key & PAD_INPUT_UP) axis_v.z = 0.1f;
			if(key & PAD_INPUT_DOWN) axis_v.z = -0.1f;

			if(VSize(axis_v) > 0.0f)
			{
				// 対角移動時に速度が速くなりすぎないよう正規化
				axis_v = VNorm(axis_v);
				v.x = axis_v.x * length;
				v.z = axis_v.z * length;
			}
			else
			{
				v.x = 0.0f;
				v.z = 0.0f;
			}

			// 軸ロック中は向きをゆっくり回転させる（目標方向 = 今の移動方向）
			if(VSize(v) > 0.0f)
			{
				// 目標角度（移動方向）
				float target_yaw = atan2f(v.z, v.x);
				// 現在角度（_dir の向き）
				float current_yaw = atan2f(_dir.z, _dir.x);
				float delta = NormalizeAngle(target_yaw - current_yaw);

				// 角差に基づいて1フレーム分だけ回転
				if(fabsf(delta) <= AXIS_TURN_SPEED)
				{
					current_yaw = target_yaw;
				}
				else
				{
					current_yaw += (delta > 0.0f) ? AXIS_TURN_SPEED : -AXIS_TURN_SPEED;
				}
				// _dir を更新（高さ y は変えない）
				_dir.x = cosf(current_yaw);
				_dir.z = sinf(current_yaw);
			}
		}
		else
		{
			// 通常：カメラ方向に合わせて回転して移動
			v.x = cos(rad + camrad) * length;
			v.z = sin(rad + camrad) * length;
		}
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

					if(VSize(_dash_direction) > 0.0f)
					{
						_dash_direction = VNorm(_dash_direction);
					}
				}
				else
				{
					_dash_direction = _dir;
					_dash_direction.y = 0.0f;

					if(VSize(_dash_direction) > 0.0f)
					{
						_dash_direction = VNorm(_dash_direction);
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
	if(_land == true && (trg & PAD_INPUT_3) && !_is_rolling && !_is_dashing)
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
		if(VSize(dir) > 0.0f)
		{
			dir = VNorm(dir);
		}

		_roll_direction = dir;
	}

	// 攻撃入力（PAD_INPUT_4）: 押されたら攻撃モーションへ遷移し当たり判定を作成
	// 攻撃する
	if(trg & PAD_INPUT_2)
	{
		// 地上にいる場合、または空中で未使用の場合のみ攻撃可能
		if(_status != STATUS::ATTACK)
		{
			// 地上にいる場合は常に攻撃可能
			if(_land)
			{
				_status = STATUS::ATTACK;
				Attack();
			}
			// 空中にいて、まだ空中攻撃を使っていない場合のみ攻撃可能
			else if(!_air_attack_used)
			{
				_status = STATUS::ATTACK;
				Attack();
				_air_attack_used = true; // 空中攻撃を使用した
			}
		}
	}

	// 攻撃中は移動・ジャンプ処理をしない
	if(_status == STATUS::ATTACK)
	{
		// 攻撃時は前方に移動（地上・空中共通）
		// 攻撃アニメーションの前半だけ移動させる（再生時間が半分以下の場合）
		if(_play_time < _total_time * 0.5f)
		{
			float attack_move_speed; // 攻撃時の前進速度（必要に応じて調整）
			if(_land)
			{
				attack_move_speed = 5.0f;  // 地上攻撃の速度
			}
			else
			{
				attack_move_speed = 8.0f;  // 空中攻撃の速度（この値を変更）
			}
			VECTOR forward_dir = VNorm(_dir); // キャラの向き方向を正規化
			_pos.x += forward_dir.x * attack_move_speed;
			_pos.z += forward_dir.z * attack_move_speed;
		}

		// 空中で攻撃している場合は重力を適用
		if(!_land)
		{
			_gravity -= 0.5f; // 重力加速度
			_pos.y += _gravity;

			// 地面に着いたか確認
			if(_pos.y <= 0.0f)
			{
				_pos.y = 0.0f;
				_land = true;
				_gravity = 0.0f;
				_jump_count = true;

				// 着地したら空中攻撃フラグをリセット
				_air_attack_used = false;
			}
		}
		// 攻撃アニメーション再生中のみ処理（状態遷移は後述の_play_time判定で行う）
	}
	else if(_land == false)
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

			// 着地したら空中攻撃フラグをリセット
			_air_attack_used = false;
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
				// 向き微調整（軸ロック中はゆっくり回す）
				if(_axis_lock)
				{
					// 軸ロック中は v の向きへ滑らかに回転（同様の処理を使う）
					float target_yaw = atan2f(v.z, v.x);
					float current_yaw = atan2f(_dir.z, _dir.x);
					float delta = NormalizeAngle(target_yaw - current_yaw);
					if(fabsf(delta) <= AXIS_TURN_SPEED)
					{
						current_yaw = target_yaw;
					}
					else
					{
						current_yaw += (delta > 0.0f) ? AXIS_TURN_SPEED : -AXIS_TURN_SPEED;
					}
					_dir.x = cosf(current_yaw);
					_dir.z = sinf(current_yaw);
				}
				else
				{
					// 通常は即座に向きを合わせる（既存動作）
					_dir = v;
				}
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
			if(VSize(v) > 0.0f && _status != STATUS::ATTACK)
			{
				// 軸ロック中は向きを一気に変えずに滑らか回転、そうでなければ即時更新
				if(_axis_lock)
				{
					float target_yaw = atan2f(v.z, v.x);
					float current_yaw = atan2f(_dir.z, _dir.x);
					float delta = NormalizeAngle(target_yaw - current_yaw);
					if(fabsf(delta) <= AXIS_TURN_SPEED)
					{
						current_yaw = target_yaw;
					}
					else
					{
						current_yaw += (delta > 0.0f) ? AXIS_TURN_SPEED : -AXIS_TURN_SPEED;
					}
					_dir.x = cosf(current_yaw);
					_dir.z = sinf(current_yaw);
				}
				else
				{
					_dir = v;
				}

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
		float anim_speed = 0.5f; // デフォルトの再生速度

		// 攻撃アニメーションは速く再生
		if(_status == STATUS::ATTACK)
		{
			anim_speed = 2.0f; // 攻撃アニメーションを2倍速に（必要に応じて調整）
		}

		_play_time += anim_speed;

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
		case STATUS::ATTACK:
		{
			_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_attack_nomal"), -1, FALSE);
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
		else if(_status == STATUS::ATTACK)
		{
			// 攻撃アニメーションが終わったら着地状態ならWAIT、空中ならFALLに移行
			if(_land)
			{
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
			else
			{
				// 空中なら落下状態に遷移
				_status = STATUS::FALL;
				// アタッチされているアニメションをデタッチ
				if(_attach_index != -1)
				{
					MV1DetachAnim(_handle, _attach_index);
					_attach_index = -1;
				}
				// FALLアニメーションをアタッチ
				_attach_index = MV1AttachAnim(_handle, MV1GetAnimIndex(_handle, "mot_move_jump_f_downloop"), -1, FALSE);
				// アタッチしたアニメーションの総再生時間を取得する
				_total_time = MV1GetAttachAnimTotalTime(_handle, _attach_index);
			}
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