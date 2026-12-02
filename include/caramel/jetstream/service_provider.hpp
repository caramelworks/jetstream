#pragma once
// caramel/jetstream/service_provider.hpp — JetstreamServiceProvider
//
// Registered automatically when the package is installed via:
//   caramel install jetstream
//
// Bootstraps team middleware, API token guard, and publishes default config.

#include <caramel/jetstream/config.hpp>
#include <caramel/jetstream/features.hpp>
#include <caramel/jetstream/team.hpp>
#include <caramel/jetstream/api_tokens.hpp>
#include <caramel/jetstream/profile.hpp>
#include <caramel/jetstream/two_factor.hpp>

namespace caramel::jetstream {

class JetstreamServiceProvider {
public:
    explicit JetstreamServiceProvider(const JetstreamConfig& cfg = default_config())
        : config_(cfg), features_(cfg) {}

    // Called by the application container at registration time.
    // Binds core Jetstream services into the container.
    void register_bindings() {
        // Bind FeatureManager singleton
        // Bind ApiTokenManager singleton
        // Bind ProfileManager singleton
        // Bind TwoFactorManager singleton
        // (In a real app: app.singleton<FeatureManager>(...))
    }

    // Called after all providers are registered (boot phase).
    void boot() {
        if (features_.enabled(Feature::Teams)) {
            // Register team-related middleware:
            //   app.router().middleware("team.member", TeamMemberMiddleware{});
        }
        if (features_.enabled(Feature::ApiTokens)) {
            // Register 'sanctum' guard for API routes
        }
        if (features_.enabled(Feature::TwoFactorAuth)) {
            // Register Fortify 2FA confirmation routes
        }
    }

    const JetstreamConfig& config()   const { return config_; }
    const FeatureManager&  features() const { return features_; }

private:
    JetstreamConfig config_;
    FeatureManager  features_;
};

} // namespace caramel::jetstream
