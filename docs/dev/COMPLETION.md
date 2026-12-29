# Completion table

`x::term` carries flags and arguments of the common commands, for a shell which has no completion installed. Order for an
application: completion of the shell, then completion files and manual page, then this table, then files. The table only
fills gaps. It is written from the manual pages; nothing is copied from another completion.

## Use

```cpp
#include <x/term/complete/suggest.hpp>

const x::term::CommandLine line = x::term::split_line("git commit --a", folder);
const std::vector<x::term::Suggestion> found = x::term::suggest(x::term::common_commands(), line);
const std::string word = x::term::fill(found, line.typed); // what Tab may write
```

| Call          | Does |
| ------------- | ---- |
| `split_line`  | Words of the line without quotes, operators apart, word being typed |
| `suggest`     | Commands, sub-commands, flags or values; destructive ones last |
| `fill`        | The only answer, or the common start; never a destructive flag alone |
| `live_values` | Files, folders, commands, processes, users, groups, services, hosts, interfaces, devices, branches, variables: read, no program run |

`suggest` takes any `ValueSource`: an application gives its own values (packages) and calls `live_values` for the others.
Wrappers (`sudo`, `env`, `nohup`, `timeout`...) and variables before the command are passed.

## Format of the tables

Files of `src/x/term/complete/tables/`, one theme each, built into the library; `windows.txt` (`cmd`, PowerShell:
names and arguments, no flag) on Windows only.

| Line                          | Meaning |
| ----------------------------- | ------- |
| `[command] description`       | A command; `[git commit]`: flags of a sub-command |
| `-s --long=kind \| description` | A flag; `=kind`: it takes a value; `[=kind]`: optional |
| `> word kind... \| description` | A sub-command and its arguments |
| `= kind...`                   | Arguments of the command; `...`: the last kind repeats |
| `!` in front                  | Destructive |
| `#`                           | Comment |

Kinds: `text number file folder command pid user group service host interface package signal device branch variable`.

## Check

`ci/scripts/check-completion.sh <checkout>`, as root in a new container, installs the manual pages of the system and looks
for every flag and sub-command in them (built-ins: `help` of bash). CI runs it on Fedora, Debian, Arch, openSUSE and
Alpine. A command without a page on a system is skipped there, and listed.
