#ifndef SORTING_H
#define SORTING_H

#define SORT_MAX_ITEMS 30
#define SORT_MAX_FRAMES 4000
#define SORT_BENCHMARK_RUNS 2000
#define SORT_ALGORITHM_COUNT 5

typedef enum {
    SORT_BUBBLE,
    SORT_SELECTION,
    SORT_INSERTION,
    SORT_MERGE,
    SORT_QUICK
} SortAlgorithm;

typedef enum {
    SORT_ASCENDING,
    SORT_DESCENDING
} SortOrder;

typedef struct {
    int values[SORT_MAX_ITEMS];
    int originalIndex[SORT_MAX_ITEMS];
    int itemCount;
    int activeA;
    int activeB;
    int comparisons;
    int writes;
} SortFrame;

typedef struct {
    SortAlgorithm algorithm;
    double comparisons;
    double writes;
    double timeMicroseconds;
    int stable;
    int sortedCorrectly;
} SortBenchmarkResult;

void SortGenerate(SortAlgorithm algorithm, const int values[], int count, SortOrder order);
const SortFrame *SortGetFrames(void);
int SortGetFrameCount(void);
void SortBenchmarkAll(const int values[], int count, SortOrder order,
                      SortBenchmarkResult results[SORT_ALGORITHM_COUNT]);

#endif
