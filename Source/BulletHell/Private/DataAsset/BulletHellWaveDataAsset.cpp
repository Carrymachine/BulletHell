// Fill out your copyright notice in the Description page of Project Settings.

#include "DataAsset/BulletHellWaveDataAsset.h"

#include "Entity/Item/PowerupItem.h"
#include "Entity/Item/ShieldItem.h"

FBulletHellWaveDefinition::FBulletHellWaveDefinition()
{
	ItemDropChance = 0.2f;
}

void UBulletHellWaveDataAsset::PostInitProperties()
{
	Super::PostInitProperties();

	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		ApplyDefaultItemDropSettings();
	}
}

void UBulletHellWaveDataAsset::PostLoad()
{
	Super::PostLoad();

	ApplyDefaultItemDropSettings();
}

int32 UBulletHellWaveDataAsset::GetRuntimeWaveCount() const
{
	return FMath::Min(Waves.Num(), MaxWaveCount);
}

bool UBulletHellWaveDataAsset::GetWaveDefinition(int32 WaveIndex, FBulletHellWaveDefinition& OutWaveDefinition) const
{
	if (!Waves.IsValidIndex(WaveIndex) || WaveIndex >= MaxWaveCount)
	{
		return false;
	}

	OutWaveDefinition = Waves[WaveIndex];
	return true;
}

void UBulletHellWaveDataAsset::EnsureDefaultItemDropSettings()
{
	ApplyDefaultItemDropSettings();
}

void UBulletHellWaveDataAsset::ApplyDefaultItemDropSettings()
{
	// Wave 자체를 새로 만들면 EnemySpecs가 비어 있는 Wave가 생겨 스폰 루프가 멈출 수 있다.
	// 이미 존재하는 Wave row의 아이템 설정이 비어 있을 때만 기본 Powerup/Shield 가중치를 넣는다.
	static const float PowerupWeights[MaxWaveCount] = {0.5f, 0.4f, 0.3f};
	static const float ShieldWeights[MaxWaveCount] = {0.5f, 0.6f, 0.7f};

	for (int32 WaveIndex = 0; WaveIndex < FMath::Min(Waves.Num(), MaxWaveCount); ++WaveIndex)
	{
		FBulletHellWaveDefinition& WaveDefinition = Waves[WaveIndex];
		WaveDefinition.ItemDropChance = FMath::Clamp(WaveDefinition.ItemDropChance, 0.0f, 1.0f);
		if (WaveDefinition.ItemDropSpecs.Num() > 0)
		{
			continue;
		}

		FBulletHellItemDropSpec PowerupDropSpec;
		PowerupDropSpec.DisplayName = FText::FromString(TEXT("Powerup"));
		PowerupDropSpec.ItemClass = APowerupItem::StaticClass();
		PowerupDropSpec.SpawnWeight = PowerupWeights[WaveIndex];
		WaveDefinition.ItemDropSpecs.Add(PowerupDropSpec);

		FBulletHellItemDropSpec ShieldDropSpec;
		ShieldDropSpec.DisplayName = FText::FromString(TEXT("Shield"));
		ShieldDropSpec.ItemClass = AShieldItem::StaticClass();
		ShieldDropSpec.SpawnWeight = ShieldWeights[WaveIndex];
		WaveDefinition.ItemDropSpecs.Add(ShieldDropSpec);
	}
}
