# Multiplayer Social Framework

A free and open-source Unreal Engine 5 plugin that unifies **Epic Online Services (EOS)** and the **Discord Social SDK** behind a single API, available from both C++ and Blueprints.

Your game calls one interface (log in, create a session, update presence, send a message, join voice) and MSF routes the request to the provider you choose. Game code never talks to an SDK directly.

📖 **Documentation:** https://guillemalqueza.github.io/Multiplayer-Social-Framework/

🎮 **Sample project:** https://github.com/guillemalqueza/Multiplayer-Social-Framework-Sample

> MSF started as the Bachelor's Thesis *Multiplayer Social Framework: Integrating Epic Online Services and Discord Social SDK in Unreal Engine 5* (Video Game Design and Development, CITM – UPC, 2025–2026). The version submitted is preserved as release [`v0.1.0`](https://github.com/guillemalqueza/Multiplayer-Social-Framework/releases/tag/v0.1.0).

## Features

| Service        | EOS | Discord |
|----------------|:---:|:-------:|
| Authentication | ✅ | ✅ |
| Sessions       | ✅ | ✅ |
| Presence       | ✅ | ✅ |
| Friends        | ✅ | ✅ |
| Chat           | — | ✅ |
| Voice          | ✅ | ✅ |

- **Authentication:** EOS account portal, EOS Connect with external auth and the EOS Dev Auth Tool. Discord OAuth2 and Discord provisional accounts backed by an EOS identity.
- **Sessions:** create, find, join, leave and destroy sessions or lobbies, and list the players in them. Send and receive invites, and join from the platform overlay or the Discord client.
- **Presence:** rich presence on both platforms.
- **Friends:** friend lists, friend requests and blocking.
- **Chat (Discord):** direct messages, lobby chat, editing and deleting messages, and message history.
- **Voice:** join and leave voice, select input and output devices, adjust volume, mute and deafen, set per-participant volume and mute, and configure audio processing.
- **State queries:** get the current user, session and voice state at any time, for example to restore the UI after travelling.

## Compatibility

| | |
|---|---|
| Unreal Engine | 5.7 |
| Platforms     | Windows, Android |
| EOS           | Unreal Engine's `OnlineSubsystemEOS`, `SocketSubsystemEOS` and `EOSVoiceChat` plugins (included with the engine) |
| Discord       | Discord Social SDK Unreal plugin (`DiscordPartnerSDK`), tested with 1.11.25943 |

Support for more Unreal Engine versions is planned.

## Architecture

MSF is split into four runtime modules:

| Module | Responsibility |
|---|---|
| `MSFCore` | Provider-agnostic data types and the six service interfaces (`IMSFAuthenticationInterface`, `IMSFSessionInterface`, `IMSFPresenceInterface`, `IMSFFriendsInterface`, `IMSFChatInterface`, `IMSFVoiceInterface`). |
| `MSFManager` | `UMSFGameInstanceSubsystem`, the single entry point for C++ and Blueprints. Also includes the service registry and project settings. |
| `MSFEOS` | EOS implementation, built on Unreal's Online Subsystem. |
| `MSFDiscord` | Discord implementation, built on the Discord Social SDK Unreal plugin. |

Provider modules register their services in `UMSFServiceRegistry` on startup. When the game instance starts, the subsystem creates the services of every provider enabled in the project settings.

## Installation

### 1. Add the plugin

Copy or clone this repository into your project's `Plugins/MSF` folder:

```
git clone https://github.com/guillemalqueza/Multiplayer-Social-Framework.git Plugins/MSF
```

Or add it as a git submodule:

```
git submodule add https://github.com/guillemalqueza/Multiplayer-Social-Framework.git Plugins/MSF
```

Your project must be a C++ project so the plugin can be compiled.

### 2. Install the Discord Social SDK plugin

The Discord Social SDK is not included in this repository. Download the **Unreal Engine plugin** from the [Discord Developer Portal](https://discord.com/developers/docs/discord-social-sdk/overview) and place it in `Plugins/DiscordPartnerSDK`.

### 3. Enable the engine plugins

Enable these plugins in your `.uproject` (or from **Edit → Plugins**):

- `OnlineSubsystemEOS`
- `SocketSubsystemEOS`
- `EOSVoiceChat`

## Configuration

### Epic Online Services

1. In the [Epic Developer Portal](https://dev.epicgames.com/portal), create a product, a client and an application. For more information, check the [EOS documentation](https://dev.epicgames.com/docs/epic-online-services).
2. In Unreal Engine, open **Project Settings → Plugins → Epic Online Services** and add an artifact with your `ClientId`, `ClientSecret`, `ProductId`, `SandboxId`, `DeploymentId` and encryption key.
3. Set EOS as the default online subsystem and the EOS net driver in `Config/DefaultEngine.ini`:

```ini
[OnlineSubsystem]
DefaultPlatformService=EOS
bHasVoiceEnabled=true

[OnlineSubsystemEOS]
bEnabled=true

[Voice]
bEnabled=true

[/Script/Engine.GameEngine]
!NetDriverDefinitions=ClearArray
+NetDriverDefinitions=(DefName="GameNetDriver",DriverClassName="/Script/SocketSubsystemEOS.NetDriverEOSBase",DriverClassNameFallback="/Script/OnlineSubsystemUtils.IpNetDriver")
+NetDriverDefinitions=(DefName="DemoNetDriver",DriverClassName="/Script/Engine.DemoNetDriver",DriverClassNameFallback="/Script/Engine.DemoNetDriver")
```

#### Epic account or external token

EOS has two ways to log in, and the engine uses one or the other depending on the `bUseEAS` and `bUseEOSConnect` settings of the EOS plugin:

| Settings | Epic account login, friends and overlay | EOS login with an external token (for example, from Discord) |
|---|:---:|:---:|
| `bUseEAS=True` | ✅ | — |
| `bUseEAS=False` and `bUseEOSConnect=True` | — | ✅ |

With `bUseEAS=True`, logging in to EOS with a Discord token fails with `EOS_InvalidParameters`.

### Discord

1. Create an application in the [Discord Developer Portal](https://discord.com/developers/applications) and enable the Social SDK for it. To set up OAuth2, follow the [Discord Social SDK getting started guide](https://discord.com/developers/docs/discord-social-sdk/getting-started).
2. In Unreal Engine, open **Project Settings → Plugins → Discord Partner SDK** and set your **Application ID**.
3. To use provisional accounts backed by EOS (`ExternalAuthType = "provisional:eos"`), configure EOS as an external identity provider for your Discord application.

### MSF

In **Project Settings → Plugins → Multiplayer Social Framework**, enable or disable each provider:

| Setting | Default |
|---|---|
| Enable EOS | `true` |
| Enable Discord | `true` |

## Quick start

All features are available from the `MSFGameInstanceSubsystem`.

**Blueprints:** use the **Get MSFGameInstanceSubsystem** node, bind to the events you need (for example **On Login Complete**), and call the function, for example **Login** with service type `EOS` or `Discord`.

**C++:**

```cpp
#include "MSFGameInstanceSubsystem.h"

void UMyGameInstance::LoginWithEOS()
{
    UMSFGameInstanceSubsystem* MSF = GetSubsystem<UMSFGameInstanceSubsystem>();
    MSF->OnLoginComplete.AddDynamic(this, &UMyGameInstance::HandleLoginComplete);

    FMSFLoginOptions Options; // Empty options use the EOS account portal
    MSF->Login(EMSFServiceType::EOS, Options);
}

void UMyGameInstance::HandleLoginComplete(const FMSFLoginResult& Result)
{
    if (Result.bWasSuccessful)
    {
        UE_LOG(LogTemp, Log, TEXT("Logged in as %s"), *Result.UserInfo.DisplayName);
    }
}
```

`HandleLoginComplete` must be declared as a `UFUNCTION()`.

### Local testing with the EOS Dev Auth Tool

To test several EOS users on one machine, run the [EOS Dev Auth Tool](https://dev.epicgames.com/docs/epic-account-services/developer-authentication-tool), create a credential for each test account, and log in with:

| `FMSFLoginOptions` field | Value |
|---|---|
| `ExternalAuthType` | `developer` |
| `ExternalAuthId` | `localhost:<port>` (for example `localhost:8081`) |
| `ExternalAuthToken` | The credential name (for example `user1`) |

## Reading the current state

Widgets are created again when the game travels to another map, but the subsystem keeps its state. Use these functions when a widget is created, instead of waiting for the next event:

| Function | Returns |
|---|---|
| `GetCurrentUser` | The user logged in to the service |
| `IsInSession` | Whether the player is in a session |
| `GetCurrentSession` | Session id, secret, host, number of players and custom settings |
| `GetSessionMembers` | The players in the session, with their id, display name and whether they are the host |
| `IsInVoice` | Whether the player is in voice |
| `IsVoiceMuted`, `IsVoiceDeafened` | Whether the player is muted or deafened |

To keep a list of players up to date, call `GetSessionMembers` when the widget is created, when you create, join or leave a session, and every time `OnSessionMemberChanged` is triggered.

## Logging

MSF logs to the `LogMSF`, `LogMSFEOS` and `LogMSFDiscord` categories. Filter by them in the Output Log to follow what each service is doing.
