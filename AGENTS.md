This is a Blood package (`package.blood` + `.blood` files).
Run `blood guide` for syntax/laws, `blood guide std` for typed stdlib signatures, and `blood guide list` for all topics.
Run `./check.sh` after edits.

## Rules
- UI strings and code comments in Spanish, identifiers in English.
- No network requests except the updates in `renew.blood`: a document must never make the app connect to the internet.
- Bump the version in both `package.blood` and `VERSION` in `state.blood`.

## Commits
Conventional commits. No AI attribution trailers.
