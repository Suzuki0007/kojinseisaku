#include "modegame.h"
#include "menuitembase.h"

// デバックの初期化
bool ModeGame::DebugInitialize()
{
	// その他初期化
	_d_view_collision = true;
	_d_use_collision = true;
	_d_view_camera_info = true;
	_d_view_shadow_map = false;

	return true;
}

bool ModeGame::DebugProcess()
{
	int key = ApplicationMain::GetInstance()->GetKey();
	int trg = ApplicationMain::GetInstance()->GetTrg();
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
		if(_map->GetHandleMap().count("main") > 0)
		{
			MV1SetFrameVisible(_map->GetHandleMap().at("main"), _map->GetFrameMapCollision(), TRUE);
		}
		
	}
	else
	{
		if(_map->GetHandleMap().count("main") >= 0)
		{
			MV1SetFrameVisible(_map->GetHandleMap().at("main"), _map->GetFrameMapCollision(), FALSE);
		}
	}

	return true;
}

// デバック用の描画
bool ModeGame::DebugRender()
{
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

