# AlgoQuest — Phase 3.2 Update

## Included features

- Custom array input: 2 to 30 positive integers, each from 1 to 999.
- Input accepts comma-separated or whitespace-separated values.
- Random array generation remains available.
- Ascending and descending sorting modes are supported by all five algorithms.
- Stability analysis distinguishes an algorithm's theoretical stability from the result of the current run.
- Each value carries its original position through the sorting process. The visualizer shows this position as a small `#` label.
- Live comparison/write counters, playback, step controls, reset, speed control, and frame scrubbing are retained.

## Files changed

- `structures/sorting.h`
- `structures/sorting.c`
- `graphics/sorting_visualizer.c`

`graphics/sorting_visualizer.h` and `main.c` did not need changes.

## How to use

1. Build and run AlgoQuest.
2. Open Sorting Visualizer.
3. Type values such as `45, 12, 89, 23, 5, 12` into the custom array field.
4. Click **APPLY ARRAY**.
5. Choose **ASCENDING** or **DESCENDING**.
6. Choose a sorting algorithm and press **PLAY**.
7. Read the stability section:
   - **Algorithm** reports the standard stability property of the algorithm.
   - **This run** checks whether equal-valued elements retained their original relative order in this particular input.

## Validation limits

- Array length: 2–30 values.
- Each value: 1–999.
- Values must be positive integers.
