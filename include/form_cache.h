#pragma once

#include <string_view>

namespace Wayfarer::FormCache
{
    // TESDataHandler::LookupModByName (and LookupForm by plugin name, which calls it) walks every
    // plugin file and runs strlen on each name. Large load orders have thousands of files, and a
    // plugin that is not installed (an optional integration such as NFF) costs a full walk every
    // time. Which files exist and their load order cannot change once data has loaded, so these
    // helpers remember each answer, misses included. Before kDataLoaded they pass straight through.

    // Call once from the kDataLoaded message, before anything uses the helpers.
    void OnDataLoaded();

    // Same result as TESDataHandler::LookupModByName.
    const RE::TESFile* LookupMod(std::string_view a_modName);

    // Same result as TESDataHandler::LookupFormID.
    RE::FormID LookupFormID(RE::FormID a_localFormID, std::string_view a_modName);

    // Same result as TESDataHandler::LookupForm<T>. Only the form ID is cached; the form itself is
    // still looked up by ID (a hash lookup) every time.
    template <class T = RE::TESForm> T* LookupForm(RE::FormID a_localFormID, std::string_view a_modName)
    {
        const auto formID = LookupFormID(a_localFormID, a_modName);
        auto* form = formID ? RE::TESForm::LookupByID(formID) : nullptr;
        return form ? form->As<T>() : nullptr;
    }
} // namespace Wayfarer::FormCache
