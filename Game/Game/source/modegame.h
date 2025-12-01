#pragma once
#include "appframe.h"
#include <string>
#include <vector>
#include <memory>
#include "modemenu.h"
#include "charabase.h"
#include "camera.h"
#include "player.h"
#include "map.h"
#include "cube.h"



class ModeGame : public ModeBase
{
	typedef ModeBase base;
public:
	virtual bool Initialize();
	virtual bool Terminate();
	virtual bool Process();
	virtual bool Render();

	bool GetDebugViewCollision() { return _d_view_collision; }
	bool GetDebugUseCollision() { return _d_use_collision; }
	bool GetDebugViewCameraInfo() { return _d_view_camera_info; }
	bool GetDebugViewShadowMap() { return _d_view_shadow_map; }
	void SetDebugViewCollsion(bool d) { this->_d_view_collision = d; }
	void SetDebugUseCollision(bool d) { this->_d_use_collision = d; }
	void SetDebugViewCameraInfo(bool d) { this->_d_view_camera_info = d; }
	void SetDebugViewShadowMap(bool d) { this->_d_view_shadow_map = d; }

	bool PushChara(CharaBase* move, CharaBase* stop);
	
	static bool IsHitCircle(CharaBase* c1, CharaBase* c2);
	bool IsHitCircle(CharaBase* target)
	{
		// thisはModeGame*型なので、CharaBase*にキャストできません。
		// ModeGameがCharaBaseを継承していないため、_charaなどから自分のCharaBase*を取得する必要があります。
		// 例: 主人公キャラが_chara[0]の場合
		if(_chara.empty()) return false;
		return IsHitCircle(_chara[0].get(), target);
	}

	bool EscapeCollision();
	bool CharaToCharaCollision(CharaBase* c1, CharaBase* c2);

	bool CharaToCubeCollision(CharaBase* chara, Cube* cube);
	bool LandCheck();

protected:
	Camera* _camera;

	// キャラクタ管理
	std::vector<std::shared_ptr<CharaBase>> _chara;
	std::shared_ptr<Player> _player;
	// マップ
	std::shared_ptr<Map> _map;
	// キューブ
	std::shared_ptr<Cube> _cube;
	// デバッグ用
	bool _d_view_collision;
	bool _d_use_collision;
	bool _d_view_camera_info;
	bool _d_view_shadow_map;

	bool _resolve_on_y;// Y方向のコリジョン解決を行うかどうか
	bool _landed_on_up;// 上方向に着地したかどうか

};

