# Security policy

## Supported versions

glintfx is pre-1.0. A security fix goes to the `main` branch first, and then to
the next version tag. Older tags get no separate fix.

| Version | Security fixes |
|---|---|
| The `main` branch | Yes |
| The most recent [version tag](https://github.com/petrinhu/GlintFx/tags) | Yes, in the next tag |
| Older tags | No. Move to the most recent tag. |

## Report a vulnerability

**Do not open a public issue, discussion or pull request for a security
problem.**

Use the
[private report form](https://github.com/petrinhu/GlintFx/security/advisories/new)
of this repository. You need a GitHub account. Only you and the maintainers can
read the report.

Please include:

- the glintfx version: a tag or a commit;
- the operating system;
- what an attacker can do with the problem;
- the smallest program or file that shows the problem, and the steps to run it.

The project does not promise a response time.

## What counts as a security problem

glintfx reads data that can come from someone else, such as a PNG file. A
damaged or hostile file must end in a refusal. It must never make the library
crash, read outside the file or write outside the memory that your program gave
it. If you find a file that does, report it with the private form.

A crash after a call that breaks a documented rule of the API is different. One
example is reading the value of a result that holds an error, as explained in
[`docs/api-conventions.md`](https://github.com/petrinhu/GlintFx/blob/main/docs/api-conventions.md#reading-the-wrong-value-is-a-precondition-violation-read-this-before-your-program-crashes).
For that, open a normal
[bug report](https://github.com/petrinhu/GlintFx/issues/new?template=bug_report.yml)
if you think that the rule or its documentation is wrong.

---

Last reviewed: 2026-12-11.
Owner: the glintfx maintainers. To report an inaccuracy in this page, open an
[issue](https://github.com/petrinhu/GlintFx/issues).
