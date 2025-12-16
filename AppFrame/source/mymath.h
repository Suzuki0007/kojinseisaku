#pragma once
// 計算用マクロ
#define	PI	(3.1415926535897932386f)
#define	DEG2RAD(x)			( ((x) / 180.0f ) * PI )
#define	RAD2DEG(x)			( ((x) * 180.0f ) / PI )

namespace mymath
{

	// 当たり判定用構造体
	struct COLLISIONCAPSULE
	{
		VECTOR underpos;		// カプセルの下端座標
		VECTOR overpos;			// カプセルの上端座標
		float r;				// カプセルの半径
		int modelhandle;		// 追従させるモデルのハンドル
		int framenum;			// 追従させるモデルのフレーム番号
	};

	// 攻撃判定用構造体
	struct ATTACKCOLLISION
	{
		COLLISIONCAPSULE capsule; // 攻撃判定用カプセル
		COLLISIONCAPSULE oldcapsule; // 1フレーム前の攻撃判定用カプセル
		std::string attackChara; // 攻撃をしたキャラクターの名前
		MATRIX modelId; // 1フレーム前の追従させるモデルのフレーム変換行列
		VECTOR vector;	// 攻撃の向き
		float damage;	// ダメージ量
		int waittime;	// 攻撃が有効になるまでの時間
		int activetime;	// 攻撃が有効な時間
		bool follow;	// カメラ方向に追従するかどうか
		bool isHit = false;		// 当たったかどうか
	};


	// AABB(軸に平行な境界ボックス)構造体
	struct AABB
	{
		VECTOR min;
		VECTOR max;
	};

	// 球とAABBの当たり判定
	static inline bool IsHitSphereAABB(const VECTOR& center, float radius, const AABB& box)
	{

		VECTOR closest;// 一番近い点
		// x軸方向
		if(center.x < box.min.x)
		{
			closest.x = box.min.x;
		}
		else if(center.x > box.max.x)
		{
			closest.x = box.max.x;
		}
		else
		{
			closest.x = center.x;
		}

		// y軸方向
		if(center.y < box.min.y)
		{
			closest.y = box.min.y;
		}
		else if(center.y > box.max.y)
		{
			closest.y = box.max.y;
		}
		else
		{
			closest.y = center.y;
		}

		// z軸方向
		if(center.z < box.min.z)
		{
			closest.z = box.min.z;
		}
		else if(center.z > box.max.z)
		{
			closest.z = box.max.z;
		}
		else
		{
			closest.z = center.z;
		}
		float dx = center.x - closest.x;
		float dy = center.y - closest.y;
		float dz = center.z - closest.z;
		float dist2 = dx * dx + dy * dy + dz * dz;

		return dist2 <= radius * radius;
	}

	// 角度を-rad..radの範囲に丸める
	inline float NormalizeAngle(float a)
	{
		float TWO_PI = PI * 2.0f;
		// a を -PI .. PI の範囲にする
		a = fmodf(a + PI, TWO_PI);
		if(a < 0.0f)
		{
			a += TWO_PI;
		}
		return a - PI;
	}

	// プレイヤーの向きを補間して目標方向に近づける関数
	static void RotateDirTowards(VECTOR& dir, const VECTOR& target, float maxTurnRad)
	{
		// XZ 平面のみで考える
		VECTOR d = dir; d.y = 0.0f;
		VECTOR t = target; t.y = 0.0f;
		if(VSize(t) <= 0.0f)
		{
			// ターゲットが無ければそのまま
			return;
		}
		if(VSize(d) <= 0.0f)
		{
			dir = VNorm(t);
			dir.y = 0.0f;
			return;
		}
		float cur = atan2(d.z, d.x);
		float tar = atan2(t.z, t.x);
		float diff = tar - cur;
		// 巻き込み補正
		const float PI2 = (float)(2.0 * 3.14159265358979323846);
		while(diff > 3.14159265f) diff -= PI2;
		while(diff < -3.14159265f) diff += PI2;
		// 回転量をクランプして適用
		if(fabs(diff) <= maxTurnRad)
		{
			cur = tar;
		}
		else
		{
			cur += (diff > 0.0f ? maxTurnRad : -maxTurnRad);
		}
		dir.x = cosf(cur);
		dir.z = sinf(cur);
		dir.y = 0.0f;
	}

	// 軸移動時の円形移動を計算する関数
	// playerPos: プレイヤーの現在位置（参照で返す）
	// playerDir: プレイヤーの向き（正規化済み、XZ平面）
	// sideInput: 左右入力量（-1.0～1.0、負=左、正=右）
	// forwardInput: 前後入力量（-1.0～1.0、負=後、正=前）
	// pivotDist: 回転中心までの距離（プレイヤーの前方からこの距離）
	// moveSpeed: 移動速度（1フレームの移動距離）
	static void CalcArcMovement(
		VECTOR& playerPos,
		const VECTOR& playerDir,
		float sideInput,
		float forwardInput,
		float pivotDist,
		float moveSpeed
	)
	{
		VECTOR dir = playerDir;
		dir.y = 0.0f;
		if(VSize(dir) <= 0.0f) dir = VGet(0.0f, 0.0f, 1.0f); // 安全弁
		dir = VNorm(dir);

		// 左右ベクトル（プレイヤーの向きに対して右方向）
		VECTOR right = VGet(dir.z, 0.0f, -dir.x);
		right = VNorm(right);

		// 回転中心（プレイヤーの前方の遠点）
		VECTOR pivotCenter = playerPos;
		pivotCenter.x += dir.x * pivotDist;
		pivotCenter.z += dir.z * pivotDist;

		// STEP1: 前後移動（プレイヤーが向いている方向へ前後する）
		VECTOR newPos = playerPos;
		if(fabs(forwardInput) > 0.001f)
		{
			float frameMoveForward = forwardInput * moveSpeed;
			newPos.x += dir.x * frameMoveForward;
			newPos.z += dir.z * frameMoveForward;
		}

		// STEP2: 左右移動（円弧で回転）
		if(fabs(sideInput) > 0.001f)
		{
			// 現在のプレイヤーから回転中心への相対ベクトル
			VECTOR relPos = VSub(newPos, pivotCenter);
			float radius = VSize(relPos);

			if(radius > 0.001f)
			{
				// 現在の角度を取得
				float currentAngle = atan2(relPos.z, relPos.x);

				// 左右移動量（フレーム当たりの移動距離）
				float arcLength = sideInput * moveSpeed;

				// 回転角を計算（弧長 / 半径）
				float rotationAngle = arcLength / radius;

				// 新しい角度
				float newAngle = currentAngle + rotationAngle;

				// 新しい位置を計算（極座標から直交座標へ）
				newPos.x = pivotCenter.x + cosf(newAngle) * radius;
				newPos.z = pivotCenter.z + sinf(newAngle) * radius;
			}
		}

		playerPos = newPos;
	}
}
