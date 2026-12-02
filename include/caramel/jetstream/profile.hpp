#pragma once
// caramel/jetstream/profile.hpp — Profile management
//
// Handles profile photo, name, email, and password updates.
// Wraps the application's user model — no DB calls here (header-only).

#include <string>
#include <vector>
#include <optional>
#include <functional>

namespace caramel::jetstream {

// Profile information a user can update
struct ProfileData {
    std::string name;
    std::string email;
};

// Password update request
struct PasswordUpdateRequest {
    std::string current_password;
    std::string new_password;
    std::string new_password_confirmation;

    bool passwords_match() const {
        return new_password == new_password_confirmation && !new_password.empty();
    }
};

// Result of a profile operation
struct ProfileResult {
    bool        success = false;
    std::string message;
    std::vector<std::string> errors;

    static ProfileResult ok(const std::string& msg = "Profile updated.") {
        return {true, msg, {}};
    }
    static ProfileResult fail(const std::string& msg,
                               const std::vector<std::string>& errs = {}) {
        return {false, msg, errs};
    }
};

// Photo info returned after a successful upload
struct ProfilePhotoInfo {
    std::string url;    // Public URL to access the photo
    std::string path;   // Storage path (e.g. "profile-photos/user_1.jpg")
    std::size_t size    = 0;
    std::string mime;
};

// Profile manager — validates and applies updates
// Actual persistence is provided by the user's model/repository layer.
class ProfileManager {
public:
    // --- Profile info update ------------------------------------------------

    ProfileResult validate_profile_update(const ProfileData& data) const {
        if (data.name.empty())
            return ProfileResult::fail("Name is required.", {"name"});
        if (data.email.empty() || data.email.find('@') == std::string::npos)
            return ProfileResult::fail("A valid email is required.", {"email"});
        return ProfileResult::ok();
    }

    // --- Password update ----------------------------------------------------

    ProfileResult validate_password_update(const PasswordUpdateRequest& req,
        const std::function<bool(const std::string& plain, const std::string& hash)>&
            password_check,
        const std::string& current_hash) const
    {
        if (!password_check(req.current_password, current_hash))
            return ProfileResult::fail("Current password is incorrect.",
                                       {"current_password"});
        if (!req.passwords_match())
            return ProfileResult::fail("New passwords do not match.",
                                       {"new_password_confirmation"});
        if (req.new_password.size() < 8)
            return ProfileResult::fail("Password must be at least 8 characters.",
                                       {"new_password"});
        return ProfileResult::ok("Password updated.");
    }

    // --- Profile photo ------------------------------------------------------

    ProfileResult validate_photo(const std::string& mime, std::size_t size_bytes) const {
        static const std::vector<std::string> allowed = {
            "image/jpeg", "image/png", "image/gif", "image/webp"};
        bool ok_mime = false;
        for (const auto& m : allowed)
            if (m == mime) { ok_mime = true; break; }
        if (!ok_mime)
            return ProfileResult::fail("Photo must be a JPEG, PNG, GIF, or WebP.");
        constexpr std::size_t max_bytes = 1024 * 1024; // 1 MB
        if (size_bytes > max_bytes)
            return ProfileResult::fail("Photo must be under 1 MB.");
        return ProfileResult::ok();
    }

    // Build a storage path for a user's profile photo
    static std::string photo_path(int user_id, const std::string& ext = "jpg") {
        return "profile-photos/user_" + std::to_string(user_id) + "." + ext;
    }

    // --- Account deletion ---------------------------------------------------

    ProfileResult validate_account_deletion(
        const std::string& password,
        const std::function<bool(const std::string& plain, const std::string& hash)>&
            password_check,
        const std::string& current_hash) const
    {
        if (!password_check(password, current_hash))
            return ProfileResult::fail("Password is incorrect.", {"password"});
        return ProfileResult::ok("Account deleted.");
    }
};

} // namespace caramel::jetstream
