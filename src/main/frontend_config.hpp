#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace tooie::frontend::settings {
void initialize(const std::filesystem::path& config_root);
// Explicit callers attempt immediately; periodic callers back off after failed I/O.
bool flush(bool periodic = false);
// A blocked, unreadable file alone doesn't imply an unsaved player change.
bool has_unsaved_changes();
// Static notice for an unreadable primary (writes blocked) or transient write failure.
std::string_view recovery_notice();
#ifdef TOOIE_PERSISTENT_RUNTIME_EXPERIMENT
// Conservative compatibility input, read-only and never flushed to disk here.
std::string persistent_identity_payload();
#endif
bool get_bool(std::string_view id, bool fallback = false);
int get_int(std::string_view id, int fallback = 0);
double get_number(std::string_view id, double fallback = 0.0);
std::string get_string(std::string_view id, std::string_view fallback = {});
// Absent, present as a string, or present with another JSON type. A caller that must not
// overwrite a stored value it cannot read treats Other as unreadable, never as absent.
enum class StoredKind { Missing, String, Other };
StoredKind stored_kind(std::string_view id);
void set_bool(std::string_view id, bool value);
void set_int(std::string_view id, int value);
void set_number(std::string_view id, double value);
void set_string(std::string_view id, std::string value);
}
