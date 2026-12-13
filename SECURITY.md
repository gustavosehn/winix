# Security

Winix Engine runs inside the host operating system with full access to the
machine, and it parses untrusted files supplied by the host (images and
fonts). Malformed files must never crash the host: decoders and property
handling are expected to reject bad input with status codes.

Please report vulnerabilities privately to the maintainer through GitHub
instead of opening a public issue, so a fix can be prepared before details
are published. Include the affected version, a description of the problem
and, if possible, a minimal file or sequence of API calls that triggers it.
