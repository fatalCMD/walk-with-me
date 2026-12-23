#include "form_cache.h"

#include <atomic>
#include <cctype>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <unordered_map>

namespace Wayfarer::FormCache
{
    namespace
    {
        // Plugin names compare case-insensitively, as in LookupModByName.
        struct NameHash
        {
            using is_transparent = void;
            std::size_t operator()(std::string_view a_name) const noexcept
            {
                std::size_t hash = 14695981039346656037ull;
                for (const unsigned char c : a_name) {
                    hash = (hash ^ static_cast<unsigned char>(std::tolower(c))) * 1099511628211ull;
                }
                return hash;
            }
        };

        struct NameEqual
        {
            using is_transparent = void;
            bool operator()(std::string_view a_lhs, std::string_view a_rhs) const noexcept
            {
                return a_lhs.size() == a_rhs.size() &&
                       _strnicmp(a_lhs.data(), a_rhs.data(), a_lhs.size()) == 0;
            }
        };

        struct ModEntry
        {
            const RE::TESFile* file{nullptr};
            std::unordered_map<RE::FormID, RE::FormID> formIDs;
        };

        std::atomic_bool ready{false};
        std::shared_mutex lock;
        std::unordered_map<std::string, ModEntry, NameHash, NameEqual> mods;

        // Returns the entry for a_modName, creating it on first use. Entries are never erased and
        // unordered_map nodes do not move, so the pointer stays valid.
        ModEntry* Entry(RE::TESDataHandler& a_data, std::string_view a_modName)
        {
            {
                std::shared_lock guard{lock};
                if (const auto it = mods.find(a_modName); it != mods.end()) {
                    return &it->second;
                }
            }
            const auto* file = a_data.LookupModByName(a_modName);
            std::unique_lock guard{lock};
            auto [it, inserted] = mods.try_emplace(std::string{a_modName});
            if (inserted) {
                it->second.file = file;
            }
            return &it->second;
        }
    } // namespace

    void OnDataLoaded()
    {
        ready.store(true, std::memory_order_release);
    }

    const RE::TESFile* LookupMod(std::string_view a_modName)
    {
        auto* data = RE::TESDataHandler::GetSingleton();
        if (!data) {
            return nullptr;
        }
        if (!ready.load(std::memory_order_acquire)) {
            return data->LookupModByName(a_modName);
        }
        return Entry(*data, a_modName)->file;
    }

    RE::FormID LookupFormID(RE::FormID a_localFormID, std::string_view a_modName)
    {
        auto* data = RE::TESDataHandler::GetSingleton();
        if (!data) {
            return 0;
        }
        if (!ready.load(std::memory_order_acquire)) {
            return data->LookupFormID(a_localFormID, a_modName);
        }
        auto* entry = Entry(*data, a_modName);
        if (!entry->file) {
            return 0;
        }
        {
            std::shared_lock guard{lock};
            if (const auto it = entry->formIDs.find(a_localFormID); it != entry->formIDs.end()) {
                return it->second;
            }
        }
        const auto formID = data->LookupFormID(a_localFormID, a_modName);
        std::unique_lock guard{lock};
        entry->formIDs.try_emplace(a_localFormID, formID);
        return formID;
    }
} // namespace Wayfarer::FormCache
