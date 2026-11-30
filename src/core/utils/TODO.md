# Vrutti IDE — src/core/utils/ TODO

**Scope:** `vrutti_ide/src/core/utils/` only. Parent `vrutti/` never touched.

## Purpose
The pieces that the whole core is built out of: the JSON, the Base64, the
paths, the error codes, and the readers that go outside.

## Files
| File | What it does | State |
|------|--------------|-------|
| `Json.h/.cpp` | The parser and the writer of the JSON | Real, fuzzed |
| `Base64.h` | The encoding and the decoding, with the checks | Real, tested |
| `ErrorCodes.h/.cpp` | The registry of the error codes and the reporting | Real, generated |
| `Paths.h/.cpp` | Where the program is, and the paths inside it | Real, tested |
| `ProcessRunner.h/.cpp` | Runs a program without a shell | Real, tested |
| `ZipArchive.h/.cpp` | Reads a zip, with the limits and the checks | Real, tested |
| `Inflate.h/.cpp` | The compression of a zip | Real |
| `HttpDownload.h/.cpp` | The download of a file | Real |
| `LineScanner.h/.cpp` | Reads a file line by line | Real |
| `StringPool.h/.cpp` | Keeps one copy of a string that is used many times | Real, unused |

## Tasks (Priority Order)

- [ ] **UT1.** Write the tasks that are not there. The `ErrorCodes.h` is the
      one place where an error code lives, and the generator
      `scripts/generate_error_codes.py` checks that it stays that way. A new
      code goes there and nowhere else.
- [ ] **UT2.** Use the `StringPool`. It is written, and the only user of it
      is nobody: the names of the extensions and the addresses of the files
      are the strings that would use it.
- [ ] **UT3.** Take the person out of the log. A path and a name of a user
      are written to the log of the editor as they are. The log is read by
      the user and sent to the people who help; it should not carry the name
      of the machine of the user.
- [ ] **UT4.** Keep the Base64 honest about the text. The core encodes and
      decodes the bytes of the terminal and the files, and the page still
      uses the old way of decoding at `src/ui/frontend/src/main.ts:147`:
      `decodeURIComponent(escape(atob(b64)))`. The `escape` is a name that
      only exists in old browsers, and the text that comes out is the text
      of the system and not the text of the user.
- [ ] **UT5.** Give the `HttpDownload` its limits. It has to have a size and
      a time of its own, the way the file service and the zip reader have.
- [ ] **UT6.** Give the `Json` the depth it needs. The parser is fuzzed and
      survives; a document of a thousand levels deep must not be able to
      take the stack of the core.

The old note about replacing the JSON with `nlohmann` is **not** open work:
the core does not use `nlohmann` anywhere, and the whole protocol is built
on the JSON of this folder. Replacing it now would mean rewriting the router
of the extension host for no gain.

## Related
- `src/core/ipc/TODO.md` — where the JSON is used the most
- `src/core/memory/TODO.md` — the allocator that would serve the JSON
- `scripts/generate_error_codes.py` — the keeper of the error codes
