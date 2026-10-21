# SysLog

**Find the signal in your system logs.**

SysLog is a **C++-first log analysis project** evolving toward an AI-assisted investigation platform for developers, IT teams, and smaller engineering organizations. The intended product combines a local command-line analysis engine, a hosted dashboard, evidence-linked incident summaries, and controlled AI-agent integrations.

> **Status: Architecture / project foundation.** The current GitHub repository contains a README only. The C++ engine, CLI, Go API, web application, MCP tools, AI investigator, and hosted SaaS are **planned, not yet implemented**. No live demo or tested installation is available.

[Architecture proposal](docs/ARCHITECTURE.md) · [Engineering principles](#engineering-principles) · [Development roadmap](#development-roadmap)

## Why SysLog?

Every server and application leaves a trail of events. When an incident occurs, engineers may have to sift through enormous quantities of text to find the first relevant error, group repeated failures, and reconstruct what happened. Enterprise observability suites are powerful, but smaller teams may want a simpler path from **raw logs to an explainable investigation**.

SysLog aims to help developers:

- Read and categorize supported log formats without manual scanning.
- Filter records by severity, time, keyword, and source.
- Find repeated errors and suspicious event patterns.
- Compare event windows before and after an incident or deployment.
- Use AI to **summarize evidence**, without inventing a proven root cause.
- Keep sensitive log processing local when the hosted service is not needed.

The product is **not** positioned as a replacement for every feature in major observability platforms.

## Who is it for?

- Developers debugging applications and services.
- IT technicians investigating local or server logs.
- Homelab operators who want a lightweight local CLI.
- Smaller DevOps teams looking for incident summaries and shared investigation history.

## Planned product workflow

1. Collect or import a supported log file.
2. Parse it into structured events using the C++ engine.
3. Normalize timestamps, severity and source fields where format permits.
4. Group recurring messages and search for relevant event sequences.
5. Review a timeline and supporting raw-event evidence.
6. Optionally request an AI explanation of the selected evidence.
7. Export an investigation report or share it within an authorized workspace.

**Root cause is a hypothesis until verified.** Correlated timestamps alone do not prove causation.

## Feature status

| Capability | Intended outcome | Stage |
| --- | --- | --- |
| C++ log parser | Parse one explicitly documented format with malformed-line handling | Planned first milestone |
| Local CLI | Analyze, filter and summarize files | Planned core |
| Error clustering | Group repeated or normalized event messages | Planned core |
| Structured output | JSON summaries for other tools | Planned core |
| Tests and benchmarks | Validate parsing correctness and measured performance | Planned core |
| Go API | Expose validated log analysis and incident resources | Planned SaaS |
| React dashboard | Search, severity charts, timelines and evidence inspection | Planned SaaS |
| AI incident summaries | Explain relevant events with citations and uncertainty | Planned beta |
| MCP tools and SDK | Agent-accessible investigation with scoped credentials | Planned beta |
| Multi-tenant ingestion | Hosted log intake, retention and usage controls | Future SaaS |
| Live alerts and advanced correlation | Operational integrations at higher scale | Future research |

## Example investigation (illustrative)

Consider a service that produces:

```text
2026-10-19T10:14:21Z INFO  auth login successful
2026-10-19T10:14:24Z ERROR db connection failed
2026-10-19T10:14:25Z ERROR db connection failed
2026-10-19T10:14:26Z WARN  payments request timed out
```

A future SysLog report could count repeated errors, show their position on a timeline, identify the likely relationship worth investigating, and link each conclusion to the original lines. These example records are fictional and **are not proof of working parsing or AI behavior**.

## Proposed architecture

**C++ remains the core parsing engine.** A later Go API coordinates authorized jobs, storage and cloud workflows, while the browser provides a UI for investigation.

```mermaid
flowchart TD
    File[Local log files] --> CLI[C++ parser library + CLI]
    CLI --> Output[Local JSON and summaries]
    Agent[Compatible AI client] --> MCP[MCP adapter]
    UI[React / Next.js dashboard] --> API[Go API]
    MCP --> API
    API --> Jobs[Bounded ingestion & analysis jobs]
    Jobs --> CPP[C++ parsing engine]
    CPP --> Store[(Log store + metadata)]
    API --> Store
    API --> AI[Optional AI investigator]
```

The C++ engine should also be useful **without any hosted SaaS, AI service, or user account**. In the first release the CLI will process local files; hosted ingestion comes later.

[Detailed architecture proposal](docs/ARCHITECTURE.md)

## Proposed stack

| Area | Technology | Why |
| --- | --- | --- |
| Local analysis | C++20 + Standard Library | Data structures, parsing, explicit performance and memory behavior |
| Build | CMake | Portable, reproducible native builds |
| Core tests | CTest + selected C++ test framework | Observable correctness and regressions |
| Cloud backend | Go | Lightweight services, ingestion coordination and typed APIs |
| Web frontend | React, TypeScript, Next.js | Search, investigation UI, dashboards |
| Metadata | PostgreSQL | Workspaces, permissions, incidents and job state |
| High-volume logs | Object storage initially; specialized log index if justified | Retention and query economics |
| AI | Model gateway over selected, redacted evidence | Explain event patterns and possible causes |
| Developer access | REST, SDKs, MCP | Controlled integration with developer workflows |
| Delivery | Docker, GitHub Actions and monitoring | CI/CD and operational consistency |

Only the architecture and README currently exist on GitHub; stack selections are implementation proposals, not existing dependencies.

## Getting started

You can clone the documentation-only project:

```bash
git clone https://github.com/Andrez-Dev01/Syslog.git
cd Syslog
```

There is **not yet a `CMakeLists.txt`, `src/` directory, executable, or test suite** in the remote repository. Build, install and CLI commands will be published after the foundational implementation is committed and verified.

### Planned CLI interface (not runnable yet)

```bash
# Proposed UX only; no syslogctl executable exists yet
syslogctl analyze ./sample.log
syslogctl search ./sample.log --severity error
syslogctl report ./sample.log --format json
```

`syslogctl` is a proposed command name to avoid ambiguity with Unix systems' existing `syslog` terminology. The final CLI interface will be decided during implementation.

## AI, MCP and developer platform — planned

The first AI capability will be **evidence-linked incident summarization**. Models will receive a scoped, limited set of redacted log events and must identify uncertainty. No autonomous remediation, shell execution, or privileged infrastructure actions are part of the initial release.

Candidate read-only MCP tools:

| Tool | Proposed behavior |
| --- | --- |
| `search_logs` | Query authorized indexed event records |
| `get_error_clusters` | Retrieve recurring error groups and counts |
| `summarize_incident` | Explain a selected incident based on included evidence |
| `compare_deployments` | Compare approved event windows with version metadata, when available |

The CLI and the SaaS API should use the **same C++ parsing contract** so that the same log data produces compatible structured results.

## Engineering principles

1. **Correctness before optimization.** Define formats and test malformed input.
2. **Streaming and bounded memory.** Avoid assuming an entire large file fits in RAM.
3. **Evidence over speculation.** Keep original event references alongside summaries.
4. **Measure before optimizing.** Benchmark representative files and report real results.
5. **Least privilege.** Processing logs must not require unnecessary machine or cloud access.
6. **Local-first by default.** Never upload log content automatically from the CLI.
7. **Stable parsing contracts.** The CLI, API, and AI pipeline share typed event schemas.
8. **Realistic failure handling.** Timeouts, corrupt files, unusual encodings and partial records require explicit behavior.

## Security and privacy

Logs may contain tokens, passwords, customer identifiers, stack traces, and sensitive infrastructure details. Planned safeguards include:

- Local-only processing unless a user explicitly configures cloud upload.
- Redaction before cloud storage or external AI use, with visible failure/coverage limitations.
- File size, decompression, memory, CPU and execution-time limits.
- Tenant-scoped authorization, retention and deletion for hosted data.
- Strictly read-only first-generation MCP tools.
- Safe handling of log messages as untrusted input (including prompt-injection attempts).
- Dependency scanning, native code sanitizers, fuzzing, and secret scanning in CI.

These safeguards are **not implemented yet**, and the proposed platform should not be used for sensitive production logs until the necessary controls and audits exist.

## Testing and performance plan

The first C++ suite should test parsing, timestamp and severity handling, filtering, empty files, malformed lines, encodings and resource limits. Add CTest, compiler warnings, sanitizers and fuzz tests where supported. Benchmark throughput and peak memory on representative datasets and publish the methodology before making any speed claims.

## Development roadmap

- [ ] **S0 — Foundation:** CMake, minimal executable, parser library interface, test harness, examples.
- [ ] **S1 — Parsing:** One documented log format, safe errors, structured event model.
- [ ] **S2 — CLI analysis:** Filtering, frequency counts, JSON output, reproducible fixtures.
- [ ] **S3 — Reliability:** Streaming behavior, sanitizers, fuzzing and performance baselines.
- [ ] **S4 — API:** Go service wrapping a stable native processing boundary, auth and job execution.
- [ ] **S5 — Web:** Log search, incident detail, charts, history and accessible evidence viewer.
- [ ] **S6 — AI:** Redacted evidence retrieval, evaluation cases and incident summaries.
- [ ] **S7 — SaaS beta:** Secure tenant isolation, retention, monitoring, MCP and usage quotas.
- [ ] **S8 — Business validation:** Pilot users, billing research and production hardening.

Do not mark milestones complete based on proposed docs or generated code that has not been tested.

## Documentation

- [Architecture proposal](docs/ARCHITECTURE.md) — component boundaries, parsing contracts, storage and security.
- Future: format specification, CLI reference, performance benchmarks, threat model, ADRs and deployment documentation.

## Contributing

Project architecture is still being defined. Bug reports, log format proposals, benchmark ideas and code reviews can be discussed through GitHub. Coordinate before implementing a new parser or changing the event format; a formal contributor guide will follow the first working foundation.

## License

**No license is currently included in the repository.** A public repository is not automatically open source for reuse. A license and contribution terms will be selected before inviting external code submissions.

---

**SysLog's goal:** help technical teams move from raw events to understandable, verifiable incident evidence.
