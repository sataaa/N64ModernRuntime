#include "files.hpp"

#include <cstdio>

constexpr std::u8string_view backup_suffix = u8".bak";
constexpr std::u8string_view temp_suffix = u8".temp";

std::ifstream recomp::open_input_backup_file(const std::filesystem::path& filepath, std::ios_base::openmode mode) {
    std::filesystem::path backup_path{filepath};
    backup_path += backup_suffix;
    return std::ifstream{backup_path, mode};
}

std::ifstream recomp::open_input_file_with_backup(const std::filesystem::path& filepath, std::ios_base::openmode mode) {
    std::ifstream ret{filepath, mode};

    // Check if the file failed to open and open the corresponding backup file instead if so.
    if (!ret.good()) {
        return open_input_backup_file(filepath, mode);
    }

    return ret;
}

std::ofstream recomp::open_output_file_with_backup(const std::filesystem::path& filepath, std::ios_base::openmode mode) {
    std::filesystem::path temp_path{filepath};
    temp_path += temp_suffix;
    std::ofstream temp_file_out{ temp_path, mode };

    return temp_file_out;
}

// PSR: copies `from` over `to` by rewriting `to` in place (truncate + write).
// std::filesystem::copy_file can refuse to replace a file the process may
// still write to, e.g. on Android a file in the app's own folder that adb
// created: the save stayed in the .temp and every save "failed" (2026-11-22).
static bool overwrite_in_place(const std::filesystem::path& from, const std::filesystem::path& to) {
    std::ifstream in{from, std::ios_base::binary};
    if (!in.good()) {
        return false;
    }
    std::ofstream out{to, std::ios_base::binary | std::ios_base::trunc};
    if (!out.good()) {
        return false;
    }
    out << in.rdbuf();
    out.flush();
    return out.good();
}

bool recomp::finalize_output_file_with_backup(const std::filesystem::path& filepath) {
    std::filesystem::path backup_path{filepath};
    backup_path += backup_suffix;

    std::filesystem::path temp_path{filepath};
    temp_path += temp_suffix;

    std::error_code ec;
    if (std::filesystem::exists(filepath, ec)) {
        // The .bak is only a safety copy: failing to make it must not stop the save.
        std::filesystem::copy_file(filepath, backup_path, std::filesystem::copy_options::overwrite_existing, ec);
        if (ec && !overwrite_in_place(filepath, backup_path)) {
            std::fprintf(stderr, "[save] couldn't update the backup %s: %s\n", backup_path.string().c_str(), ec.message().c_str());
        }
    }
    ec.clear();
    std::filesystem::copy_file(temp_path, filepath, std::filesystem::copy_options::overwrite_existing, ec);
    if (ec) {
        std::fprintf(stderr, "[save] copy_file to %s failed (%s); writing it in place\n", filepath.string().c_str(), ec.message().c_str());
        if (!overwrite_in_place(temp_path, filepath)) {
            std::fprintf(stderr, "[save] writing %s in place failed too\n", filepath.string().c_str());
            return false;
        }
    }
    std::filesystem::remove(temp_path, ec);
    return true;
}
