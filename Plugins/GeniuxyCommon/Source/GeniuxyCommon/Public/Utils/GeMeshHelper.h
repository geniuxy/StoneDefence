#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UMeshComponent;

/** Mesh 材质相关的小工具：放这儿给塔 / 敌人 / 角色这类以后都能用 */
namespace GeMesh
{
	/** 把 Mesh 的所有材质槽都换成 Material（Mesh 或材质为空时不动） */
	GENIUXYCOMMON_API void ApplyMaterialToAllSlots(UMeshComponent* Mesh, UMaterialInterface* Material);
}
