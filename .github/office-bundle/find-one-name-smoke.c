/* For each file of some folders: FindFirstFile() of its exact name has to give the same as the listing of the folder, and in another
 * case the one on disk. Then how long a check takes: Word makes 1,483 of them, one for each font of the cloud, when it opens. */
#include <windows.h>
#include <stdio.h>
#include <stddef.h>
static int n, bad, other;
static void dir(const WCHAR *d, int depth)
{
    WCHAR p[1000], q[1000]; WIN32_FIND_DATAW a, b, c; HANDLE h, e; int l;
    swprintf(p, 1000, L"%ls\\*", d); h = FindFirstFileExW(p, FindExInfoStandard, &a, 0, NULL, 0); if (h == INVALID_HANDLE_VALUE) return;
    do { if (!wcscmp(a.cFileName, L".") || !wcscmp(a.cFileName, L"..")) continue;
        swprintf(q, 1000, L"%ls\\%ls", d, a.cFileName);
        for (l = 0; l < 2; l++) { memset(&b, 0x55, sizeof(b)); e = FindFirstFileExW(q, l ? FindExInfoBasic : FindExInfoStandard, &b, 0, NULL, 0); n++;
            if (e == INVALID_HANDLE_VALUE) { bad++; printf("not found: %ls (%lu)\n", q, GetLastError()); continue; }
            if (l) a.cAlternateFileName[0] = 0;
            a.ftLastAccessTime = b.ftLastAccessTime;
            if (memcmp(&a, &b, offsetof(WIN32_FIND_DATAW, cFileName)) || wcscmp(a.cFileName, b.cFileName) || wcscmp(a.cAlternateFileName, b.cAlternateFileName)) { if (bad++ < 20) printf("different: %ls [%ls] [%ls] attr %lx %lx size %lu %lu\n", q, a.cAlternateFileName, b.cAlternateFileName, a.dwFileAttributes, b.dwFileAttributes, a.nFileSizeLow, b.nFileSizeLow); }
            SetLastError(0); if (FindNextFileW(e, &c) || GetLastError() != ERROR_NO_MORE_FILES) { bad++; printf("more than one: %ls %lu\n", q, GetLastError()); }
            if (!FindClose(e)) { bad++; printf("close\n"); } }
        /* another case: the one on the disk has to come back */
        for (WCHAR *x = q + wcslen(d) + 1; *x; x++) *x = iswupper(*x) ? towlower(*x) : towupper(*x);
        e = FindFirstFileW(q, &b); if (e == INVALID_HANDLE_VALUE || wcscmp(a.cFileName, b.cFileName)) { bad++; printf("other case: %ls\n", q); } else { other++; FindClose(e); }
        if (a.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY && depth && !(a.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) { swprintf(q, 1000, L"%ls\\%ls", d, a.cFileName); dir(q, depth - 1); }
    } while (FindNextFileW(h, &a)); FindClose(h);
}
int wmain(int argc, WCHAR **argv)
{
    WIN32_FIND_DATAW d; int i;
    for (i = 1; i < argc; i++) dir(argv[i], 2);
    printf("%d exact names, %d in the other case, %d problems\n", n, other, bad);
    { LARGE_INTEGER f, t0, t1; double ms; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t0); for (i = 0; i < 1000; i++) FindClose(FindFirstFileW(L"C:\\windows\\system32\\kernel32.dll", &d)); QueryPerformanceCounter(&t1);
      ms = (t1.QuadPart - t0.QuadPart) * 1000.0 / f.QuadPart / 1000; printf("  %.3f ms for each\n", ms); }
    printf("RESULT %s\n", n > 1000 && !bad ? "the same answers" : "DIFFERENT"); fflush(stdout); return 0;
}
