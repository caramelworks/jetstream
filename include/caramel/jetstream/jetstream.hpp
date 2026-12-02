#pragma once
// caramel/jetstream/jetstream.hpp — Caramel Jetstream master include
//
// Port of Laravel Jetstream — full application starter kit.
// Provides teams, API tokens, profile management, and 2FA.
//
// Quick start:
//   #include <caramel/jetstream/jetstream.hpp>
//
//   // Check a feature
//   caramel::jetstream::FeatureManager fm(cfg);
//   if (fm.enabled(caramel::jetstream::Feature::Teams)) { ... }
//
//   // Manage tokens
//   caramel::jetstream::ApiTokenManager tokens;
//   auto [view, plain] = tokens.create_token(user_id, "mobile");
//
//   // Team operations
//   caramel::jetstream::Team team = caramel::jetstream::make_personal_team(1, "Alice");
//   team.invite("bob@example.com", "editor");

#include <caramel/jetstream/config.hpp>
#include <caramel/jetstream/features.hpp>
#include <caramel/jetstream/membership.hpp>
#include <caramel/jetstream/team.hpp>
#include <caramel/jetstream/api_tokens.hpp>
#include <caramel/jetstream/profile.hpp>
#include <caramel/jetstream/two_factor.hpp>
#include <caramel/jetstream/views.hpp>
#include <caramel/jetstream/service_provider.hpp>
