# IOS Project 2 — Ferry Process Synchronization

C implementation of the **Ferry (Přívoz)** process synchronization problem, written as Project 2 for the Operating Systems (IOS) course at FIT VUT (Faculty of Information Technology, Brno University of Technology).

The program simulates a ferry transporting trucks (`N`) and passenger cars (`O`) across two ports (`0` and `1`) using `fork()`, anonymous shared memory (`mmap`), and POSIX named semaphores.

## How It Works

- **Processes**
  - **Ferry (`P`)**: Starts at port `0` and shuttles back and forth between ports `0` and `1` until every truck and car has been transported to the opposite port.
  - **Trucks (`N 1`..`N N`)**: Each truck travels to a randomly chosen starting port (`0` or `1`), boards when signaled, crosses to the opposite port, and disembarks. Each truck occupies **3 units** of ferry capacity.
  - **Cars (`O 1`..`O O`)**: Follow the same lifecycle as trucks, occupying **1 unit** of ferry capacity.
- **IPC & Synchronization**
  - Shared counters (global action sequence number, remaining vehicles, onboard counts, and waiting counts per port) live in an anonymous shared mapping (`mmap` with `MAP_SHARED | MAP_ANONYMOUS`).
  - Eight POSIX named semaphores (`sem_open`) coordinate access and handshakes:
    - `/mutex`: serializes updates to shared state and unbuffered writes to `proj2.out`.
    - `/loadingN0`, `/loadingN1`, `/loadingO0`, `/loadingO1`: signal waiting trucks/cars at port `0` or `1` to board.
    - `/loaded`: signals the ferry that a vehicle has finished boarding.
    - `/unloading`, `/unloaded`: synchronize disembarking on arrival at the destination port.
- **Boarding Policy**
  - Upon arriving at a port, the ferry unloads all vehicles currently onboard, then loads waiting vehicles up to capacity `K` (alternating between a waiting truck if at least 3 units remain and a waiting car if at least 1 unit remains). It departs once no waiting vehicle can fit.

## Prerequisites & Build

Requires a Linux/POSIX environment with `gcc` and `make`.

```bash
make
```

This builds the `./proj2` executable. To remove the binary and generated `proj2.out`:

```bash
make clean
```

## Usage

```bash
./proj2 N O K TA TP
```

| Argument | Description | Valid Range |
| --- | --- | --- |
| `N` | Number of trucks | `0` – `9999` |
| `O` | Number of cars | `0` – `9999` |
| `K` | Ferry capacity (in car units; truck = 3, car = 1) | `3` – `100` |
| `TA` | Max travel time for vehicles to reach their starting port (µs) | `0` – `10000` |
| `TP` | Max ferry crossing time (µs) | `0` – `10000` |

- Exit code is `0` on success, `1` on invalid arguments or system call error (diagnostics printed to `stderr`).
- The simulation writes an unbuffered event log to `proj2.out` in the current working directory.

### Example

```bash
./proj2 2 3 5 100 100
cat proj2.out
```

Sample output excerpt from `proj2.out`:

```text
1: P: started
2: N 1: started
3: N 2: started
4: P: arrived to 0
...
15: P: arrived to 0
16: N 1: boarding
17: O 2: boarding
18: P: leaving 0
...
32: O 3: leaving in 1
33: P: leaving 1
34: P: finish
```

## Verification

No automated test suite is included in the repository. Basic verification can be run manually across edge cases (e.g. zero trucks/cars, minimum capacity `K = 3`, and invalid arguments):

```bash
./proj2 0 0 3 0 0
./proj2 2 3 5 100 100
./proj2 5 10 4 200 150
```

## Design Notes & Limitations

- **Single-instance semaphore names**: Named semaphores use fixed global paths (`/mutex`, `/loadingN0`, etc.), so running multiple instances concurrently on the same machine will collide.
- **Fixed output path**: Output is always written to `proj2.out` in the current working directory, overwriting any existing file.
- **RNG seeding**: `srand(time(NULL))` is called once in `main()` before `fork()`, so child processes inherit the parent's RNG state; in the truck loop, an inner `portN` declaration shadows an outer `portN` variable (producing a `-Wunused-but-set-variable` warning).
- **Process cleanup**: `main()` calls `wait(NULL)` for the `N + O` vehicle processes while the ferry process exits and runs `cleanup()` once all vehicles have disembarked.

## References

- IEEE Std 1003.1 (POSIX.1) — `sem_open`, `sem_wait`, `sem_post`, `mmap`, `fork`
