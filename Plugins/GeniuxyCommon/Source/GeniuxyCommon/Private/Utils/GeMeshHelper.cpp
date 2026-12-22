#include "Utils/GeMeshHelper.h"

#include "Components/MeshComponent.h"
#include "Materials/MaterialInterface.h"

void GeMesh::ApplyMaterialToAllSlots(UMeshComponent* Mesh, UMaterialInterface* Material)
{
	if (!Mesh || !Material)
	{
		return;
	}

	for (int32 Index = 0; Index < Mesh->GetNumMaterials(); ++Index)
	{
		Mesh->SetMaterial(Index, Material);
	}
}
