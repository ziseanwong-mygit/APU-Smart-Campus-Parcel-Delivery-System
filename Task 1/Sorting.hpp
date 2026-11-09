// Sorting.hpp
// Hand-written, STABLE merge sort (no <algorithm>). Used for sorted parcel listings and for rebuilding the queues.
// Why merge sort: guaranteed O(n log n) (quick sort can degrade to O(n^2)) and stable (equal items keep their
// order), at the cost of one O(n) temporary buffer. lessThan(a, b) must be true when a belongs strictly BEFORE b.
#pragma once

namespace task1 {

// Merges arr[lo..mid) and arr[mid..hi). Stable: on a tie the LEFT item is taken first.   O(hi - lo)
template <typename T>
void mergeRanges(T* arr, T* tmp, int lo, int mid, int hi, bool (*lessThan)(const T& a, const T& b)) {
    int left = lo;
    int right = mid;
    int out = lo;
    while (left < mid && right < hi) {
        if (lessThan(arr[right], arr[left])) {
            tmp[out++] = arr[right++];
        } else {
            tmp[out++] = arr[left++];
        }
    }
    while (left < mid) {
        tmp[out++] = arr[left++];
    }
    while (right < hi) {
        tmp[out++] = arr[right++];
    }
    for (int i = lo; i < hi; ++i) {
        arr[i] = tmp[i];
    }
}

// Splits in half, sorts each half recursively, then merges: log2(n) levels x O(n) work = O(n log n).
template <typename T>
void mergeSortRange(T* arr, T* tmp, int lo, int hi, bool (*lessThan)(const T& a, const T& b)) {
    if (hi - lo <= 1) {
        return;
    }
    const int mid = lo + (hi - lo) / 2;
    mergeSortRange(arr, tmp, lo, mid, lessThan);
    mergeSortRange(arr, tmp, mid, hi, lessThan);
    mergeRanges(arr, tmp, lo, mid, hi, lessThan);
}

// Sorts arr[0..n) in place, stably.   O(n log n) time, O(n) extra space
template <typename T>
void mergeSort(T* arr, int n, bool (*lessThan)(const T& a, const T& b)) {
    if (arr == nullptr || n <= 1) {
        return;
    }
    T* tmp = new T[n];
    mergeSortRange(arr, tmp, 0, n, lessThan);
    delete[] tmp;
}

}  // namespace task1
