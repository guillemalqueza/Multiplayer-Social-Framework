// Copyright Guillem Alqueza Mayench. All Rights Reserved.

/**
 * @file MSFLog.h
 * @brief Defines custom logging categories for the MSF plugin.
 */

#pragma once

#include "CoreMinimal.h"

/// Log category for general MSF Core operations and framework messages.
MSFCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogMSF, Log, All);

/// Log category specifically for Epic Online Services (EOS) integration.
MSFCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogMSFEOS, Log, All);

/// Log category specifically for Discord Social SDK integration.
MSFCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogMSFDiscord, Log, All);
