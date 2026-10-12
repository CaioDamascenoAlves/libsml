# Security Policy

libsml parses untrusted text (SMILES strings), so memory-safety bugs in the
parser are security bugs.

## Supported versions

Only the latest release receives fixes.

## Reporting a vulnerability

Please report vulnerabilities privately through GitHub's
"Report a vulnerability" button in the Security tab of this repository
(private vulnerability reporting). Do not open a public issue.

Include the SMILES input (or a file) that triggers the problem, the commit or
version, compiler and flags, and the sanitizer or Valgrind output if available.
You can expect an initial response within 7 days.
