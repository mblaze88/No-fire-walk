// SPDX-License-Identifier: GPL-3.0-only
// NoFireWalk: keeps the player out of hearth fires in interior cells.
#include "Push.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <fstream>
#include <string>
#include <utility>

namespace
{
    using Clock = std::chrono::steady_clock;

    // Part of the fire model's path -> blocking radius at scale 1.0 (game units).
    // The first match wins, so more specific names come first.
    std::vector<std::pair<std::string, float>> g_models{
        { "fxfirewithembersheavy", 70.f },
        { "fxfirewithemberslogs", 55.f },
        { "fxfirewithember", 55.f },
    };

    std::vector<Fire> g_fires;
    RE::FormID g_cell = 0;
    Clock::time_point g_nextScan{};

    std::string Lower(std::string s)
    {
        std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    std::string Trim(const std::string& s)
    {
        const auto a = s.find_first_not_of(" \t\r");
        if (a == std::string::npos) return {};
        return s.substr(a, s.find_last_not_of(" \t\r") - a + 1);
    }

    // Optional file. Each line: part_of_model_name = radius   (0 turns blocking off)
    void LoadIni()
    {
        std::ifstream file("Data/SKSE/Plugins/NoFireWalk.ini");
        std::vector<std::pair<std::string, float>> user;
        for (std::string line; std::getline(file, line);) {
            const auto eq = line.find('=');
            if (eq == std::string::npos || line[0] == ';') continue;
            const auto name = Lower(Trim(line.substr(0, eq)));
            if (name.empty()) continue;
            try {
                user.emplace_back(name, std::stof(line.substr(eq + 1)));
            } catch (const std::exception&) {
                SKSE::log::warn("Bad INI line: {}", line);
            }
        }
        // User entries take priority over the built-in ones.
        g_models.insert(g_models.begin(), user.begin(), user.end());
    }

    void Scan(RE::PlayerCharacter* player, RE::TESObjectCELL* cell, bool report)
    {
        g_fires.clear();
        cell->ForEachReferenceInRange(player->GetPosition(), 100000.f, [&](RE::TESObjectREFR* ref) {
            const auto keepGoing = RE::BSContainer::ForEachResult::kContinue;
            if (!ref || ref->IsDisabled() || ref->IsDeleted()) return keepGoing;
            auto* base = ref->GetBaseObject();
            if (!base || !(base->Is(RE::FormType::Static) || base->Is(RE::FormType::MovableStatic))) return keepGoing;
            const auto* model = base->As<RE::TESModel>();
            if (!model || !model->GetModel()) return keepGoing;

            const auto path = Lower(model->GetModel());
            const auto pos = ref->GetPosition();
            const auto match = std::ranges::find_if(g_models,
                [&](const auto& m) { return path.find(m.first) != std::string::npos; });
            const float radius = match == g_models.end() ? 0.f : match->second * ref->GetScale();
            if (radius > 0.f) g_fires.push_back({ pos.x, pos.y, pos.z, radius });

            // The log shows what was found, to help with tuning the INI.
            if (report && path.find("fire") != std::string::npos) {
                SKSE::log::info("ref {:08X} model={} scale={:.2f} radius={:.0f}",
                    ref->GetFormID(), path, ref->GetScale(), radius);
            }
            return keepGoing;
        });
        if (report) SKSE::log::info("cell {:08X}: {} fire(s) blocked", cell->GetFormID(), g_fires.size());
    }

    struct PlayerUpdate
    {
        static void thunk(RE::PlayerCharacter* player, float delta)
        {
            func(player, delta);

            auto* cell = player->GetParentCell();
            if (!cell || !cell->IsInteriorCell() || !player->Is3DLoaded()) {
                g_cell = 0;
                g_fires.clear();
                return;
            }

            const auto now = Clock::now();
            const bool newCell = cell->GetFormID() != g_cell;
            if (newCell || now >= g_nextScan) {
                g_cell = cell->GetFormID();
                g_nextScan = now + std::chrono::seconds(2);  // fires can be switched on or off
                Scan(player, cell, newCell);
            }

            const auto* state = player->AsActorState();
            if (!state || state->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal ||
                state->GetLifeState() != RE::ACTOR_LIFE_STATE::kAlive ||
                player->IsOnMount() || player->IsInKillMove() || player->IsInRagdollState()) {
                return;
            }

            auto pos = player->GetPosition();
            if (PushOut(g_fires, pos.x, pos.y, pos.z)) {
                player->SetPosition(pos, true);
            }
        }
        static inline REL::Relocation<decltype(thunk)> func;
    };

    void OnMessage(SKSE::MessagingInterface::Message* message)
    {
        if (message->type == SKSE::MessagingInterface::kPreLoadGame ||
            message->type == SKSE::MessagingInterface::kNewGame) {
            g_cell = 0;
            g_fires.clear();
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* skse)
{
    SKSE::Init(skse);

    if (REL::Module::IsVR()) {
        SKSE::log::error("Skyrim VR is not supported");
        return false;
    }

    LoadIni();
    SKSE::GetMessagingInterface()->RegisterListener(OnMessage);

    REL::Relocation<std::uintptr_t> vtable{ RE::VTABLE_PlayerCharacter[0] };
    PlayerUpdate::func = vtable.write_vfunc(0xAD, PlayerUpdate::thunk);

    SKSE::log::info("NoFireWalk loaded");
    return true;
}
