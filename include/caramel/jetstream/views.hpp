#pragma once
// caramel/jetstream/views.hpp — Jetstream view stubs
//
// Provides stub view templates for dashboard, profile, and team management.
// In a real app these would be Blade templates; here they are C++ string
// literals (the same approach used by Breeze) published to resources/views/.

#include <string>

namespace caramel::jetstream::stubs {

// ---------------------------------------------------------------------------
// Dashboard view
// ---------------------------------------------------------------------------
inline constexpr const char* dashboard =
R"blade(@extends('layouts.app')

@section('content')
<div class="container">
  <h1>Dashboard</h1>
  <p>Welcome back, {{ auth()->user()->name }}!</p>
</div>
@endsection
)blade";

// ---------------------------------------------------------------------------
// Profile view — shows name/email form + 2FA panel + API tokens panel
// ---------------------------------------------------------------------------
inline constexpr const char* profile =
R"blade(@extends('layouts.app')

@section('content')
<div class="container">
  <h1>Profile</h1>

  {{-- Update Profile Information --}}
  <section>
    <h2>Profile Information</h2>
    <form method="POST" action="/user/profile-information">
      @csrf @method('PUT')
      <label>Name <input type="text" name="name" value="{{ auth()->user()->name }}"></label>
      <label>Email <input type="email" name="email" value="{{ auth()->user()->email }}"></label>
      <button type="submit">Save</button>
    </form>
  </section>

  {{-- Update Password --}}
  <section>
    <h2>Update Password</h2>
    <form method="POST" action="/user/password">
      @csrf @method('PUT')
      <label>Current Password <input type="password" name="current_password"></label>
      <label>New Password <input type="password" name="password"></label>
      <label>Confirm <input type="password" name="password_confirmation"></label>
      <button type="submit">Update Password</button>
    </form>
  </section>

  {{-- Two-Factor Authentication --}}
  <section>
    <h2>Two-Factor Authentication</h2>
    @if(auth()->user()->two_factor_enabled)
      <form method="POST" action="/user/two-factor-authentication">
        @csrf @method('DELETE')
        <button type="submit">Disable 2FA</button>
      </form>
    @else
      <form method="POST" action="/user/two-factor-authentication">
        @csrf
        <button type="submit">Enable 2FA</button>
      </form>
    @endif
  </section>

  {{-- Delete Account --}}
  <section>
    <h2>Delete Account</h2>
    <form method="POST" action="/user">
      @csrf @method('DELETE')
      <label>Password <input type="password" name="password"></label>
      <button type="submit" class="danger">Delete Account</button>
    </form>
  </section>
</div>
@endsection
)blade";

// ---------------------------------------------------------------------------
// API Tokens view
// ---------------------------------------------------------------------------
inline constexpr const char* api_tokens =
R"blade(@extends('layouts.app')

@section('content')
<div class="container">
  <h1>API Tokens</h1>

  {{-- Create Token --}}
  <section>
    <h2>Create Token</h2>
    <form method="POST" action="/user/api-tokens">
      @csrf
      <label>Token Name <input type="text" name="name" placeholder="My App"></label>
      <fieldset>
        <legend>Permissions</legend>
        <label><input type="checkbox" name="abilities[]" value="read" checked> Read</label>
        <label><input type="checkbox" name="abilities[]" value="create"> Create</label>
        <label><input type="checkbox" name="abilities[]" value="update"> Update</label>
        <label><input type="checkbox" name="abilities[]" value="delete"> Delete</label>
      </fieldset>
      <button type="submit">Create</button>
    </form>
  </section>

  {{-- Token List --}}
  <section>
    <h2>Existing Tokens</h2>
    @foreach($tokens as $token)
    <div>
      <span>{{ $token->name }}</span>
      <form method="POST" action="/user/api-tokens/{{ $token->id }}">
        @csrf @method('DELETE')
        <button type="submit">Revoke</button>
      </form>
    </div>
    @endforeach
  </section>
</div>
@endsection
)blade";

// ---------------------------------------------------------------------------
// Team management view
// ---------------------------------------------------------------------------
inline constexpr const char* team_management =
R"blade(@extends('layouts.app')

@section('content')
<div class="container">
  <h1>Team: {{ $team->name }}</h1>

  {{-- Team Settings --}}
  <section>
    <h2>Team Settings</h2>
    <form method="POST" action="/teams/{{ $team->id }}">
      @csrf @method('PUT')
      <label>Team Name <input type="text" name="name" value="{{ $team->name }}"></label>
      <button type="submit">Save</button>
    </form>
  </section>

  {{-- Team Members --}}
  <section>
    <h2>Team Members</h2>
    @foreach($team->members as $member)
    <div>
      <span>{{ $member->name }} — {{ $member->role }}</span>
      <form method="POST" action="/teams/{{ $team->id }}/members/{{ $member->id }}">
        @csrf @method('DELETE')
        <button type="submit">Remove</button>
      </form>
    </div>
    @endforeach
  </section>

  {{-- Invite Member --}}
  <section>
    <h2>Invite Member</h2>
    <form method="POST" action="/teams/{{ $team->id }}/invitations">
      @csrf
      <label>Email <input type="email" name="email"></label>
      <select name="role">
        <option value="admin">Admin</option>
        <option value="editor">Editor</option>
        <option value="viewer">Viewer</option>
      </select>
      <button type="submit">Invite</button>
    </form>
  </section>

  {{-- Delete Team --}}
  @if(auth()->user()->id === $team->owner_id && !$team->personal)
  <section>
    <h2>Delete Team</h2>
    <form method="POST" action="/teams/{{ $team->id }}">
      @csrf @method('DELETE')
      <button type="submit" class="danger">Delete Team</button>
    </form>
  </section>
  @endif
</div>
@endsection
)blade";

// ---------------------------------------------------------------------------
// 2FA confirmation view
// ---------------------------------------------------------------------------
inline constexpr const char* two_factor_confirm =
R"blade(@extends('layouts.app')

@section('content')
<div class="container">
  <h1>Confirm Two-Factor Authentication</h1>
  <p>Please scan the QR code below with your authenticator app, then enter the code.</p>

  <div id="qr-code">{{ $qr_code_svg }}</div>

  <form method="POST" action="/user/confirmed-two-factor-authentication">
    @csrf
    <label>Authentication Code <input type="text" name="code" autocomplete="one-time-code"></label>
    <button type="submit">Confirm</button>
  </form>
</div>
@endsection
)blade";

} // namespace caramel::jetstream::stubs
