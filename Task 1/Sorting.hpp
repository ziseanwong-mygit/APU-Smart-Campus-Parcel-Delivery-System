// Sorting.hpp
// Purpose: a generic, hand-written, STABLE merge sort (no <algorithm>).
//
// Why merge sort here:
//  - guaranteed O(n log n) for every input; quick sort can degrade to O(n^2) on already-sorted data;
//  - stable: items that compare equal keep their original order, which matters when a listing is
//    sorted by one key and then by another, and keeps results predictable;
//  - insertion sort (O(n^2)) would be too slow for thousands of parcels.
// The price is O(n) extra memory for one temporary buffer.
//
// Where it is used: sorted listings of parcels (by arrival, ID, name, company, status), and rebuilding
// the queues in the right order when data is loaded from a file.
//
// The comparator lessThan(a, b) must return true when a belongs strictly BEFORE b.
// T must be default-constructible and copyable (the temporary buffer is new T[n]).
#pragma once

namespace task1 {

// Merges the two sorted halves arr[lo..mid) and arr[mid..hi) into one sorted run, using tmp as scratch
// space. STABILITY: when two items are equal the one from the LEFT half is taken first, because the
// right item is taken only if it is strictly less.   O(hi - lo)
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

// Sorts arr[lo..hi) by splitting it in half, sorting each half recursively, then merging.
// The recursion is log2(n) levels deep and every level does O(n) merging work: O(n log n).
template <typename T>
void mergeSortRange(T* arr, T* tmp, int lo, int hi, bool (*lessThan)(const T& a, const T& b)) {
    if (hi - lo <= 1) {
        return;   // zero or one item is already sorted
    }
    const int mid = lo + (hi - lo) / 2;
    mergeSortRange(arr, tmp, lo, mid, lessThan);
    mergeSortRange(arr, tmp, mid, hi, lessThan);
    mergeRanges(arr, tmp, lo, mid, hi, lessThan);
}

// Sorts arr[0..n) in place, stably. Does nothing for arr == nullptr or n <= 1.
// O(n log n) time, O(n) extra space (one buffer, allocated once).
template <typename T>
void mergeSort(T* arr, int n, bool (*lessThan)(const T& a, const T& b)) {
    if (arr == nullptr || n <= 1) {
        return;
    }
    T* tmp = new T[n];
    mergeSortRange(arr, tmp, 0, n, lessThan);
    delete[] tmp;
}

// True when arr[0..n) is in order, i.e. no item belongs strictly before its predecessor.   O(n)
template <typename T>
bool isSorted(const T* arr, int n, bool (*lessThan)(const T& a, const T& b)) {
    for (int i = 1; i < n; ++i) {
        if (lessThan(arr[i], arr[i - 1])) {
            return false;
        }
    }
    return true;
}

}  // namespace task1
