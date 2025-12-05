#include "modegame.h"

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
		float length = _player->GetMoveSpeed() * sqrt(v.z * v.z + v.x * v.x);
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
	//size_t n = _chara.size();
	//if(n >= 2)
	//{
	//	for(size_t i = 0, j = 1; i < n - 1;)
	//	{
	//		c1 = _chara[i].get();
	//		c2 = _chara[j].get();
	//		if(c1 == c2)
	//		{
	//			continue;
	//		}
	//		CharaBase* move = nullptr;
	//		CharaBase* stop = nullptr;
	//		// 重さの軽い方をmove、重い方をstopにする
	//		if(c1->GetCollisionWeight() < c2->GetCollisionWeight())
	//		{
	//			move = c1;
	//			stop = c2;
	//		}
	//		else if(c2->GetCollisionWeight() < c1->GetCollisionWeight())
	//		{
	//			move = c2;
	//			stop = c1;
	//		}
	//		else
	//		{
	//			// 重さが同じ場合、処理しない
	//			move = nullptr;
	//			stop = nullptr;
	//		}
	//		if(move && stop && ModeGame::IsHitCircle(move, stop))
	//		{
	//			// moveがstopからはみ出るように押し出す
	//			VECTOR oldpos = move->GetPos();

	//			float rad = atan2((float)(move->GetPos().z - stop->GetPos().z), (float)(move->GetPos().x - stop->GetPos().x));
	//			int lenght = static_cast<int>(stop->GetCollisionR() + move->GetCollisionR() + 2);
	//			VECTOR newPosx = move->GetPos();
	//			newPosx.x = stop->GetPos().x + (int)(cos(rad) * lenght);
	//			move->SetPos(newPosx);
	//			VECTOR newPosz = move->GetPos();
	//			newPosz.z = stop->GetPos().z + (int)(sin(rad) * lenght);
	//			move->SetPos(newPosz);

	//			// マップとのコリジョン処理を行う
	//			if(_d_use_collision)
	//			{
	//				MV1_COLL_RESULT_POLY hitpoly;
	//				hitpoly = MV1CollCheck_Line(
	//					_map->GetHandleMap(),
	//					_map->GetFrameMapCollision(),
	//					VAdd(move->GetPos(), VGet(0, move->GetColSubY(), 0)), VAdd(move->GetPos(), VGet(0, -9999.f, 0))
	//				);
	//				if(hitpoly.HitFlag)
	//				{
	//					//当たったY位置をキャラ座標にする
	//					VECTOR tmpPos = move->GetPos();
	//					tmpPos.y = hitpoly.HitPosition.y;
	//					move->SetPos(tmpPos);
	//				}
	//				else
	//				{
	//					// 当たらなかった。元の座標に戻す
	//					move->SetPos(oldpos);
	//					return false;
	//				}
	//			}
	//		}
	//		// 次の組み合わせへ
	//		if(j++ == n)
	//		{
	//			i++;
	//			j = i + 1;
	//		}
	//	}
	//}

	// カプセル上下を生成
	VECTOR c1_pos = c1->GetPos();
	VECTOR c2_pos = c2->GetPos();

	float c1_half = c1->GetColSubY();
	float c2_half = c2->GetColSubY();

	VECTOR c1_top = VAdd(c1_pos, VGet(0.0f, -c1_half, 0.0f));
	VECTOR c1_bottom = VAdd(c1_pos, VGet(0.0f, c1_half, 0.0f));
	VECTOR c2_top = VAdd(c2_pos, VGet(0.0f, -c2_half, 0.0f));
	VECTOR c2_bottom = VAdd(c2_pos, VGet(0.0f, c2_half, 0.0f));

	float c1_r = (float)c1->GetCollisionR();
	float c2_r = (float)c2->GetCollisionR();

	if(!HitCheck_Capsule_Capsule(c1_top, c1_bottom, c1_r, c2_top, c2_bottom, c2_r))
	{
		return false;
	}

	// 重さの軽い方をmove、重い方をstopにする
	CharaBase* move = nullptr;
	CharaBase* stop = nullptr;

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

	// moveがstopからはみ出るように押し出す
	PushChara(move, stop);

	// デバック用
	if(_d_view_collision)
	{
		VECTOR mid = VGet
		(
			(stop->GetPos().x + move->GetPos().x) / 2,
			(stop->GetPos().y + move->GetPos().y) / 2,
			(stop->GetPos().z + move->GetPos().z) / 2
		);
		float halfSize = 8.0f;
		VECTOR aBox = VAdd(mid, VGet(-halfSize, -halfSize, -halfSize));
		VECTOR bBox = VAdd(mid, VGet(halfSize, halfSize, halfSize));
		DrawCube3D(aBox, bBox, GetColor(255, 0, 255), TRUE, FALSE);
	}
	
	return false;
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
	float xmin = dxmin * dxmin;
	float dxmax = box.max.x - (pos.x - r);
	float xmax = dxmax * dxmax;
	float dymin = box.min.y - (pos.y + r);
	float ymin = dymin * dymin;
	float dymax = box.max.y - (pos.y - r);
	float ymax = dymax * dymax;
	float dzmin = box.min.z - (pos.z + r);
	float zmin = dzmin * dzmin;
	float dzmax = box.max.z - (pos.z - r);
	float zmax = dzmax * dzmax;

	float resolverx;// x方向の押し出し量
	if(xmin < xmax)
	{
		resolverx = dxmin;
	}
	else
	{
		resolverx = dxmax;
	}

	float resolvery;
	if(ymin < ymax)
	{
		resolvery = dymin;
	}
	else
	{
		resolvery = dymax;
	}

	float resolverz;
	if(zmin < zmax)
	{
		resolverz = dzmin;
	}
	else
	{
		resolverz = dzmax;
	}

	float absx = resolverx * resolverx;
	float absy = resolvery * resolvery;
	float absz = resolverz * resolverz;

	// 一番小さい押し出し量でキャラを押し出す
	if(absx <= absy && absx <= absz)
	{
		pos.x += resolverx;
	}
	else if(absy <= absx && absy <= absz)
	{
		pos.y += resolvery;
		_resolve_on_y = true;
		float land_y = (resolvery - dymax) * (resolvery - dymax);
		if(land_y < !0.0f)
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
	int lenght = static_cast<int>(stop->GetCollisionR() + move->GetCollisionR() + 2.0f);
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
