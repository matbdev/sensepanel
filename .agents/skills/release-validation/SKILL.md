---
name: release-validation
description: Run SensePanel build, automated tests, visual checks, security review, local packaging, and evidence-based completion reporting without hardware or root assumptions.
---

# Release validation workflow
Read `docs/TESTING.md`, `docs/SECURITY.md`, `docs/DELIVERY.md`, `docs/PRODUCT.md`. Confirm Git feature branch and no destructive changes. Run clean CMake debug/release configuration and tests; fix failures, inspect actual logs. Review typed command factory and all process calls, profile imports, privileges, permissions, dependency licenses, no telemetry. Run demo/fake scenarios including timeouts, missing CLI, ambiguous identities and stale writes. Verify real GUI screenshots if session supports, otherwise note gap. Stage package locally, inspect files/dependencies/desktop entry, calculate SHA256; do not install globally or publish. Mark all P/T IDs with actual evidence; hardware tests not run by default. Update STATUS.md and README. Report remaining blockers explicitly; no fabricated metrics, screenshots or pass claims.
