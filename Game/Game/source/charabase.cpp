#include "charabase.h"

// ‰Šú‰»
bool CharaBase::Initialize()
{
	if(!base::Initialize()) { return false; }
	_handle = -1;
	_attach_index = -1;
	_total_time = 0.0f;
	_play_time = 0.0f;
	_pos = VGet(0.0f, 0.0f, 0.0f);
	_old_pos = VGet(0.0f, 0.0f, 0.0f);
	_dir = VGet(0.0f, 0.0f, 0.0f);
	_col_sub_y = 0.0f;
	_collision_r = 0.0f;
	_collision_weight = 0.0f;
	_status = STATUS::NONE;
	return true;
}

// I—¹
bool CharaBase::Terminate()
{
	base::Terminate();
	return true;
}

// ŒvZˆ—
bool CharaBase::Process()
{
	base::Process();
	return true;
}

// •`‰æˆ—
bool CharaBase::Render()
{
	base::Render();
	
	return true;
}
