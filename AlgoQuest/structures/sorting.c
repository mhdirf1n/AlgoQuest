#define _POSIX_C_SOURCE 199309L
#include "sorting.h"

#include <stddef.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <windows.h>
static double NowMicros(void)
{
    static LARGE_INTEGER freq;
    LARGE_INTEGER t;

    if (freq.QuadPart == 0)
        QueryPerformanceFrequency(&freq);

    QueryPerformanceCounter(&t);
    return (double)t.QuadPart * 1000000.0 / (double)freq.QuadPart;
}
#else
static double NowMicros(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000000.0 + (double)ts.tv_nsec / 1000.0;
}
#endif

typedef struct {
    int value;
    int originalIndex;
} SortItem;

static SortFrame frames[SORT_MAX_FRAMES];
static int frameCount = 0;
static int itemCount = 0;
static int comparisons = 0;
static int writes = 0;
static int captureFrames = 1;
static SortOrder currentOrder = SORT_ASCENDING;

static int ComesBefore(int left, int right)
{
    return currentOrder == SORT_ASCENDING ? left < right : left > right;
}

static void SaveFrame(const SortItem a[], int activeA, int activeB)
{
    if (!captureFrames)
        return;

    /* When the buffer is full keep overwriting the last slot so the final
       (sorted) state is never lost. */
    SortFrame *frame = frameCount >= SORT_MAX_FRAMES
                           ? &frames[SORT_MAX_FRAMES - 1]
                           : &frames[frameCount++];
    frame->itemCount = itemCount;
    frame->activeA = activeA;
    frame->activeB = activeB;
    frame->comparisons = comparisons;
    frame->writes = writes;

    for (int i = 0; i < itemCount; i++) {
        frame->values[i] = a[i].value;
        frame->originalIndex[i] = a[i].originalIndex;
    }
}

static void Swap(SortItem a[], int i, int j)
{
    if (i == j)
        return;

    SortItem temp = a[i];
    a[i] = a[j];
    a[j] = temp;

    writes += 2;
    SaveFrame(a, i, j);
}

static void BubbleSort(SortItem a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        int changed = 0;
        for (int j = 0; j < n - i - 1; j++) {
            comparisons++;
            if (ComesBefore(a[j + 1].value, a[j].value)) {
                Swap(a, j, j + 1);
                changed = 1;
            }
        }
        if (!changed)
            break;
    }
}

static void SelectionSort(SortItem a[], int n)
{
    for (int i = 0; i < n - 1; i++) {
        int selected = i;
        for (int j = i + 1; j < n; j++) {
            comparisons++;
            if (ComesBefore(a[j].value, a[selected].value))
                selected = j;
        }
        Swap(a, i, selected);
    }
}

static void InsertionSort(SortItem a[], int n)
{
    for (int i = 1; i < n; i++) {
        SortItem key = a[i];
        int j = i - 1;
        while (j >= 0) {
            comparisons++;
            if (!ComesBefore(key.value, a[j].value))
                break;
            a[j + 1] = a[j];
            writes++;
            SaveFrame(a, j, j + 1);
            j--;
        }
        a[j + 1] = key;
        writes++;
        SaveFrame(a, j + 1, i);
    }
}

static void Merge(SortItem a[], int left, int mid, int right)
{
    SortItem temp[SORT_MAX_ITEMS];
    int i = left;
    int j = mid + 1;
    int k = 0;

    while (i <= mid && j <= right) {
        comparisons++;
        if (!ComesBefore(a[j].value, a[i].value))
            temp[k++] = a[i++];
        else
            temp[k++] = a[j++];
    }
    while (i <= mid)
        temp[k++] = a[i++];
    while (j <= right)
        temp[k++] = a[j++];

    for (i = 0; i < k; i++) {
        a[left + i] = temp[i];
        writes++;
        SaveFrame(a, left + i, right);
    }
}

static void MergeSort(SortItem a[], int left, int right)
{
    if (left >= right)
        return;
    int mid = left + (right - left) / 2;
    MergeSort(a, left, mid);
    MergeSort(a, mid + 1, right);
    Merge(a, left, mid, right);
}

static int Partition(SortItem a[], int low, int high)
{
    int pivot = a[high].value;
    int i = low - 1;
    for (int j = low; j < high; j++) {
        comparisons++;
        if (ComesBefore(a[j].value, pivot)) {
            i++;
            Swap(a, i, j);
        }
    }
    Swap(a, i + 1, high);
    return i + 1;
}

static void QuickSort(SortItem a[], int low, int high)
{
    if (low >= high)
        return;
    int pivot = Partition(a, low, high);
    QuickSort(a, low, pivot - 1);
    QuickSort(a, pivot + 1, high);
}

static void RunAlgorithm(SortAlgorithm algorithm, SortItem a[], int count)
{
    switch (algorithm) {
        case SORT_BUBBLE: BubbleSort(a, count); break;
        case SORT_SELECTION: SelectionSort(a, count); break;
        case SORT_INSERTION: InsertionSort(a, count); break;
        case SORT_MERGE: MergeSort(a, 0, count - 1); break;
        case SORT_QUICK: QuickSort(a, 0, count - 1); break;
        default: break;
    }
}

static int IsSorted(const SortItem a[], int count)
{
    for (int i = 1; i < count; i++) {
        if (ComesBefore(a[i].value, a[i - 1].value))
            return 0;
    }
    return 1;
}

static int IsStableForInput(const SortItem a[], int count)
{
    for (int i = 1; i < count; i++) {
        if (a[i].value == a[i - 1].value &&
            a[i].originalIndex < a[i - 1].originalIndex)
            return 0;
    }
    return 1;
}

void SortGenerate(SortAlgorithm algorithm,
                  const int values[], int count, SortOrder order)
{
    SortItem a[SORT_MAX_ITEMS];

    if (values == NULL || count < 1 || count > SORT_MAX_ITEMS)
        return;
    if (order != SORT_ASCENDING && order != SORT_DESCENDING)
        order = SORT_ASCENDING;

    itemCount = count;
    currentOrder = order;
    frameCount = 0;
    comparisons = 0;
    writes = 0;
    captureFrames = 1;

    for (int i = 0; i < count; i++) {
        a[i].value = values[i];
        a[i].originalIndex = i;
    }

    SaveFrame(a, -1, -1);
    RunAlgorithm(algorithm, a, count);
    SaveFrame(a, -1, -1);
}

void SortBenchmarkAll(const int values[], int count, SortOrder order,
                      SortBenchmarkResult results[SORT_ALGORITHM_COUNT])
{
    if (values == NULL || results == NULL || count < 1 || count > SORT_MAX_ITEMS)
        return;
    if (order != SORT_ASCENDING && order != SORT_DESCENDING)
        order = SORT_ASCENDING;

    currentOrder = order;
    itemCount = count;
    captureFrames = 0;

    for (int algorithm = 0; algorithm < SORT_ALGORITHM_COUNT; algorithm++) {
        long long comparisonTotal = 0;
        long long writeTotal = 0;
        double start = NowMicros();
        SortItem last[SORT_MAX_ITEMS];

        for (int run = 0; run < SORT_BENCHMARK_RUNS; run++) {
            SortItem a[SORT_MAX_ITEMS];
            comparisons = 0;
            writes = 0;

            for (int i = 0; i < count; i++) {
                a[i].value = values[i];
                a[i].originalIndex = i;
            }

            RunAlgorithm((SortAlgorithm)algorithm, a, count);
            comparisonTotal += comparisons;
            writeTotal += writes;
            if (run == SORT_BENCHMARK_RUNS - 1)
                memcpy(last, a, sizeof(SortItem) * (size_t)count);
        }

        double end = NowMicros();
        results[algorithm].algorithm = (SortAlgorithm)algorithm;
        results[algorithm].comparisons = (double)comparisonTotal / SORT_BENCHMARK_RUNS;
        results[algorithm].writes = (double)writeTotal / SORT_BENCHMARK_RUNS;
        results[algorithm].timeMicroseconds = (end - start) / SORT_BENCHMARK_RUNS;
        results[algorithm].stable = IsStableForInput(last, count);
        results[algorithm].sortedCorrectly = IsSorted(last, count);
    }

    captureFrames = 1;
    comparisons = 0;
    writes = 0;
}

const SortFrame *SortGetFrames(void)
{
    return frames;
}

int SortGetFrameCount(void)
{
    return frameCount;
}
