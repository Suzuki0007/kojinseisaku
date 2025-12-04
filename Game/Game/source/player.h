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
		VECTOR underpos,	// �J�v�Z���̉��[���W
		VECTOR overpos,		// �J�v�Z���̏�[���W
		float r,			// �J�v�Z���̔��a
		int waittime,		// �U�����L���ɂȂ�܂ł̎���
		int activetime,		// �U�����L���Ȏ���
		int timespeed,		// �U���̐i�ݎ���
		bool follow,		// �J���������ɒǏ]���邩�ǂ���
		float damage,
		int framenum,
		VECTOR dir
	);

	bool PlayerMove(VECTOR v);

protected:
	Camera* _cam;
	float _mv_speed;
	VECTOR _input_v;
	// �W�����v�A�d�͊֘A
	bool _land; // ���n���Ă��邩�ǂ���
	float _jump_height; // �W�����v�̍���
	float _gravity; // �d��

	bool _is_dashing;// �_�b�V�������ǂ���
	float _dash_speed;// �_�b�V�����x
	float _dash_time;// �_�b�V���p������
	float _dash_timer;// �_�b�V���c�莞��
	VECTOR _dash_direction;// �_�b�V������

	// �h�b�W���[��
	bool _is_rolling; // �h�b�W���[�������ǂ���
	float _roll_speed; // �h�b�W���[�����x
	float _roll_time; // �h�b�W���[���p������
	float _roll_timer; // �h�b�W���[���c�莞��
	VECTOR _roll_direction; // �h�b�W���[������

	bool _jump_count; // �W�����v��
	float _air_control; // �󒆐����
};

