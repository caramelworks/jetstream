#pragma once
// caramel/jetstream/api_tokens.hpp — API token management (wraps Sanctum)
//
// Provides the UI/API layer for managing personal API tokens.
// Actual token storage is delegated to caramel::sanctum.

#include <string>
#include <vector>
#include <chrono>
#include <optional>
#include <algorithm>

namespace caramel::jetstream {

// A representation of an API token visible to the user (no secret hash)
struct ApiTokenView {
    int         id         = 0;
    int         user_id    = 0;
    std::string name;
    std::vector<std::string> abilities;
    std::optional<long long> last_used_at;   // Unix timestamp or nullopt
    long long   created_at = 0;

    bool can(const std::string& ability) const {
        for (const auto& a : abilities)
            if (a == ability || a == "*") return true;
        return false;
    }
};

// Result of a token creation — only time the secret is exposed
struct NewTokenResult {
    ApiTokenView token;
    std::string  plain_text_token;  // Raw token — show to user once
};

// In-memory token manager (stand-in for Sanctum's DB-backed storage)
class ApiTokenManager {
public:
    // Create a new token for a user
    NewTokenResult create_token(int user_id, const std::string& name,
                                const std::vector<std::string>& abilities = {"*"}) {
        ApiTokenView view;
        view.id       = ++next_id_;
        view.user_id  = user_id;
        view.name     = name;
        view.abilities= abilities;
        view.created_at = now_ts();

        // Generate a simple pseudo-token (production would use Sanctum hashing)
        std::string plain = "tok_" + std::to_string(view.id) + "_" + name;

        tokens_.push_back(view);

        return {view, plain};
    }

    // List tokens for a user
    std::vector<ApiTokenView> tokens_for(int user_id) const {
        std::vector<ApiTokenView> result;
        for (const auto& t : tokens_)
            if (t.user_id == user_id) result.push_back(t);
        return result;
    }

    // Revoke (delete) a token by id; returns true if found
    bool revoke(int token_id) {
        auto it = std::remove_if(tokens_.begin(), tokens_.end(),
            [token_id](const auto& t){ return t.id == token_id; });
        if (it == tokens_.end()) return false;
        tokens_.erase(it, tokens_.end());
        return true;
    }

    // Revoke all tokens for a user
    int revoke_all(int user_id) {
        int removed = 0;
        auto it = std::remove_if(tokens_.begin(), tokens_.end(),
            [user_id, &removed](const auto& t){
                if (t.user_id == user_id) { ++removed; return true; }
                return false;
            });
        tokens_.erase(it, tokens_.end());
        return removed;
    }

    // Update token abilities
    bool update_abilities(int token_id, const std::vector<std::string>& abilities) {
        for (auto& t : tokens_) {
            if (t.id == token_id) {
                t.abilities = abilities;
                return true;
            }
        }
        return false;
    }

    std::size_t count() const { return tokens_.size(); }

private:
    std::vector<ApiTokenView> tokens_;
    int next_id_ = 0;

    static long long now_ts() {
        return std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
    }
};

// Default abilities offered to users when creating a token
inline std::vector<std::string> default_token_abilities() {
    return {"read", "create", "update", "delete"};
}

} // namespace caramel::jetstream
