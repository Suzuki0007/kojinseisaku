#pragma once
// 計算用マクロ
#define	PI	(3.1415926535897932386f)
#define	DEG2RAD(x)			( ((x) / 180.0f ) * PI )
#define	RAD2DEG(x)			( ((x) * 180.0f ) / PI )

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