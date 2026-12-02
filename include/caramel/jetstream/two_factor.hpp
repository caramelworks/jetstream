#pragma once
// caramel/jetstream/two_factor.hpp — Two-factor authentication UI
//
// Wraps Fortify's 2FA backend. Provides the UI-layer model and helpers
// for enabling, confirming, and disabling TOTP-based two-factor auth.

#include <string>
#include <vector>
#include <optional>
#include <sstream>
#include <iomanip>
#include <cstdint>

namespace caramel::jetstream {

// State of 2FA for a user
enum class TwoFactorStatus {
    Disabled,     // Not enabled
    Enabling,     // Secret generated, awaiting confirmation code
    Enabled,      // Confirmed and active
};

// A one-time recovery code
struct RecoveryCode {
    std::string code;
    bool        used = false;
};

// 2FA configuration stored per-user
struct TwoFactorSetup {
    TwoFactorStatus status        = TwoFactorStatus::Disabled;
    std::string     secret;        // Base32-encoded TOTP secret
    std::string     qr_code_url;   // otpauth:// URL for QR display
    std::vector<RecoveryCode> recovery_codes;

    bool is_enabled() const { return status == TwoFactorStatus::Enabled; }
    bool is_enabling() const { return status == TwoFactorStatus::Enabling; }
};

// Result of a 2FA operation
struct TwoFactorResult {
    bool        success = false;
    std::string message;

    static TwoFactorResult ok(const std::string& msg = "") { return {true, msg}; }
    static TwoFactorResult fail(const std::string& msg)    { return {false, msg}; }
};

// Manager for the 2FA setup flow
class TwoFactorManager {
public:
    // --- Enable ---------------------------------------------------------------

    // Begin enabling 2FA: generate secret + QR URL
    TwoFactorSetup begin_enable(int user_id, const std::string& app_name,
                                 const std::string& user_email) const {
        TwoFactorSetup setup;
        setup.status = TwoFactorStatus::Enabling;
        // A real implementation would call a TOTP library
        setup.secret = generate_secret(user_id);
        setup.qr_code_url = build_otpauth_url(app_name, user_email, setup.secret);
        setup.recovery_codes = generate_recovery_codes();
        return setup;
    }

    // Confirm enabling with a TOTP code (stub — always succeeds for testing)
    TwoFactorResult confirm_enable(TwoFactorSetup& setup,
                                    const std::string& /*code*/) const {
        if (setup.status != TwoFactorStatus::Enabling)
            return TwoFactorResult::fail("Two-factor authentication is not being enabled.");
        // Production: verify TOTP code against setup.secret
        setup.status = TwoFactorStatus::Enabled;
        return TwoFactorResult::ok("Two-factor authentication enabled.");
    }

    // --- Disable --------------------------------------------------------------

    TwoFactorResult disable(TwoFactorSetup& setup) const {
        if (!setup.is_enabled() && !setup.is_enabling())
            return TwoFactorResult::fail("Two-factor authentication is not enabled.");
        setup.status = TwoFactorStatus::Disabled;
        setup.secret.clear();
        setup.qr_code_url.clear();
        setup.recovery_codes.clear();
        return TwoFactorResult::ok("Two-factor authentication disabled.");
    }

    // --- Recovery codes -------------------------------------------------------

    // Regenerate all recovery codes (invalidates old ones)
    std::vector<RecoveryCode> regenerate_recovery_codes() const {
        return generate_recovery_codes();
    }

    // Use a recovery code; returns true if valid and marks it used
    bool use_recovery_code(TwoFactorSetup& setup, const std::string& code) const {
        for (auto& rc : setup.recovery_codes) {
            if (!rc.used && rc.code == code) {
                rc.used = true;
                return true;
            }
        }
        return false;
    }

    int remaining_recovery_codes(const TwoFactorSetup& setup) const {
        int n = 0;
        for (const auto& rc : setup.recovery_codes)
            if (!rc.used) ++n;
        return n;
    }

private:
    // Generate a deterministic-looking secret for testing
    static std::string generate_secret(int user_id) {
        // Real: random 20 bytes base32-encoded
        std::ostringstream oss;
        oss << "JBSWY3DPEHPK3PXP" << std::setw(4) << std::setfill('0') << user_id;
        return oss.str();
    }

    static std::string build_otpauth_url(const std::string& issuer,
                                          const std::string& account,
                                          const std::string& secret) {
        return "otpauth://totp/" + issuer + ":" + account +
               "?secret=" + secret + "&issuer=" + issuer;
    }

    static std::vector<RecoveryCode> generate_recovery_codes() {
        // Real: 8 cryptographically random codes
        std::vector<RecoveryCode> codes;
        const std::vector<std::string> stubs = {
            "abcd-efgh", "ijkl-mnop", "qrst-uvwx", "1234-5678",
            "aaaa-bbbb", "cccc-dddd", "eeee-ffff", "9999-0000",
        };
        for (const auto& s : stubs)
            codes.push_back({s, false});
        return codes;
    }
};

} // namespace caramel::jetstream
