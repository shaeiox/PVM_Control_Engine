#pragma once

namespace pvm {

// Single source of truth for the sbell protocol strings this client
// sends: binary name, module/command names and object type names.
//
// Response classification (success / UnAuthorized markers) is an
// internal detail of SbellClient and does not belong here.
namespace sbell {

// The external binary we drive via Process.
inline constexpr const char* kBinary = "sbell";

// Modules and commands.
inline constexpr const char* kModuleUser = "user";
inline constexpr const char* kModuleVm = "vm";
inline constexpr const char* kCmdObjects = "objects";
inline constexpr const char* kCmdLogin = "login";

// Object types used inside `user objects` queries. Fixing a string
// here is the single change point for every listing and lookup.
inline constexpr const char* kTypeVm = "pvm_vmm_virtual_machine";

// Desktop type identifiers. The base Desktop remains required for compatibility;
// lite and the other variants are optional according to VdiQuery::desktopFamilies.
// app/clone/link identifiers still need verification against the deployed backend.
inline constexpr const char* kTypeDesktop = "pvm_desktop_virtual_desktop";
inline constexpr const char* kTypeDesktopLite = "pvm_desktop_lite_virtual_desktop";
inline constexpr const char* kTypeDesktopApp = "pvm_desktop_app_virtual_desktop";     // placeholder - VERIFY
inline constexpr const char* kTypeDesktopClone = "pvm_desktop_clone_virtual_desktop"; // placeholder - VERIFY
inline constexpr const char* kTypeDesktopLink = "pvm_desktop_link_virtual_desktop";   // placeholder - VERIFY

// The template family.
inline constexpr const char* kTypeTemplate = "pvm_desktop_template";

}

}
