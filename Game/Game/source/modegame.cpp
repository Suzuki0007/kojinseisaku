#include "modegame.h"
#include "applicationmain.h"
#include "modeeffekseer.h"

// 初期化
bool ModeGame::Initialize()
{
	if(!base::Initialize()) { return false; }

	// カメラ初期化
	_camera = new Camera();
	_camera->Initialize();

	ObjectInitialize();	// オブジェクト初期化

	// キャラ
	for(auto& chara : _chara)
	{
		chara->Initialize();
	}

	// オブジェクトの初期化
	for(auto& object : _object)
	{
		object->Initialize();
	}


	_map->SetCamera(_camera);
	_player->SetCamera(_camera);

	DebugInitialize();// デバック初期化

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
	for(auto& object : _object)
	{
		object->Terminate();
	}
	_object.clear();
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
	length = static_cast<float>(sqrtf(w * w + h * h));

	// 中心点間の距離が、2つの円の半径の合計よりも小さい場合、当たり
	if(length < c1->GetCollisionR() + c2->GetCollisionR())
	{
		return true;
	}

	return false;
}

// プレイヤーのカメラ情報表示
bool ModeGame::PlayerCameraInfo()
{
	// カメラの位置/視点の移動を、プレイヤーの移動量に追従する
	VECTOR playermove = VSub(_player->GetPos(), _player->GetOldPos());
	_camera->_v_pos = VAdd(_camera->_v_pos, playermove);
	_camera->_v_target = VAdd(_camera->_v_target, playermove);
	return true;
}

// 計算処理
bool ModeGame::Process()
{
	base::Process();

	// カメラ操作
	_camera->Process();
	
	DebugProcess();// デバック処理
	
	// キャラ処理
	for(auto& chara : _chara)
	{
		chara->Process();
	}


	// オブジェクト処理
	for(auto& object : _object)
	{
		object->Process();
	}

	CharaToCharaCollision(_player.get(), _enemy.get());

	// 当たり判定の処理をここに書く
	EscapeCollision();
	CharaToCubeCollision(_player.get(), _cube.get());
	LandCheck();

	CharaToCharaCollision(_player.get(), _enemy.get());



	// プレイヤーのカメラ情報表示
	PlayerCameraInfo();

	return true;
}

// 描画処理
bool ModeGame::Render()
{
	base::Render();

	
	// カメラ設定更新
	SetCameraPositionAndTarget_UpVecY(_camera->_v_pos, _camera->_v_target);
	SetCameraNearFar(_camera->_clip_near, _camera->_clip_far);

	// キャラを描画
	for(auto& chara : _chara)
	{
		chara->Render();
	}

	// オブジェクトを描画
	for(auto& object : _object)
	{
		object->Render();
	}

	DebugRender();// デバック描画処理

	return true;
}
