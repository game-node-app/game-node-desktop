---
release: none
---

Use a closed ephemeral localhost port in offline update and HTTP client tests instead of port 9, eliminating 20 seconds of connect-timeout waits on every `gn.engine` test run.
