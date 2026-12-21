# Security and support

All releases in this fork are experimental. Use disposable data only. There is no stable release recommended for real credentials. Fixes are developed on the active branch. Older preview binaries do not receive backports.

## What the beta protects

In 1.1-beta2-r2, master and account password input is masked. Saved passwords require an explicit **v** to display for up to five seconds. Length, usernames, notes, file names and service names can still be visible. Closing a vault clears application state. Physical erasure of RAM is unverified.

**OK** on the field screen sends the selected text to the active USB host, even while masked. Use a trusted host and a blank local document with dummy data. Keep the device, launcher, card, recovery files and private backups under your control.

## Before real use

The inherited vault writer uses AES-ECB and a separate checksum. It does not provide authenticated encryption. See [OWASP storage guidance](https://cheatsheetseries.owasp.org/cheatsheets/Cryptographic_Storage_Cheat_Sheet.html#cipher-modes). The test build keeps the existing format. It performs no automatic conversion.

Before recommending real credentials, plan a versioned authenticated format using a maintained library. Review the design independently. Test opt-in migration on copies, preserve the original, verify a fresh reopen and prove recovery on the target hardware. A passing round trip establishes functional behavior only.

## Reporting a concern

Use GitHub's **Security → Report a vulnerability** if available. If the button is missing, request a private reporting channel from the maintainer without posting sensitive details. Include the build, board revision, operating system and a minimal description using invented examples. Keep passwords, vault files, recovery files, serial numbers and unredacted screenshots out of reports and logs.
