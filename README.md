# mini-redis

A small, from-scratch implementation of a Redis-like in-memory key/value
server written in modern **C++17**. It speaks a subset of the real
[Redis serialization protocol (RESP)](https://redis.io/docs/latest/develop/reference/protocol-spec/)
over plain TCP, so you can poke at it with `redis-cli`, `nc`, or any RESP
client.

This is a learning project: the goal is to understand how a network
key/value store is built end-to-end — sockets, protocol parsing, command
dispatch, and response encoding — without leaning on a framework.

> ⚠️ **Status: work in progress.** The server builds and runs, and the core
> SET / GET / DEL path works manually. The integration test suite does
> **not** pass yet — see [Testing](#testing) for details.

---

## Features

- TCP server accepting RESP-encoded commands.
- In-memory string store backed by `std::unordered_map`.
- Supported commands: `SET`, `GET`, `DEL`.
- RESP response encoding: simple strings (`+OK`), errors (`-ERR ...`),
  bulk strings (`$<len>\r\n...`), and arrays.
- Configurable listen port (CLI argument).
- CMake-based build with warnings-as-errors and a GoogleTest suite wired in
  via `FetchContent`.

---

## Protocol

Commands are sent as RESP arrays of bulk strings, exactly like real Redis.
For example:

```
SET greeting "hello world"
  ->  *3\r\n$3\r\nSET\r\n$8\r\ngreeting\r\n$11\r\nhello world\r\n

GET mykey
  ->  *2\r\n$3\r\nGET\r\n$5\r\nmykey\r\n
```

Replies:

| Command            | Reply                                            |
| ------------------ | ------------------------------------------------ |
| `SET key val`      | `+OK\r\n`                                        |
| `GET key` (hit)    | `$<len>\r\n<value>\r\n`                           |
| `GET key` (miss)   | `-ERR invalid key '...'\r\n`                      |
| `DEL key`          | `+OK\r\n`                                         |

> Note: the miss/`DEL` reply shapes differ from real Redis (which returns
> `$-1\r\n` for a missing key and `:<n>\r\n` for `DEL`). Aligning these is
> part of the outstanding test work.

---

## Architecture

The source is split into small, single-responsibility translation units. All
of them (except `main.cpp`) are compiled into a static library,
`mini-redis-lib`, which is linked by both the server executable and the test
binary — so tests can exercise the real code directly instead of duplicating
it.

```
src/
├── main.cpp              Entry point: parse port arg, start the server.
├── server.{hpp,cpp}      TCP socket setup, accept loop, per-connection I/O.
├── command_parser.{hpp,cpp}
│                         Parses raw RESP bytes into a vector<string> of args.
├── command.{hpp,cpp}     Command model + maps "SET"/"GET"/"DEL" to an enum.
├── command_executor.{hpp,cpp}
│                         Runs a parsed Command against the Store.
├── response_builder.{hpp,cpp}
│                         Encodes results back into RESP wire format.
└── store.{hpp,cpp}       In-memory key/value storage (unordered_map).
```

### Request lifecycle

```
TCP bytes
   │
   ▼
CommandParser      →  ["SET", "greeting", "hello world"]
   │
   ▼
Command            →  { type: SET, key: "greeting", val: "hello world" }
   │
   ▼
execute_command()  →  mutates / reads the Store
   │
   ▼
ResponseBuilder    →  "+OK\r\n"
   │
   ▼
write() back to client
```

The `Store` is created once in `Server::run()` and shared across all
connections, so data persists for the lifetime of the process.

---

## Building & Running

### Requirements

- A C++17 compiler (GCC or Clang).
- CMake ≥ 3.16.
- Git (GoogleTest is pulled in via `FetchContent` for the test build).

### The `run` helper

A `run.sh` wrapper drives the common workflows — you only change the first
argument:

```bash
./run.sh run      # configure, build, and start the server
./run.sh test     # configure, build, and run the test suite
./run.sh clean    # delete the build dir and rebuild from scratch
```

Optional environment overrides:

| Variable     | Default   | Meaning                         |
| ------------ | --------- | ------------------------------- |
| `BUILD_TYPE` | `Debug`   | CMake build type                |
| `JOBS`       | `nproc`   | Parallel build jobs             |

### Manual CMake

If you prefer to drive CMake yourself:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
./build/src/mini-redis            # listens on the default port (6380)
./build/src/mini-redis 6399       # custom port via argv[1]
```

---

## Trying it out

Start the server, then talk to it from another terminal. With `redis-cli`:

```bash
redis-cli -p 6380 SET greeting "hello world"
redis-cli -p 6380 GET greeting
```

Or send raw RESP bytes with `nc`:

```bash
printf '*3\r\n$3\r\nSET\r\n$3\r\nfoo\r\n$3\r\nbar\r\n' | nc -q1 127.0.0.1 6380
printf '*2\r\n$3\r\nGET\r\n$3\r\nfoo\r\n'              | nc -q1 127.0.0.1 6380
```

---

## Testing

Tests live in `tests/` and use **GoogleTest**. They are *integration* tests:
each one spawns the real `mini-redis` binary, connects over TCP, and sends
RESP commands, asserting on the raw replies. There is also a direct unit test
for `CommandParser`.

Run them with:

```bash
./run.sh test
```

### Current state — not green yet

The suite does **not** fully pass right now. Known gaps being worked on:

- Reply shapes for a **missing GET** (`$-1\r\n`) and **DEL** (`:<count>\r\n`)
  don't yet match what the tests expect; the server currently returns
  `-ERR ...` / `+OK` instead.
- Edge cases in the RESP parser (partial reads, malformed input) still need
  hardening.

These are intentional and will be picked up later. The build itself is
expected to succeed; it's the assertions that still need the server behaviour
to catch up.

---

## Roadmap

- [ ] Make the integration test suite pass.
- [ ] Match real Redis reply semantics for `GET` miss and `DEL`.
- [ ] Handle multiple/pipelined commands per connection.
- [ ] Robust parsing for partial reads and malformed frames.
- [ ] More commands (`EXISTS`, `INCR`, `EXPIRE`, ...).
- [ ] Concurrency (handle clients beyond one-at-a-time).

---

## License

Personal learning project — no license specified yet.
