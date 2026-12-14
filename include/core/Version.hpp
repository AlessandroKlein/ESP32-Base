// =============================================================================
// ESP32-Base — Firmware Version (SINGLE SOURCE OF TRUTH)
// =============================================================================
// This file defines the version macros used by ALL code.
// platformio.ini injects -D BASE_FW_VERSION="..." at compile time.
// DO NOT define BASE_FW_VERSION in platformio.ini if you want to use this file.
// =============================================================================

#pragma once

// --- SemVer: MAJOR.MINOR.PATCH ---
// MAJOR: breaking changes in public API / protocol / storage
// MINOR: backwards-compatible new functionality
// PATCH: bugfixes, internal improvements, docs
#define BASE_FW_VERSION        "0.13.0"

// --- Hardware / Board revision ---
// Change when PCB changes (rev0, rev1, rev2... or v1.0, v1.1...)
#define BASE_HW_VERSION        "rev0"

// --- Config schema version (NVS / LittleFS) ---
// Increment when config structure changes (fields added, renamed, removed)
#define BASE_CONFIG_SCHEMA_VERSION 1

// --- Protocol version (API / MQTT / OTA / WebSocket) ---
// Increment when message format between device and server changes
#define BASE_PROTOCOL_VERSION  1

// --- Build metadata (injected by platformio.ini if desired) ---
#ifndef BASE_BUILD_TIMESTAMP
#define BASE_BUILD_TIMESTAMP   __DATE__ " " __TIME__
#endif
#ifndef BASE_GIT_COMMIT
#define BASE_GIT_COMMIT        "dev"
#endif