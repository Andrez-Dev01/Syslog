# Log format

SysLog reads one format so far. Each line is one event:

```text
<timestamp> <severity> <source> <message>
```

```text
2026-10-19T10:14:24Z ERROR db connection failed
```

Fields are separated by one or more spaces or tabs. Leading whitespace is ignored.

| Field | Rules |
| --- | --- |
| `timestamp` | `YYYY-MM-DDTHH:MM:SSZ`, always UTC. May have 1 to 9 fractional digits (`24.123Z`); precision below a millisecond is dropped. The date must exist. |
| `severity` | `TRACE`, `DEBUG`, `INFO`, `WARN`, `ERROR` or `FATAL`, in uppercase. |
| `source` | One word, such as a service name. |
| `message` | The rest of the line, kept byte for byte. Required. |

A single trailing carriage return is removed, so files with Windows line endings work.

## Errors

A line that breaks a rule is reported with its line number and the first problem found:
`blank line`, `invalid timestamp`, `missing severity`, `unknown severity`, `missing source` or
`missing message`.

## Not supported yet

- Timezone offsets such as `+02:00`, and leap seconds (`:60`)
- Lowercase severities and aliases such as `WARNING`
- Events spanning several lines, such as stack traces
