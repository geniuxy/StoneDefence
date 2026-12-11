// Fill out your copyright notice in the Description page of Project Settings.


#include "Effects/Cost/GE_Cost_Energy.h"

#include "AttributeSets/GeAttributeSetBase.h"

UGE_Cost_Energy::UGE_Cost_Energy()
{
	// Energy += 消耗值（GA 的 ApplyCost 传负数，所以是扣）
	AddCostModifier(UGeAttributeSetBase::GetEnergyAttribute());
}
