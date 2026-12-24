#pragma once
#include <cstddef>
#include <utility>
#include <vector>

namespace sorting_detail
{

    template <typename T, typename Less>
    void mergeRec(std::vector<T> &a, std::vector<T> &tmp, size_t lo, size_t hi, Less &less)
    {
        if (hi - lo < 2)
            return;
        size_t mid = lo + (hi - lo) / 2;
        mergeRec(a, tmp, lo, mid, less);
        mergeRec(a, tmp, mid, hi, less);

        size_t i = lo, j = mid, k = lo;
        while (i < mid && j < hi)
        {
            if (less(a[j], a[i]))
                tmp[k++] = a[j++];
            else
                tmp[k++] = a[i++];
        }
        while (i < mid)
            tmp[k++] = a[i++];
        while (j < hi)
            tmp[k++] = a[j++];
        for (k = lo; k < hi; k++)
            a[k] = tmp[k];
    }

    
    template <typename T, typename Less>
    void insertionRange(std::vector<T> &a, long lo, long hi, Less &less)
    {
        for (long i = lo + 1; i <= hi; i++)
        {
            T key = a[i];
            long j = i - 1;
            while (j >= lo && less(key, a[j]))
            {
                a[j + 1] = a[j];
                j--;
            }
            a[j + 1] = key;
        }
    }

    template <typename T, typename Less>
    void quickRec(std::vector<T> &a, long lo, long hi, Less &less)
    {
        while (hi - lo >= 16)
        {
            // median of three: order a[lo], a[mid], a[hi], then use the middle one as pivot
            long mid = lo + (hi - lo) / 2;
            if (less(a[mid], a[lo]))
                std::swap(a[mid], a[lo]);
            if (less(a[hi], a[lo]))
                std::swap(a[hi], a[lo]);
            if (less(a[hi], a[mid]))
                std::swap(a[hi], a[mid]);
            std::swap(a[mid], a[hi - 1]); // park the pivot next to the end
            T pivot = a[hi - 1];

            long i = lo, j = hi - 1;
            for (;;)
            {
                while (less(a[++i], pivot))
                {
                } // find a big item on the left
                while (less(pivot, a[--j]))
                {
                } // find a small item on the right
                if (i >= j)
                    break;
                std::swap(a[i], a[j]);
            }
            std::swap(a[i], a[hi - 1]); // pivot goes to its final place

            // recurse into the smaller part, loop on the bigger one (keeps recursion shallow)
            if (i - lo < hi - i)
            {
                quickRec(a, lo, i - 1, less);
                lo = i + 1;
            }
            else
            {
                quickRec(a, i + 1, hi, less);
                hi = i - 1;
            }
        }
        insertionRange(a, lo, hi, less); // small pieces are finished by insertion sort
    }

} // namespace sorting_detail

template <typename T, typename Less>
void mergeSort(std::vector<T> &a, Less less)
{
    if (a.size() < 2)
        return;
    std::vector<T> tmp(a.size());
    sorting_detail::mergeRec(a, tmp, 0, a.size(), less);
}

template <typename T, typename Less>
void quickSort(std::vector<T> &a, Less less)
{
    if (a.size() < 2)
        return;
    sorting_detail::quickRec(a, 0, static_cast<long>(a.size()) - 1, less);
}

template <typename T, typename Less>
void insertionSort(std::vector<T> &a, Less less)
{
    if (a.size() < 2)
        return;
    sorting_detail::insertionRange(a, 0, static_cast<long>(a.size()) - 1, less);
}
