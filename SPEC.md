# Caramel Jetstream

C++ port of Laravel Jetstream — full application starter kit.

## Overview
Jetstream builds on Fortify adding teams, API token management, profile management,
and two-factor authentication with full views.

## Dependencies
- `caramel::fortify`, `caramel::sanctum`
- `caramel::database`, `caramel::auth`, `caramel::view`

## Components
1. **teams** — Team model, membership, roles, invitations
2. **api_tokens** — Token management UI/API (wraps Sanctum)
3. **profile_management** — Profile photo, name, email updates
4. **two_factor** — 2FA setup UI (wraps Fortify)
5. **views** — Dashboard, profile, team management views
6. **config** — Features toggle, stack selection
7. **tests** — Unit tests

## File Structure
```
include/caramel/jetstream/
  jetstream.hpp
  team.hpp
  membership.hpp
  features.hpp
  service_provider.hpp

tests/jetstream.cpp → jetstream_unit
```
