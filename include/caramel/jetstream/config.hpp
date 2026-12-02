#pragma once
// caramel/jetstream/config.hpp — Jetstream configuration
//
// Published to config/jetstream.hpp in the user's project.

#include <string>
#include <vector>

namespace caramel::jetstream {

struct JetstreamConfig {
    // Stack: "blade" (traditional), "inertia" (SPA), "api" (API-only)
    std::string stack = "blade";

    // Feature toggles
    bool teams              = false;  // Team management
    bool api_tokens         = true;   // API token management (Sanctum)
    bool profile_photos     = false;  // Profile photo upload
    bool account_deletion   = true;   // Allow users to delete their account
    bool email_verification = false;  // Require email verification

    // Two-factor authentication (requires Fortify)
    bool two_factor_auth = false;

    // Output directories (relative to project root)
    std::string controllers_dir = "app/Http/Controllers";
    std::string views_dir       = "resources/views";
    std::string models_dir      = "app/Models";
    std::string routes_file     = "routes/jetstream.cpp";

    // Profile photo disk
    std::string profile_photo_disk = "public";
};

inline JetstreamConfig default_config() {
    return {};
}

} // namespace caramel::jetstream
