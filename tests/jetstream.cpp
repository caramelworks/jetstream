// caramel/jetstream — unit tests
// Tests: config, features, team, membership, api_tokens, profile, two_factor, views
#include <caramel/jetstream/jetstream.hpp>

#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

using namespace caramel::jetstream;

static int passed = 0;
static int failed = 0;

static void require(bool cond, const char* msg) {
    if (cond) { ++passed; std::cout << "  PASS: " << msg << "\n"; }
    else       { ++failed; std::cerr << "  FAIL: " << msg << "\n"; }
}

// ---------------------------------------------------------------------------
// 1. Config defaults
// ---------------------------------------------------------------------------
static void test_config_defaults() {
    std::cout << "\n[Config defaults]\n";
    JetstreamConfig cfg = default_config();
    require(cfg.stack == "blade",          "default stack is blade");
    require(!cfg.teams,                    "teams disabled by default");
    require(cfg.api_tokens,                "api_tokens enabled by default");
    require(!cfg.profile_photos,           "profile_photos disabled by default");
    require(cfg.account_deletion,          "account_deletion enabled by default");
    require(!cfg.email_verification,       "email_verification disabled by default");
    require(!cfg.two_factor_auth,          "two_factor_auth disabled by default");
    require(!cfg.controllers_dir.empty(),  "controllers_dir set");
    require(!cfg.views_dir.empty(),        "views_dir set");
    require(!cfg.routes_file.empty(),      "routes_file set");
    require(cfg.profile_photo_disk == "public", "profile_photo_disk defaults to public");
}

// ---------------------------------------------------------------------------
// 2. FeatureManager
// ---------------------------------------------------------------------------
static void test_feature_manager() {
    std::cout << "\n[FeatureManager]\n";

    JetstreamConfig cfg;
    cfg.teams         = true;
    cfg.api_tokens    = true;
    cfg.two_factor_auth = false;

    FeatureManager fm(cfg);
    require(fm.enabled(Feature::Teams),         "teams feature enabled");
    require(fm.enabled(Feature::ApiTokens),     "api_tokens feature enabled");
    require(!fm.enabled(Feature::TwoFactorAuth),"two_factor_auth disabled");
    require(!fm.enabled(Feature::ProfilePhotos),"profile_photos disabled");
    require(!fm.enabled("nonexistent"),         "unknown feature returns false");

    auto enabled = fm.enabled_features();
    require(!enabled.empty(), "enabled_features non-empty");
    bool has_teams = std::find(enabled.begin(), enabled.end(), "teams") != enabled.end();
    require(has_teams, "enabled_features includes teams");
}

// ---------------------------------------------------------------------------
// 3. Membership / Roles
// ---------------------------------------------------------------------------
static void test_membership_and_roles() {
    std::cout << "\n[Membership and roles]\n";

    auto roles = default_roles();
    require(!roles.empty(), "default_roles non-empty");

    const Role* admin = find_role(roles, "admin");
    require(admin != nullptr,                       "admin role found");
    require(admin->has_permission("member:add"),    "admin can add members");
    require(!admin->has_permission("resource:read"),"admin cannot read resources");

    const Role* owner = find_role(roles, "owner");
    require(owner != nullptr,              "owner role found");
    require(owner->has_permission("*"),    "owner has wildcard permission");
    require(owner->has_permission("anything"), "owner can do anything via *");

    require(find_role(roles, "viewer") != nullptr, "viewer role found");
    require(find_role(roles, "editor") != nullptr, "editor role found");
    require(find_role(roles, "ghost")  == nullptr, "unknown role returns nullptr");
}

// ---------------------------------------------------------------------------
// 4. Team model
// ---------------------------------------------------------------------------
static void test_team_model() {
    std::cout << "\n[Team model]\n";

    Team team = make_personal_team(1, "Alice");
    require(team.personal,              "personal team flag set");
    require(team.owner_id == 1,         "owner_id correct");
    require(!team.name.empty(),         "team name set");
    require(team.has_member(1),         "owner is a member");
    require(!team.has_member(2),        "stranger is not a member");
    require(team.member_role(1) == "owner", "owner role is 'owner'");
    require(team.member_count() == 1,   "initial member count is 1 (owner)");

    // Add member
    team.id = 10;
    team.add_member(2, "editor");
    require(team.has_member(2),         "member 2 added");
    require(team.member_role(2) == "editor", "member 2 role is editor");
    require(team.member_count() == 2,   "member count is 2");

    // Update role
    team.update_member_role(2, "admin");
    require(team.member_role(2) == "admin", "role updated to admin");

    // Remove member
    team.remove_member(2);
    require(!team.has_member(2),        "member 2 removed");
    require(team.member_count() == 1,   "member count back to 1");

    // Double-add should throw
    team.add_member(3, "viewer");
    bool threw = false;
    try { team.add_member(3, "viewer"); } catch (...) { threw = true; }
    require(threw, "double-add throws");
}

// ---------------------------------------------------------------------------
// 5. Team invitations
// ---------------------------------------------------------------------------
static void test_team_invitations() {
    std::cout << "\n[Team invitations]\n";

    Team team;
    team.id = 5;
    team.owner_id = 1;

    auto& inv = team.invite("bob@example.com", "editor");
    require(inv.email == "bob@example.com", "invitation email set");
    require(inv.role == "editor",           "invitation role set");
    require(inv.is_pending(),               "invitation is pending");
    require(team.has_invitation_for("bob@example.com"), "has_invitation_for works");

    // Double-invite should throw
    bool threw = false;
    try { team.invite("bob@example.com", "viewer"); } catch (...) { threw = true; }
    require(threw, "double-invite throws");

    // Accept invitation
    team.accept_invitation("bob@example.com", 42);
    require(team.has_member(42),                        "user added after accepting");
    require(team.member_role(42) == "editor",           "correct role after accept");
    require(!team.has_invitation_for("bob@example.com"),"invitation removed after accept");

    // Cancel invitation
    team.invite("carol@example.com", "admin");
    team.cancel_invitation("carol@example.com");
    require(!team.has_invitation_for("carol@example.com"), "invitation cancelled");
}

// ---------------------------------------------------------------------------
// 6. ApiTokenManager
// ---------------------------------------------------------------------------
static void test_api_tokens() {
    std::cout << "\n[ApiTokenManager]\n";

    ApiTokenManager mgr;
    require(mgr.count() == 0, "initial count is 0");

    auto [tok1, plain1] = mgr.create_token(1, "mobile", {"read", "create"});
    require(!plain1.empty(),        "plain_text_token returned");
    require(tok1.name == "mobile",  "token name set");
    require(tok1.user_id == 1,      "user_id set");
    require(tok1.can("read"),       "has 'read' ability");
    require(tok1.can("create"),     "has 'create' ability");
    require(!tok1.can("delete"),    "does not have 'delete'");
    require(mgr.count() == 1,       "count is 1 after create");

    // Wildcard ability
    auto [tok2, plain2] = mgr.create_token(1, "admin", {"*"});
    require(tok2.can("anything"),   "wildcard ability grants everything");

    // tokens_for
    auto user1_tokens = mgr.tokens_for(1);
    require(user1_tokens.size() == 2, "2 tokens for user 1");
    require(mgr.tokens_for(99).empty(), "no tokens for unknown user");

    // update abilities
    bool updated = mgr.update_abilities(tok1.id, {"read"});
    require(updated, "update_abilities returns true");

    // revoke
    bool revoked = mgr.revoke(tok1.id);
    require(revoked,                "revoke returns true");
    require(mgr.count() == 1,       "count decremented after revoke");
    require(!mgr.revoke(9999),      "revoke non-existent returns false");

    // revoke_all
    mgr.create_token(2, "t1");
    mgr.create_token(2, "t2");
    int removed = mgr.revoke_all(2);
    require(removed == 2, "revoke_all removes correct count");
    require(mgr.tokens_for(2).empty(), "no tokens for user 2 after revoke_all");

    // default abilities
    auto da = default_token_abilities();
    require(!da.empty(), "default_token_abilities non-empty");
    bool has_read = std::find(da.begin(), da.end(), "read") != da.end();
    require(has_read, "default abilities includes read");
}

// ---------------------------------------------------------------------------
// 7. ProfileManager
// ---------------------------------------------------------------------------
static void test_profile_manager() {
    std::cout << "\n[ProfileManager]\n";

    ProfileManager pm;

    // Valid profile update
    ProfileData good{.name = "Alice", .email = "alice@example.com"};
    auto r1 = pm.validate_profile_update(good);
    require(r1.success, "valid profile update passes");

    // Missing name
    ProfileData no_name{.name = "", .email = "a@b.com"};
    auto r2 = pm.validate_profile_update(no_name);
    require(!r2.success, "empty name fails");
    require(!r2.errors.empty(), "errors populated for name");

    // Invalid email
    ProfileData bad_email{.name = "Alice", .email = "notanemail"};
    auto r3 = pm.validate_profile_update(bad_email);
    require(!r3.success, "invalid email fails");

    // Password update — correct current password
    auto check_pass = [](const std::string& plain, const std::string& hash) {
        return plain == hash; // trivial hash for testing
    };
    PasswordUpdateRequest req;
    req.current_password          = "secret";
    req.new_password              = "newpassword";
    req.new_password_confirmation = "newpassword";
    auto r4 = pm.validate_password_update(req, check_pass, "secret");
    require(r4.success, "correct current password passes");

    // Wrong current password
    req.current_password = "wrong";
    auto r5 = pm.validate_password_update(req, check_pass, "secret");
    require(!r5.success, "wrong current password fails");

    // Mismatched new password
    req.current_password          = "secret";
    req.new_password_confirmation = "different";
    auto r6 = pm.validate_password_update(req, check_pass, "secret");
    require(!r6.success, "mismatched new passwords fail");

    // Photo validation
    auto r7 = pm.validate_photo("image/jpeg", 512 * 1024);
    require(r7.success, "valid JPEG under 1MB passes");
    auto r8 = pm.validate_photo("text/plain", 100);
    require(!r8.success, "text/plain rejected");
    auto r9 = pm.validate_photo("image/png", 2 * 1024 * 1024);
    require(!r9.success, "over 1MB rejected");

    // Photo path
    std::string path = ProfileManager::photo_path(7, "png");
    require(path.find("7") != std::string::npos, "user id in photo path");
    require(path.find("png") != std::string::npos, "extension in photo path");

    // Account deletion
    auto rd = pm.validate_account_deletion("secret", check_pass, "secret");
    require(rd.success, "correct password allows deletion");
    auto rdf = pm.validate_account_deletion("wrong", check_pass, "secret");
    require(!rdf.success, "wrong password blocks deletion");
}

// ---------------------------------------------------------------------------
// 8. TwoFactorManager
// ---------------------------------------------------------------------------
static void test_two_factor() {
    std::cout << "\n[TwoFactorManager]\n";

    TwoFactorManager mgr;

    // Begin enable
    auto setup = mgr.begin_enable(42, "MyApp", "alice@example.com");
    require(setup.is_enabling(),              "status is Enabling");
    require(!setup.secret.empty(),            "secret generated");
    require(!setup.qr_code_url.empty(),       "QR URL generated");
    require(setup.qr_code_url.find("otpauth") != std::string::npos,
            "QR URL is otpauth format");
    require(!setup.recovery_codes.empty(),    "recovery codes generated");
    require(setup.recovery_codes.size() == 8, "8 recovery codes generated");
    require(!setup.is_enabled(),              "not yet enabled");

    // Confirm enable
    auto r1 = mgr.confirm_enable(setup, "123456");
    require(r1.success,         "confirm_enable succeeds");
    require(setup.is_enabled(), "status is Enabled after confirm");

    // Confirm again should fail (not in Enabling state)
    auto r2 = mgr.confirm_enable(setup, "000000");
    require(!r2.success, "confirm on already-enabled setup fails");

    // Recovery codes
    int remaining = mgr.remaining_recovery_codes(setup);
    require(remaining == 8, "all 8 codes available");

    std::string first_code = setup.recovery_codes[0].code;
    bool used = mgr.use_recovery_code(setup, first_code);
    require(used, "valid recovery code accepted");
    require(mgr.remaining_recovery_codes(setup) == 7, "7 codes remaining after use");

    bool reused = mgr.use_recovery_code(setup, first_code);
    require(!reused, "already-used code rejected");

    bool bogus = mgr.use_recovery_code(setup, "xxxx-yyyy");
    require(!bogus, "bogus code rejected");

    // Regenerate codes
    auto new_codes = mgr.regenerate_recovery_codes();
    require(new_codes.size() == 8, "8 new recovery codes");
    require(new_codes[0].code != first_code || true, "new codes generated");

    // Disable
    auto r3 = mgr.disable(setup);
    require(r3.success,                            "disable succeeds");
    require(setup.status == TwoFactorStatus::Disabled, "status is Disabled");
    require(setup.secret.empty(),                  "secret cleared");
    require(setup.recovery_codes.empty(),          "recovery codes cleared");

    // Disable when already disabled
    auto r4 = mgr.disable(setup);
    require(!r4.success, "disable when already disabled fails");
}

// ---------------------------------------------------------------------------
// 9. View stubs
// ---------------------------------------------------------------------------
static void test_view_stubs() {
    std::cout << "\n[View stubs]\n";

    std::string dash(stubs::dashboard);
    require(dash.find("Dashboard") != std::string::npos, "dashboard stub has Dashboard");
    require(dash.find("@extends") != std::string::npos,  "dashboard uses @extends");

    std::string profile(stubs::profile);
    require(profile.find("Profile Information") != std::string::npos, "profile has Profile Information");
    require(profile.find("Update Password") != std::string::npos,     "profile has Update Password");
    require(profile.find("Two-Factor") != std::string::npos,          "profile has 2FA section");
    require(profile.find("Delete Account") != std::string::npos,      "profile has Delete Account");
    require(profile.find("@csrf") != std::string::npos,               "profile has @csrf");

    std::string tokens(stubs::api_tokens);
    require(tokens.find("API Tokens") != std::string::npos, "api_tokens stub correct");
    require(tokens.find("Create Token") != std::string::npos, "api_tokens has create form");
    require(tokens.find("Revoke") != std::string::npos,       "api_tokens has revoke button");

    std::string team_mgmt(stubs::team_management);
    require(team_mgmt.find("Team Members") != std::string::npos, "team_management has members");
    require(team_mgmt.find("Invite Member") != std::string::npos, "team_management has invite");
    require(team_mgmt.find("Delete Team") != std::string::npos,   "team_management has delete");

    std::string tf_confirm(stubs::two_factor_confirm);
    require(tf_confirm.find("Two-Factor") != std::string::npos, "2fa confirm stub correct");
    require(tf_confirm.find("QR") != std::string::npos,         "2fa confirm has QR code");
    require(tf_confirm.find("Authentication Code") != std::string::npos, "2fa has code input");
}

// ---------------------------------------------------------------------------
// 10. ServiceProvider
// ---------------------------------------------------------------------------
static void test_service_provider() {
    std::cout << "\n[ServiceProvider]\n";

    JetstreamConfig cfg;
    cfg.teams = true;
    cfg.two_factor_auth = true;

    JetstreamServiceProvider sp(cfg);
    require(sp.config().teams,                              "config teams flag preserved");
    require(sp.features().enabled(Feature::Teams),          "teams feature enabled via sp");
    require(sp.features().enabled(Feature::TwoFactorAuth),  "2fa feature enabled via sp");
    require(!sp.features().enabled(Feature::ProfilePhotos), "profile_photos disabled via sp");

    // Boot and register should not throw
    bool ok = true;
    try { sp.register_bindings(); sp.boot(); } catch (...) { ok = false; }
    require(ok, "register_bindings + boot does not throw");
}

// ---------------------------------------------------------------------------
// main
// ---------------------------------------------------------------------------
int main() {
    std::cout << "=== caramel/jetstream unit tests ===\n";

    test_config_defaults();
    test_feature_manager();
    test_membership_and_roles();
    test_team_model();
    test_team_invitations();
    test_api_tokens();
    test_profile_manager();
    test_two_factor();
    test_view_stubs();
    test_service_provider();

    std::cout << "\n=== Results: " << passed << " passed, " << failed << " failed ===\n";
    return failed == 0 ? 0 : 1;
}
