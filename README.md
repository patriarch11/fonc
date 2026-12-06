# FONC - Finances ON C
---
Decentralized finances tracker for the MacOS and IOS, the core written in C, the Swift part will use those core through C-api
---

### Setup for local development
Just run `cd core && make clean && make gen && make`

### Make targets (core)
`make gen` - embed a migrations
`make test` - run a tests
`make format` - format .c, .h, .sql files

### Project structure overview
```
core/
  include/ - the public headers, which will be included by the Swift part, contains PUBLIC ONLY CONTRACTS
  migrations/ - the sql migrations, up only, a downgrade not supports by the application
  src/ - the core internal implementation
  tests/ - the core integrations test, uses a in-memory or temp-file sqlite db
```

**CAUTION: CORE IS NOT THREAD-SAFE BY DESIGN, as it is just app for my personal usage**
