<p align="right">
  <strong>zh_CN</strong> · <a href="SECURITY.md">English</a>
</p>

# Security Policy

Do not disclose unpatched security vulnerabilities, credentials, tokens, or directly exploitable details in public issues, Pull Requests, discussions, or chats.

## Reporting Channels

Use GitHub's private vulnerability reporting form first:

<https://github.com/FoloToy/ai-passport/security/advisories/new>

If that option is unavailable to you, open a public issue asking only for a private security contact channel from the maintainers. Do not include vulnerability details or reproduction material; wait for the maintainers to provide a private channel before sharing your report.

## What to Include

Please include as much of the following as possible:

- Affected version, commit, or release channel;
- Affected board, component, and configuration;
- Reproduction steps, minimal PoC, or logs (remove credentials and personal data first);
- Potential impact, exploitation requirements, and suggested remediation.

This repository contains firmware for a wearable AI device. Security issues may involve ESP32-C3 firmware, audio input, wireless capabilities, or protocol handling. If the issue also involves a separately maintained server or service, note the affected endpoint and client version so we can forward it to the appropriate maintainers.

## Handling Process

We will acknowledge, reproduce, and assess the impact of each report, and update it when a fix or mitigation is ready for disclosure. Target response cadence: **acknowledge and provide an initial assessment within 5 business days**; once confirmed as valid, we work toward a **90-day coordinated disclosure window** (adjustable in agreement with the reporter). If you have not received a reply after 7 days, please follow up through another channel (email or GitHub).

## Notes for Contributors

- Do not put real user data, access tokens, private keys, or internal endpoints in issues, test fixtures, or commits.
- If you accidentally commit sensitive information, report it privately immediately; merely deleting the file from the working tree does not guarantee secrets are removed from Git history.
- Use public issues for ordinary bugs, documentation fixes, and feature requests—do not use the security disclosure channel for them.
