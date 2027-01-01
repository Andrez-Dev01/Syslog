# Long-term vision

Ideas for where SysLog could go after the command-line tool is useful. **Nothing on this page is
built**, and it may change. For what exists today, see the [README](../README.md).

## Planned product workflow

1. Collect or import a supported log file.
2. Parse it into structured events using the C++ engine.
3. Normalize timestamps, severity and source fields where format permits.
4. Group recurring messages and search for relevant event sequences.
5. Review a timeline and supporting raw-event evidence.
6. Optionally request an AI explanation of the selected evidence.
7. Export an investigation report or share it within an authorized workspace.

**Root cause is a hypothesis until verified.** Correlated timestamps alone do not prove causation.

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

## Later milestones

- [ ] **S4 — API:** Go service wrapping a stable native processing boundary, auth and job execution.
- [ ] **S5 — Web:** Log search, incident detail, charts, history and accessible evidence viewer.
- [ ] **S6 — AI:** Redacted evidence retrieval, evaluation cases and incident summaries.
- [ ] **S7 — SaaS beta:** Secure tenant isolation, retention, monitoring, MCP and usage quotas.
- [ ] **S8 — Business validation:** Pilot users, billing research and production hardening.
