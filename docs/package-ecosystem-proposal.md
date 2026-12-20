# FChicken package ecosystem — proposal

**Status:** design proposal only. No package format, registry, package manager or signing implementation is currently claimed as complete.

## Goals

- A small, inspectable package format.
- Reproducible package metadata.
- Signed repository indexes and verifiable package digests.
- Clear architecture and ABI constraints.
- No package installation into kernel-owned paths by default.

## Proposed package artifact

The tentative .fcp suffix is reserved as a proposal and is not a stable format yet. A future package should contain:

- A manifest with package name, version, architecture, ABI, dependencies and license.
- A payload tree with explicit install paths.
- File digests and metadata.
- Optional maintainer scripts only after a safe execution model is defined.

## Repository metadata

A repository should publish a signed index mapping package identifiers and versions to immutable artifact digests. Clients must verify signatures and digests before installation. Transport security alone is not a substitute for repository signing.

## Install transaction requirements

Before a package manager is implemented, the design must specify conflict detection, rollback behavior, file ownership tracking, dependency resolution, uninstall semantics and protections for system-critical paths.

## Milestones

1. Write a versioned manifest schema.
2. Implement a read-only package inspector.
3. Implement deterministic archive creation and extraction tests.
4. Add repository index generation and signature verification.
5. Implement transactional install / upgrade / remove.
6. Integrate the package workflow into Classic only after the base userland is stable.

Until those milestones are implemented and tested, the package system remains a proposal.
