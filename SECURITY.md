# Security Policy

## Supported versions

Only the latest `main` branch is supported. Winix is pre-1.0 and receives
security fixes on the main branch only.

## Reporting a vulnerability

Please report vulnerabilities privately through GitHub Security Advisories
on this repository (Security → Report a vulnerability), or contact the
maintainer through GitHub. Do not open a public issue for security flaws.

Include: affected part/version, target architecture and compiler, and a
minimal reproduction (element names, property values, or input bytes for
decoders).

## Scope notes

- Winix runs inside the host OS with full trust. The surface that matters
  is untrusted-data handling: the backbuffer/flush boundary, property
  values coming from applications, and — from Part 4 on — the PNG/JPG/SVG/TTF
  decoders that parse OS-supplied file bytes.
- The engine must never crash the host on bad input: invalid names, unknown
  properties and out-of-range values return error codes instead.
- The `read_file` callback is implemented by the host OS; path handling and
  file access control are the OS's responsibility, not Winix's.
