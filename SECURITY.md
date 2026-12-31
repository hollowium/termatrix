# Security policy

## Supported versions

Security fixes are applied to the latest released 1.x version.

## Reporting a vulnerability

Please do not open a public issue for a security problem. Use GitHub's private
vulnerability reporting form: open the repository's **Security** tab and choose
**Report a vulnerability**.

Include the affected version, platform and terminal, steps to reproduce, and the impact you
expect. This is a small volunteer project, so response times may vary; reports are reviewed
as soon as practical.

## Scope

Termatrix runs locally with the privileges of the current user. It does not use the network,
read or write data files, or handle credentials. Relevant reports include memory-safety
bugs, excessive resource use from hostile command-line or terminal input, terminal escape
injection, and problems in the build or check scripts.

Ordinary bugs and feature requests belong in the public issue tracker.
