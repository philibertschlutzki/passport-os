<p align="right">
  <strong>zh_CN</strong> · <a href="PULL_REQUEST_TEMPLATE.md">English</a>
</p>

> GitHub uses the English PR template by default. This file serves as an alternate reference; submitted PR titles and bodies must still be in English.

## Summary

<!-- What problem does this PR solve? What user-visible behavior changes? -->

## Scope and Compatibility

- Affected board/revision:
- Affected subsystem:
- Wiring or pin mapping impact: None
- Flash, partition, or persistent data impact: None
- Backward compatibility impact: None

## Verification

| Check | Result | Evidence or Notes |
| --- | --- | --- |
| Build | PASS / FAIL / NOT RUN | |
| Host tests | PASS / FAIL / NOT RUN | |
| Device tests | PASS / FAIL / NOT RUN | |
| Unverified | — | List checks that still require a board, instrument, or user |

Commands run:

```text
./tools/validate.sh
```

## On-Device Evidence

<!-- When applicable, record board revision, observed behavior, logs, measurements, and display photos/screenshots. Do not include credentials or private device QR secrets. -->

## Checklist

- [ ] Reviewed the full diff and excluded unrelated or generated files.
- [ ] Ran relevant verification commands, or explained why they were not run.
- [ ] Reported build, host tests, and device tests separately.
- [ ] Updated authoritative docs for any changed hardware facts or long-term behavior.
- [ ] Updated `docs/CHANGELOG.zh_CN.md` if user-visible behavior, compatibility, or release flow changed.
- [ ] Removed credentials, private device links, personal data, and unredacted logs.
