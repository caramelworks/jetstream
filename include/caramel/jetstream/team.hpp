#pragma once
// caramel/jetstream/team.hpp — Team model
//
// Laravel Jetstream's Team model, ported to C++.
// Provides team CRUD, membership management, invitation flows.

#include <caramel/jetstream/membership.hpp>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace caramel::jetstream {

// A Team — the core entity of Jetstream's team feature
struct Team {
    int         id          = 0;
    int         owner_id    = 0;   // User ID of the team owner
    std::string name;
    bool        personal    = false; // Personal team (auto-created for each user)

    std::vector<TeamMembership> memberships;
    std::vector<TeamInvitation> invitations;

    // ----- Membership helpers -----------------------------------------------

    bool has_member(int user_id) const {
        if (user_id == owner_id) return true;
        return std::any_of(memberships.begin(), memberships.end(),
            [user_id](const auto& m){ return m.user_id == user_id; });
    }

    // Returns a member's role key (empty string if not a member)
    std::string member_role(int user_id) const {
        if (user_id == owner_id) return "owner";
        for (const auto& m : memberships)
            if (m.user_id == user_id) return m.role;
        return {};
    }

    // Add a member with a role; throws if already a member
    void add_member(int user_id, const std::string& role = "member") {
        if (has_member(user_id))
            throw std::runtime_error("User is already a team member");
        TeamMembership m;
        m.user_id  = user_id;
        m.team_id  = id;
        m.role     = role;
        memberships.push_back(m);
    }

    // Update an existing member's role; throws if not a member
    void update_member_role(int user_id, const std::string& new_role) {
        for (auto& m : memberships) {
            if (m.user_id == user_id) {
                m.role = new_role;
                return;
            }
        }
        throw std::runtime_error("User is not a team member");
    }

    // Remove a member; throws if not a member
    void remove_member(int user_id) {
        auto it = std::remove_if(memberships.begin(), memberships.end(),
            [user_id](const auto& m){ return m.user_id == user_id; });
        if (it == memberships.end())
            throw std::runtime_error("User is not a team member");
        memberships.erase(it, memberships.end());
    }

    std::size_t member_count() const {
        // Owner + members
        return 1 + memberships.size();
    }

    // ----- Invitation helpers -----------------------------------------------

    bool has_invitation_for(const std::string& email) const {
        return std::any_of(invitations.begin(), invitations.end(),
            [&email](const auto& inv){ return inv.email == email; });
    }

    // Create an invitation; throws if already invited
    TeamInvitation& invite(const std::string& email, const std::string& role = "member") {
        if (has_invitation_for(email))
            throw std::runtime_error("User already invited to team");
        TeamInvitation inv;
        inv.id      = static_cast<int>(invitations.size()) + 1;
        inv.team_id = id;
        inv.email   = email;
        inv.role    = role;
        invitations.push_back(inv);
        return invitations.back();
    }

    // Accept an invitation (adds member, removes invitation)
    void accept_invitation(const std::string& email, int user_id) {
        for (auto it = invitations.begin(); it != invitations.end(); ++it) {
            if (it->email == email) {
                std::string role = it->role;
                invitations.erase(it);
                add_member(user_id, role);
                return;
            }
        }
        throw std::runtime_error("Invitation not found");
    }

    // Cancel an invitation
    void cancel_invitation(const std::string& email) {
        auto it = std::remove_if(invitations.begin(), invitations.end(),
            [&email](const auto& inv){ return inv.email == email; });
        if (it == invitations.end())
            throw std::runtime_error("Invitation not found");
        invitations.erase(it, invitations.end());
    }
};

// Factory to create a new personal team for a user
inline Team make_personal_team(int owner_id, const std::string& owner_name) {
    Team t;
    t.owner_id = owner_id;
    t.name     = owner_name + "'s Team";
    t.personal = true;
    return t;
}

} // namespace caramel::jetstream
