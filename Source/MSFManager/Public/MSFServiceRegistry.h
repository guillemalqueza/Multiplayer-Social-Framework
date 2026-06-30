// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFServiceRegistry.h
 * @brief Manages the registration and retrieval of MSF services.
 */

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MSFTypes.h"
#include "MSFServiceRegistry.generated.h"

/**
 * @class UMSFServiceRegistry
 * @brief Central registry for instantiating and holding service instances.
 */
UCLASS()
class MSFMANAGER_API UMSFServiceRegistry : public UObject
{
	GENERATED_BODY()
	
public:
	/**
	 * @brief Registers a service class type for future instantiation.
	 * @param Type The backend provider type.
	 * @param Category The service category.
	 * @param ServiceClass The class to instantiate.
	 */
	static void RegisterServiceClass(EMSFServiceType Type, EMSFServiceCategory Category, TSubclassOf<UObject> ServiceClass);

	/**
	 * @brief Retrieves the registered class for a specific service.
	 * @param Type The backend provider type.
	 * @param Category The service category.
	 * @return The registered class, or nullptr if none exists.
	 */
	static TSubclassOf<UObject> GetServiceClass(EMSFServiceType Type, EMSFServiceCategory Category);

	/**
	 * @brief Generates a unique key for a service type and category.
	 * @param Type The backend provider type.
	 * @param Category The service category.
	 * @return A unique hash key.
	 */
	static uint32 GenerateServiceKey(EMSFServiceType Type, EMSFServiceCategory Category);

	/**
	 * @brief Registers a live service instance in the registry.
	 * @param Type The backend provider type.
	 * @param Category The service category.
	 * @param ServiceInstance The active service instance.
	 */
	void RegisterService(EMSFServiceType Type, EMSFServiceCategory Category, UObject* ServiceInstance);

	/**
	 * @brief Retrieves an active service instance.
	 * @param Type The backend provider type.
	 * @param Category The service category.
	 * @return The active service instance, or nullptr if not found.
	 */
	UObject* GetService(EMSFServiceType Type, EMSFServiceCategory Category) const;

	/**
	 * @brief Shuts down and clears all active service instances.
	 */
	void Shutdown();

private:
	/// Static map of all registered service classes.
	static TMap<uint32, TSubclassOf<UObject>> ServiceClassesMenu;

	/// Map of all active service instances.
	UPROPERTY()
	TMap<uint32, TObjectPtr<UObject>> LiveInstances;
};
