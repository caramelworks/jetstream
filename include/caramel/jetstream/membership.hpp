#pragma once
// caramel/jetstream/membership.hpp — Team membership, roles, invitations

#include <string>
#include <vector>
#include <chrono>

namespace caramel::jetstream {

// Role definition — teams have one or more roles users can be assigned
struct Role {
    std::string key;         // e.g. "admin", "editor", "viewer"
    std::string name;        // Display name
    std::string description;
    std::vector<std::string> permissions; // e.g. {"team:update", "member:add"}

    bool has_permission(const std::string& perm) const {
        for (const auto& p : permissions)
            if (p == perm || p == "*") return true;
        return false;
    }
};

// A member's association with a team
struct TeamMembership {
    int         user_id  = 0;
    int         team_id  = 0;
    std::string role;    // Role key (references a Role::key)

    // Timestamps (seconds since epoch)
    long long created_at = 0;
    long long updated_at = 0;
};

// Pending invitation to join a team
struct TeamInvitation {
    int         id       = 0;
    int         team_id  = 0;
    std::string email;   // Invitee's email address
    std::string role;    // Role to assign on acceptance

    long long created_at = 0;

    bool is_pending() const {
        return !email.empty() && team_id > 0;
    }
};

// Built-in role registry — Jetstream ships three default roles
inline std::vector<Role> default_roles() {
    return {
        {"owner",  "Owner",  "Full control over the team",
            {"*"}},
        {"admin",  "Admin",  "Manage team members and settings",
            {"team:update", "member:add", "member:remove", "member:update"}},
        {"editor", "Editor", "Edit team resources",
            {"resource:create", "resource:update", "resource:delete"}},
        {"viewer", "Viewer", "Read-only access",
            {"resource:read"}},
    };
}

// Find a role by key; returns nullptr if not found
inline const Role* find_role(const std::vector<Role>& roles, const std::string& key) {
    for (const auto& r : roles)
        if (r.key == key) return &r;
    return nullptr;
}

} // namespace caramel::jetstream
