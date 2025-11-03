#include <SKSE/SKSE.h>
#include <RE/Skyrim.h>
#include <cmath>

class FollowerTeleporter
{
public:
    static void OnUpdate()
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) return;

        for (auto follower : GetFollowers()) {
            if (follower->Is3DLoaded() && ShouldTeleport(follower, player)) {
                TeleportFollower(follower, player);
            }
        }

        // Re-register the update event after the sleep timer
        ScheduleNextUpdate();
    }

    static void RegisterEvents()
    {
        SKSE::GetTaskInterface()->AddTask([]() {
            ScheduleNextUpdate();
        });
    }

private:
    static std::vector<RE::Actor*> GetFollowers()
    {
        std::vector<RE::Actor*> followers;
        auto* processLists = RE::ProcessLists::GetSingleton();
        if (!processLists) return followers;

        for (auto& handle : processLists->highProcessList) {
            auto* actor = handle.get();
            if (actor && actor->IsPlayerTeammate()) {
                followers.push_back(actor);
            }
        }

        return followers;
    }

    static bool ShouldTeleport(RE::Actor* follower, RE::Actor* player)
    {
        float distance = follower->GetPosition().GetDistance(player->GetPosition());
        return distance > 3000.0f && !follower->IsInCombat();
    }

    static void TeleportFollower(RE::Actor* follower, RE::Actor* player)
    {
        float angleZ = player->GetAngleZ();
        float offsetX = -500.0f * std::sin(angleZ);
        float offsetY = -500.0f * std::cos(angleZ);
        float offsetZ = player->GetPosition().z + 1.0f;

        follower->MoveTo(player, { offsetX, offsetY, offsetZ });
        SKSE::log::info("{} teleported to player.", follower->GetName());
    }

    static void ScheduleNextUpdate()
    {
        SKSE::GetTaskInterface()->AddTask([]() {
            OnUpdate();
        }, GetSleepTimer());
    }

    static float GetSleepTimer()
    {
        auto* global = RE::TESDataHandler::GetSingleton()->LookupForm<RE::TESGlobal>(0x123456, "YourMod.esp");
        return global ? global->value : 40.0f; // Default 40s if global missing
    }
};

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);
    FollowerTeleporter::RegisterEvents();
    return true;
}
