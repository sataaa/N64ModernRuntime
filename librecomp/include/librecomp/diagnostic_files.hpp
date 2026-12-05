#ifndef __LIBRECOMP_DIAGNOSTIC_FILES_HPP__
#define __LIBRECOMP_DIAGNOSTIC_FILES_HPP__

#include <cstdio>

// Files nobody asked for (crash logs, coverage manifests, dumps) go through here. A build with
// RECOMP_NO_DIAGNOSTIC_FILES never creates or reads one: the callers see a file that cannot be opened.
namespace recomp {
#ifdef RECOMP_NO_DIAGNOSTIC_FILES
    constexpr bool diagnostic_files = false;
#else
    constexpr bool diagnostic_files = true;
#endif

    inline FILE* open_diagnostic_file(const char* path, const char* mode) {
        return diagnostic_files ? std::fopen(path, mode) : nullptr;
    }
}

#endif
