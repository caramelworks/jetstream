#pragma once
// caramel/jetstream/features.hpp — Jetstream feature flags
//
// Use Jetstream::has_feature() to check if a feature is enabled at runtime.
// Features are set in config/jetstream.hpp.

#include <caramel/jetstream/config.hpp>
#include <string>
#include <unordered_map>

namespace caramel::jetstream {

// Feature identifiers — use these constants with has_feature()
struct Feature {
    static constexpr const char* Teams            = "teams";
    static constexpr const char* ApiTokens        = "api_tokens";
    static constexpr const char* ProfilePhotos    = "profile_photos";
    static constexpr const char* AccountDeletion  = "account_deletion";
    static constexpr const char* EmailVerification= "email_verification";
    static constexpr const char* TwoFactorAuth    = "two_factor_auth";
};

// Runtime feature checker — initialized from config
class FeatureManager {
public:
    explicit FeatureManager(const JetstreamConfig& cfg) {
        features_[Feature::Teams]             = cfg.teams;
        features_[Feature::ApiTokens]         = cfg.api_tokens;
        features_[Feature::ProfilePhotos]     = cfg.profile_photos;
        features_[Feature::AccountDeletion]   = cfg.account_deletion;
        features_[Feature::EmailVerification] = cfg.email_verification;
        features_[Feature::TwoFactorAuth]     = cfg.two_factor_auth;
    }

    bool enabled(const std::string& feature) const {
        auto it = features_.find(feature);
        return it != features_.end() && it->second;
    }

    // Returns list of all enabled feature names
    std::vector<std::string> enabled_features() const {
        std::vector<std::string> result;
        for (const auto& [name, on] : features_)
            if (on) result.push_back(name);
        return result;
    }

private:
    std::unordered_map<std::string, bool> features_;
};

} // namespace caramel::jetstream
