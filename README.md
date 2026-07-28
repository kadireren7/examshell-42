# ExamShell

ExamShell is a terminal-based C exam engine with Git-based submissions,
isolated workspaces, and automated grading.

> ExamShell is an independent project by **kaaltint (Kadir Eren Altintas)**.
> It was not prepared, supported, or endorsed by 42 Network, 42 Türkiye, or
> 42 İstanbul and is not affiliated with them.
>
> This repository contains only the author's original simulator engine and
> original `demo_pool/` content.

## Current scope

The simulator engine is functional, but this repository is not distributed
with a complete, ready-to-use exam question library. The bundled `demo_pool/`
contains only three original exercises, so only the `demo` mode has enough
questions to run out of the box.

The `exam00`, `exam01`, `exam02`, and `final` modes require a larger exercise
pool with enough questions at the levels used by their exam plans. If one of
these modes reports that the exercise pool is too small, add your own exercise
directories and point `EXAMSHELL_POOL` at their parent directory:

```sh
EXAMSHELL_POOL=/path/to/your/exercise-pool 42-examshell exam00
```

Each exercise must provide the metadata, subject, reference implementation,
and test inputs or harness described in
[Bring your own exercise pool](#bring-your-own-exercise-pool). Users are
responsible for creating or obtaining content they have the right to use;
this project does not download or include an external question pool.

## What it does

- Runs timed exams with multiple questions drawn from an exercise pool
- Serves each question by level and difficulty, avoiding recent repeats
- Accepts submissions only through a real Git push to a local bare repository
- Compiles with `-Wall -Wextra -Werror`, then checks required files, allowed
  functions, and allowed headers before running a single test
- Compares submission output against a freshly built reference implementation,
  byte for byte, on every test case
- Writes a full trace of every attempt, without ever printing the expected
  output
- Automatically backs up and restores source files around grading, so a
  submission can never leave the working copy worse than it found it
- Ships a self-test mode that sits every exercise in the pool as its own
  student, using the same Git and grading path a real session uses

## Engine and exercise pool are separate

The exercise pool is data, not code. Every exercise is a directory with a
subject, a reference implementation, and a small `meta.txt` describing it;
the engine (`src/`, `include/`) knows how to find, parse, and grade against
that directory, and nothing in the engine names a specific exercise.

This repository ships `demo_pool/`, three small original exercises that
exist to demonstrate the engine end to end (a fixed-file program, a
wildcard-file program, and a function exercise with a provided header). It
is not a full exam pool — see [Bring your own exercise pool](#bring-your-own-exercise-pool)
to point ExamShell at a larger one.

## Requirements

- A POSIX-compatible system
- A C compiler available as `cc`
- `make`
- `git`
- `nm` from binutils

## Installation

```sh
git clone https://github.com/kadireren7/examshell.git
cd examshell
make install
```

`make install` builds the project and installs the `42-examshell` launcher in
`~/.local/bin`. The name is intentionally distinct so it never collides with
any similarly-named tool. This installation step is required before first
use.

If `~/.local/bin` is not already in your `PATH`, add it to your shell
configuration:

```sh
export PATH="$HOME/.local/bin:$PATH"
```

Then start ExamShell from anywhere:

```sh
42-examshell
```

Keep the cloned repository in place after installation because the launcher
uses its bundled `demo_pool/` by default. The installation can be removed
with:

```sh
make uninstall
```

## Usage

Start the interactive exam menu:

```sh
42-examshell
```

Start a specific exam directly:

```sh
42-examshell demo      # 3 questions, fits the bundled demo_pool
42-examshell exam00    # 10 questions — needs a larger pool, see below
42-examshell exam01
42-examshell exam02
42-examshell final
```

The menu also accepts the exam number or exam identifier. Enter `q`, `quit`,
or `exit` to close it.

## Exam modes

| Exam | Questions | Duration | Difficulty | Passing score |
|---|---:|---:|---|---:|
| Demo Exam | 3 | 30 minutes | Introductory | 30/100 |
| Exam 00 | 10 | 4 hours | Introductory | 30/100 |
| Exam 01 | 10 | 4 hours | Intermediate | 30/100 |
| Exam 02 | 10 | 4 hours | Advanced | 30/100 |
| Final Exam | 14 | 8 hours | Full pool | 30/100 |

`demo` is sized to exactly what `demo_pool/` ships and works out of the box.
`exam00` through `final` assume a fuller pool spanning six difficulty levels;
against `demo_pool/` alone they will report that the exercise pool is too
small, which is expected — point `EXAMSHELL_POOL` at a larger pool to use
them.

A failed submission does not remove points; the same question remains active
until it passes or the exam ends. Every exam always begins at Level 0, and
question selection stays within the level defined by the exam plan.

## Bring your own exercise pool

By default ExamShell reads exercises from `demo_pool/` inside the checkout.
To use a different pool, point `EXAMSHELL_POOL` at its directory:

```sh
EXAMSHELL_POOL=~/my-exercise-pool 42-examshell exam00
```

ExamShell scans that directory recursively; any directory containing both
`meta.txt` and `ref.c` is loaded as one exercise (organize them however you
like — by level, by topic, or flat). `meta.txt` is plain `key=value` lines:

```
level=0                 # 0-5, the exam plan's difficulty tier
difficulty=1            # 1-4, rank inside that level
type=program            # program (turns in a main) or function (turns in
                         #   a function, linked against the exercise's own
                         #   harness.c)
files=digit_sum.c        # expected file name(s), or *.c for "any file"
allowed=write             # shown to the student, verbatim
syms=write               # libc symbols the linker may resolve
given=                   # headers provided from a given/ subdirectory
```

Alongside `meta.txt` and `ref.c`, an exercise directory holds `subject.en.txt`
(and optionally `subject.tr.txt`), `args.txt` for program exercises (one test
case per line, in shell-like argv syntax) or `harness.c` for function
exercises, and a `given/` subdirectory for any headers the exam provides.

## Workspace and submission flow

Each session creates a timestamped workspace under `~/42_exam` by default:

```text
~/42_exam/exam00_YYYYMMDD_HHMMSS/
├── rendu/                    # your working Git repository
├── exam/
│   ├── subject.txt           # English subject
│   ├── subject.tr.txt        # Turkish subject
│   ├── examples.txt          # optional examples
│   └── traces/               # grading reports
└── github/<login>/rendu.git  # local exam server
```

Set `EXAMSHELL_HOME` to store sessions elsewhere.

Write the requested files in `rendu/`, then commit and push them:

```sh
cd ~/42_exam/exam00_*/rendu
git add .
git commit -m "solve exercise"
git push
```

Return to ExamShell and run:

```text
grademe
```

Only the commit currently pushed to the exam server is graded. Uncommitted or
unpushed changes are intentionally ignored.

## Exam commands

| Command | Description |
|---|---|
| `grademe` | Grades the latest pushed commit |
| `logs` | Displays the grading history for the current question |
| `history` | Alias for `logs` |
| `finish` | Ends the exam and prints the final result |

## Grading rules

A submission passes only when every check succeeds:

1. The expected files exist in the pushed commit.
2. The submitted source compiles with `-Wall -Wextra -Werror`.
3. The code uses only the functions allowed by the subject.
4. Included system headers match the permitted functions and types.
5. Every test finishes without a crash or timeout.
6. The produced output matches the reference output byte for byte.

Submitted files may be placed at the repository root or in nested
directories, but their names must match the subject exactly. When a subject
provides a header, ExamShell installs its own copy before compiling.

The grader reports each executed case and shows the submission's output when
a case fails. Expected output remains hidden. Every attempt is also saved in
the session's `exam/traces/` directory.

Before grading, ExamShell backs up all `.c` and `.h` files in the working copy.
If grading changes, removes, or truncates one of them, the original file is
restored automatically.

## Project structure

```text
.
├── include/examshell.h       # shared declarations and data structures
├── src/                      # simulator implementation
├── demo_pool/                # three original demo exercises
├── Makefile                  # build and installation targets
└── LICENSE                   # license terms
```

The main modules are separated by responsibility:

- `session.c` selects questions and controls exam progress.
- `repo.c` creates the local server and manages pushed submissions.
- `moulinette.c` compiles, validates, executes, and compares answers.
- `pool.c` finds and parses exercise directories into the in-memory pool.
- `shell.c` handles exam commands.
- `ui.c` renders terminal output.
- `selftest.c` verifies the complete grading pipeline against demo_pool/.

## Adding an exercise

Create a directory anywhere under the pool root (`demo_pool/` in this
checkout, or wherever `EXAMSHELL_POOL` points) and add:

1. `meta.txt` describing the exercise (see above).
2. `subject.en.txt`, and optionally `subject.tr.txt`.
3. `ref.c` for the reference implementation.
4. `args.txt` for program exercises, or `harness.c` for function exercises.
5. A `given/` subdirectory for any headers the exercise provides.

An exercise without `meta.txt` and `ref.c` is not picked up by the scan.

## Self-test

Run the complete test suite against the loaded pool:

```sh
42-examshell --selftest
```

Run only one level:

```sh
42-examshell --selftest 2
```

The self-test submits every reference answer through the same Git and
grading path used by a normal session. It also verifies expected failures
such as missing files, forbidden functions, compiler errors, and wrong
output. Point `EXAMSHELL_POOL` at a larger pool before running it to exercise
more than `demo_pool/`'s three exercises.

## Make targets

| Target | Action |
|---|---|
| `make` | Builds `42-examshell` |
| `make clean` | Removes object files |
| `make fclean` | Removes object files and the executable |
| `make re` | Performs a clean rebuild |
| `make install` | Installs the user launcher |
| `make uninstall` | Removes the user launcher |

## Author

Created and maintained by **kaaltint**.

## License

MIT — see [LICENSE](LICENSE).
