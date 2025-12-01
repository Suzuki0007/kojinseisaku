#include "modegame.h"
#include "appframe.h"
#include "applicationmain.h"
#include "modeeffekseer.h"
#include "menuitembase.h"

// 初期化
bool ModeGame::Initialize()
{
	if(!base::Initialize()) { return false; }

	// キャラ
	//for(auto* chara : _chara)
	//{
	//	chara->Initialize();
	//}

	// カメラ初期化
	_camera = new Camera();
	_camera->Initialize();

	// キューブ初期化
	_cube = std::make_shared<Cube>();
	_cube->Initialize();

	// マップ初期化
	_map = std::make_shared<Map>();
	_map->Initialize();

	// プレイヤー初期化
	_player = std::make_shared<Player>();
	_player->Initialize();
	_chara.push_back(_player);

	_map->SetCamera(_camera);
	_player->SetCamera(_camera);
	// その他初期化
	_d_view_collision = true;
	_d_use_collision = true;
	_d_view_camera_info = true;
	_d_view_shadow_map = false;

	_resolve_on_y = false;
	_landed_on_up = false;
	return true;
}

// 終了
bool ModeGame::Terminate()
{
	base::Terminate();
	// キャラ
	for(auto& chara : _chara)
	{
		chara->Terminate();
	}
	_chara.clear();
	// マップ
	_map->Terminate();
	// キューブ
	_cube->Terminate();
	delete _camera;
	return true;
}

// 円同士の当たり判定
bool ModeGame::IsHitCircle(CharaBase* c1, CharaBase* c2)
{
	// 「2つの円の中心点」の距離を求める
	// ピタゴラスの定理（三平方の定理）で求めることができる
	// x,zで処理。yは判定せず
	float w, h, length;
	w = c1->GetPos().x - c2->GetPos().x;
	h = c1->GetPos().z - c2->GetPos().z;
	length = (int)sqrt((float)(w * w + h * h));

	// 中心点間の距離が、2つの円の半径の合計よりも小さい場合、当たり
	if(length < c1->GetCollisionR() + c2->GetCollisionR())
	{
		return true;
	}

	return false;
}

// コリジョン判定で引っかかった時に、escapeTbl[]順に角度を変えて回避を試みる
bool ModeGame::EscapeCollision()
{
	// プレイヤーが空中なら処理しない
	if(!_player->GetLand())
	{
		return false;
	}

	// コリジョン判定で引っかかった時に、escapeTbl[]順に角度を変えて回避を試みる
	float escapeTbl[] =
	{
		0, -10, 10, -20, 20, -30, 30, -40, 40, -50, 50, -60, 60, -70, 70, -80, 80,
	};
	for(int i = 0; i < sizeof(escapeTbl) / sizeof(escapeTbl[0]); i++)
	{
		// 移動前の位置を保存
		VECTOR oldvPos = _player->GetPos();
		VECTOR v = _player->GetInputVector();
		VECTOR oldv = v;
		float rad = atan2((float)v.z, (float)v.x);
		float length =_player->GetMoveSpeed() * sqrt(v.z * v.z + v.x * v.x);
		float sx = _camera->_v_pos.x - _camera->_v_target.x;
		float sz = _camera->_v_pos.z - _camera->_v_target.z;
		float camrad = atan2(sz, sx);

		// escapeTbl[i]の分だけ移動量v回転
		float escape_rad = DEG2RAD(escapeTbl[i]);
		v.x = cos(rad + camrad + escape_rad) * length;
		v.z = sin(rad + camrad + escape_rad) * length;

		// vの分移動
		_player->SetPos(VAdd(_player->GetPos(), v));

		// コリジョン処理しないならループから抜ける
		if(!_d_use_collision)
		{
			//カメラも移動する
			break;
		}


		// 移動した先でコリジョン判定
		MV1_COLL_RESULT_POLY hitPoly;

		// 主人公の腰位置から下方向への直線
		hitPoly = MV1CollCheck_Line(_map->GetHandleMap(), _map->GetFrameMapCollision(),
			VAdd(_player->GetPos(), VGet(0, _player->GetColSubY(), 0)), VAdd(_player->GetPos(), VGet(0, -99999.f, 0)));
		if(hitPoly.HitFlag)
		{
			// 当たった
			// 当たったY位置をキャラ座標にする
			VECTOR tmpPos = _player->GetPos();
			tmpPos.y = hitPoly.HitPosition.y;
			_player->SetPos(tmpPos);
			
			// キャラが上下に移動した量だけ、移動量を修正
			v.y += _player->GetPos().y - oldvPos.y;

			// ループiから抜ける
			break;
		}
		else
		{
			// 当たらなかった。元の座標に戻す
			_player->SetPos(oldvPos);
			v = oldv;
		}
	}
	return true;
}

bool ModeGame::CharaToCharaCollision(CharaBase* c1, CharaBase* c2)
{
	size_t n = _chara.size();
	if(n >= 2)
	{
		for(size_t i = 0, j = 1; i < n - 1;)
		{
			c1 = _chara[i].get();
			c2 = _chara[j].get();
			if(c1 == c2)
			{
				continue;
			}
			CharaBase* move = nullptr;
			CharaBase* stop = nullptr;
			// 重さの軽い方をmove、重い方をstopにする
			if(c1->GetCollisionWeight() < c2->GetCollisionWeight())
			{
				move = c1;
				stop = c2;
			}
			else if(c2->GetCollisionWeight() < c1->GetCollisionWeight())
			{
				move = c2;
				stop = c1;
			}
			else
			{
				// 重さが同じ場合、処理しない
				move = nullptr;
				stop = nullptr;
			}
			if(move && stop && ModeGame::IsHitCircle(move, stop))
			{
				// moveがstopからはみ出るように押し出す
				VECTOR oldpos = move->GetPos();

				float rad = atan2((float)(move->GetPos().z - stop->GetPos().z), (float)(move->GetPos().x - stop->GetPos().x));
				int lenght = stop->GetCollisionR() + move->GetCollisionR() + 2;
				VECTOR newPosx = move->GetPos();
				newPosx.x = stop->GetPos().x + (int)(cos(rad) * lenght);
				move->SetPos(newPosx);
				VECTOR newPosz = move->GetPos();
				newPosz.z = stop->GetPos().z + (int)(sin(rad) * lenght);
				move->SetPos(newPosz);

				// マップとのコリジョン処理を行う
				if(_d_use_collision)
				{
					MV1_COLL_RESULT_POLY hitpoly;
					hitpoly = MV1CollCheck_Line(
						_map->GetHandleMap(),
						_map->GetFrameMapCollision(),
						VAdd(move->GetPos(), VGet(0, move->GetColSubY(), 0)), VAdd(move->GetPos(), VGet(0, -9999.f, 0))
					);	
					if(hitpoly.HitFlag)
					{
						//当たったY位置をキャラ座標にする
						VECTOR tmpPos = move->GetPos();
						tmpPos.y = hitpoly.HitPosition.y;
						move->SetPos(tmpPos);
					}
					else
					{
						// 当たらなかった。元の座標に戻す
						move->SetPos(oldpos);
						return false;
					}
				}
			}
			// 次の組み合わせへ
			if(j++ == n)
			{
				i++;
				j = i + 1;
			}
		}
	}

}

bool ModeGame::CharaToCubeCollision(CharaBase* chara, Cube* cube)
{
	if(!chara || !cube)
	{
		return false;
	}

	if(cube->GetVertexCount() == 0)
	{
		return false;
	}

	_resolve_on_y = false;
	_landed_on_up = false;

	AABB box = cube->GetAABB();
	VECTOR pos = chara->GetPos();
	float r = (float)chara->GetCollisionR();

	if(!IsHitSphereAABB(pos, r, box))
	{
		return false;
	}

	float dxmin = box.min.x - (pos.x + r);
	float dxmax = box.max.x - (pos.x - r);
	float dymin = box.min.y - (pos.y + r);
	float dymax = box.max.y - (pos.y - r);
	float dzmin = box.min.z - (pos.z + r);
	float dzmax = box.max.z - (pos.z - r);

	float resolverx = (fabsf(dxmin) < fabsf(dxmax)) ? dxmin : dxmax;
	float resolvery = (fabsf(dymin) < fabsf(dymax)) ? dymin : dymax;
	float resolverz = (fabsf(dzmin) < fabsf(dzmax)) ? dzmin : dzmax;

	float absx = fabsf(resolverx);
	float absy = fabsf(resolvery);
	float absz = fabsf(resolverz);

	if(absx <= absy && absx <= absz)
	{
		pos.x += resolverx;
	}
	else if(absy <= absx && absy <= absz)
	{
		pos.y += resolvery;
		_resolve_on_y = true;
		if(fabsf(resolvery - dymax) < !0.0f)
		{
			_landed_on_up = true;

		}
	}
	else if(absz <= absx && absz <= absy)
	{
		pos.z += resolverz;
	}

	chara->SetPos(pos);

	if(_d_use_collision && _resolve_on_y && _landed_on_up)
	{
		_player->SetLand(true);
	}

	if(_d_use_collision)
	{
		MV1_COLL_RESULT_POLY hitpoly;
		hitpoly = MV1CollCheck_Line(
			_map->GetHandleMap(),
			_map->GetFrameMapCollision(),
			VAdd(chara->GetPos(), VGet(0, chara->GetColSubY(), 0)),
			VAdd(chara->GetPos(), VGet(0, -9999.f, 0))
		);
		if(hitpoly.HitFlag)
		{
			float ground_y = hitpoly.HitPosition.y;

			if(_landed_on_up)
			{
				//当たったY位置をキャラ座標にする
				VECTOR tmpPos = chara->GetPos();
				tmpPos.y = hitpoly.HitPosition.y;
				chara->SetPos(tmpPos);
				_player->SetLand(true);
			}
			else
			{
				if(chara->GetPos().y > ground_y)
				{
					_player->SetLand(false);
				}
				else
				{
					VECTOR tmpPos = chara->GetPos();
					tmpPos.y = ground_y;
					chara->SetPos(tmpPos);
					_player->SetLand(true);
				}
			}
			return true;
		}
	}
	return false;
}

bool ModeGame::LandCheck()
{
	if(_player->GetLand())
	{
		bool is_ground = false;

		VECTOR pos = _player->GetPos();

		// 地面にいるか？
		if(pos.y <= !0.f)
		{
			is_ground = true;
		}

		// マップにいるか？
		if(!is_ground)
		{
			VECTOR start = VAdd(pos, VGet(0.0f, 10.0f, 0.0f));
			VECTOR end = VAdd(pos, VGet(0.0f, -50.0f, 0.0f));

			MV1_COLL_RESULT_POLY hitpoly;
			hitpoly = MV1CollCheck_Line(
				_map->GetHandleMap(),
				_map->GetFrameMapCollision(),
				start,
				end
			);
			if(hitpoly.HitFlag)
			{
				is_ground = true;
			}
		}

		//キューブの上にいるか？
		if(!is_ground)
		{
			AABB box = _cube->GetAABB();
			float r = (float)_player->GetCollisionR();

			bool in_xz = (pos.x + r >= box.min.x) &&
					 	 (pos.x - r <= box.max.x) &&
						 (pos.z + r >= box.min.z) &&
						 (pos.z - r <= box.max.z);

			float top_y = box.max.y;
			bool on_top = (pos.y - r <= top_y) && (pos.y - r >= top_y - 5.0f);

			if(in_xz && on_top)
			{
				is_ground = true;
			}
		}

		// どの足場にも乗っていなければ、空中状態にする
		if(!is_ground)
		{
			_player->SetLand(false);
		}				
	}
	return false;
}

// 計算処理
bool ModeGame::Process()
{
	base::Process();
	int key = ApplicationMain::GetInstance()->GetKey();
	int trg = ApplicationMain::GetInstance()->GetTrg();

	// カメラ操作
	_camera->Process();
	// マップ処理
	_map->Process();
	// キューブ処理
	_cube->Process();

	// ESCキーでメニューを開く
	if(trg & PAD_INPUT_9)
	{
		ModeMenu* modemenu = new ModeMenu();
		// ModeGameより上のレイヤーにメニューを登録する
		ModeServer::GetInstance()->Add(modemenu, 99, "menu");
		// ModeMenuにメニュー項目を追加する
		modemenu->Add(new MenuItemViewCollision(this, "ViewCollision"));
		modemenu->Add(new MenuItemUseCollision(this, "UseCollision"));
		modemenu->Add(new MenuItemViewCameraInfo(this, "ViewCameraInfo"));
		modemenu->Add(new MenuItemLaunchEffekseer(this, "Effekseer"));
		modemenu->Add(new MenuItemViewShadowMap(this, "ShadowMapView"));
	}

	// デバッグ機能
	if(trg & PAD_INPUT_6)
	{
		_d_view_collision = !_d_view_collision;
	}
	if(_d_view_collision)
	{
		MV1SetFrameVisible(_map->GetHandleMap(),_map->GetFrameMapCollision(), TRUE);
	}
	else
	{
		MV1SetFrameVisible(_map->GetHandleMap(),_map->GetFrameMapCollision(), FALSE);
	}
	
	// キャラ処理

	for(auto& chara : _chara)
	{
		chara->Process();
	}

	// 当たり判定の処理をここに書く
	EscapeCollision();
	CharaToCubeCollision(_player.get(), _cube.get());
	LandCheck();

	// カメラの位置/視点の移動を、プレイヤーの移動量に追従する
	VECTOR playermove = VSub(_player->GetPos(), _player->GetOldPos());
	_camera->_v_pos = VAdd(_camera->_v_pos, playermove);
	_camera->_v_target = VAdd(_camera->_v_target, playermove);

	return true;
}

// キャラ同士の押し出し処理
bool ModeGame::PushChara(CharaBase* move, CharaBase* stop)
{
	// 移動前の位置を保存
	VECTOR oldpos = move->GetPos();

	// [stop]の半径に当たらない位置まで、[move]を押し出す
	// [stop]の中心位置から、[move]の中心位置までの角度を得る
	// 角度は atan2() で求められる。ラジアン値なので注意
	float rad = atan2((float)(move->GetPos().z - stop->GetPos().z), (float)(move->GetPos().x - stop->GetPos().x));

	// [stop]の中心位置から、rad角度で [stop].r+[move].r の距離の位置に、[move]の中心位置を設定する
	int lenght = stop->GetCollisionR() + move->GetCollisionR() + 2;
	VECTOR newPosx = move->GetPos();
	newPosx.x = stop->GetPos().x + (int)(cos(rad) * lenght);
	move->SetPos(newPosx);

	VECTOR newPosz = move->GetPos();
	newPosz.z = stop->GetPos().z + (int)(sin(rad) * lenght);
	move->SetPos(newPosz);

	// コリジョン処理するか？
	if(_d_use_collision)
	{
		// 移動した場合、マップコリジョンから出ていないか？
		MV1_COLL_RESULT_POLY hitpoly;

		// 主人公の腰位置から下方向への直線
		hitpoly = MV1CollCheck_Line(
			_map->GetHandleMap(),
			_map->GetFrameMapCollision(),
			VAdd(move->GetPos(), VGet(0, move->GetColSubY(), 0)), VAdd(move->GetPos(), VGet(0, -9999.f, 0))
		);
		if(hitpoly.HitFlag)
		{
			//当たったY位置をキャラ座標にする
			VECTOR tmpPos = move->GetPos();
			tmpPos.y = hitpoly.HitPosition.y;
			move->SetPos(tmpPos);
		}
		else
		{
			// 当たらなかった。元の座標に戻す
			move->SetPos(oldpos);
			return false;
		}
	}
	return true;
}

// 描画処理
bool ModeGame::Render()
{
	base::Render();

	
	// カメラ設定更新
	SetCameraPositionAndTarget_UpVecY(_camera->_v_pos, _camera->_v_target);
	SetCameraNearFar(_camera->_clip_near, _camera->_clip_far);

	// 0,0,0を中心に線を引く
	{
		float linelenght = 1000.f;
		VECTOR v = { 0, 0, 0 };
		DrawLine3D(VAdd(v, VGet(-linelenght, 0, 0)), VAdd(v, VGet(linelenght, 0, 0)), GetColor(255, 0, 0));
		DrawLine3D(VAdd(v, VGet(0, -linelenght, 0)), VAdd(v, VGet(0, linelenght, 0)), GetColor(0, 255, 0));
		DrawLine3D(VAdd(v, VGet(0, 0, -linelenght)), VAdd(v, VGet(0, 0, linelenght)), GetColor(0, 0, 255));
	}

	// カメラターゲットを中心に短い線を引く
	{
		float linelength = 10.f;
		DrawLine3D(VAdd(_camera->_v_target, VGet(-linelength, 0, 0)), VAdd(_camera->_v_target, VGet(linelength, 0, 0)), GetColor(255, 255, 0));
		DrawLine3D(VAdd(_camera->_v_target, VGet(0, -linelength, 0)), VAdd(_camera->_v_target, VGet(0, linelength, 0)), GetColor(255, 255, 0));
		DrawLine3D(VAdd(_camera->_v_target, VGet(0, 0, -linelength)), VAdd(_camera->_v_target, VGet(0, 0, linelength)), GetColor(255, 255, 0));
	}

	// マップを描画
	_map->Render();

	// キューブを描画
	_cube->Render();

	// キャラを描画
	for(auto& chara : _chara)
	{
		chara->Render();
	}

	// シャドウマップの表示
	if(_d_view_shadow_map)
	{
		TestDrawShadowMap(_map->GetHandleShadowMap(), 0, 0, 512, 512);
	}

	if(_d_view_camera_info)
	{
		_camera->Render();
	}

	return true;
}