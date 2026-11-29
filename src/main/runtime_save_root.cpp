#include "runtime_save_root.hpp"

#include <cstdio>
#ifdef _WIN32
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace {
bool refuse(const char* step, unsigned long error) {
    std::fprintf(stderr, "save publication refused step=%s error=%lu\n", step, error);
    std::fflush(stderr);
    return false;
}
}

bool tooie::promote_save_file(const std::filesystem::path& save, std::uintmax_t expected_size) noexcept {
    try {
        auto temporary = save;
        temporary += u8".temp";
        auto backup = save;
        backup += u8".bak";
        auto backup_staging = save;
        backup_staging += u8".bak.temp";
#ifdef _WIN32
        // 1. The closed temporary must be complete; flush its cached data through the OS.
        const HANDLE temporary_file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (temporary_file == INVALID_HANDLE_VALUE) return refuse("open-temporary", GetLastError());

        LARGE_INTEGER temporary_size{};
        if (!GetFileSizeEx(temporary_file, &temporary_size)) {
            const DWORD size_error = GetLastError(); // Captured before the cleanup close can replace it.
            CloseHandle(temporary_file);
            return refuse("temporary-size", size_error);
        }
        if (static_cast<std::uintmax_t>(temporary_size.QuadPart) != expected_size) {
            CloseHandle(temporary_file);
            return refuse("temporary-size", ERROR_BAD_LENGTH);
        }

        // The handle is closed exactly once, even after a failed flush; a flush failure is
        // reported ahead of a close failure.
        const bool flushed = FlushFileBuffers(temporary_file) != 0;
        const DWORD flush_error = flushed ? ERROR_SUCCESS : GetLastError();
        const bool closed = CloseHandle(temporary_file) != 0;
        const DWORD close_error = closed ? ERROR_SUCCESS : GetLastError();
        if (!flushed) return refuse("flush-temporary", flush_error);
        if (!closed) return refuse("close-temporary", close_error);

        // 2. Backup custody: only an expected-size main replaces the backup, by its own rename.
        //    An absent main creates no backup; any other main keeps the existing backup. A refusal
        //    here returns before promotion, so main, backup and the new temporary remain.
        bool main_is_expected_image = false;
        WIN32_FILE_ATTRIBUTE_DATA main_attributes{};
        if (!GetFileAttributesExW(save.c_str(), GetFileExInfoStandard, &main_attributes)) {
            const DWORD inspect_error = GetLastError();
            const bool main_absent = inspect_error == ERROR_FILE_NOT_FOUND || inspect_error == ERROR_PATH_NOT_FOUND;
            if (!main_absent) return refuse("inspect-main", inspect_error);
        } else {
            const bool main_is_directory = (main_attributes.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            const std::uintmax_t main_size =
                (static_cast<std::uintmax_t>(main_attributes.nFileSizeHigh) << 32) | main_attributes.nFileSizeLow;
            main_is_expected_image = !main_is_directory && main_size == expected_size;
            if (!main_is_expected_image)
                std::fputs("save backup kept: current main is not an expected-size image\n", stderr);
        }
        if (main_is_expected_image) {
            if (!CopyFileW(save.c_str(), backup_staging.c_str(), FALSE)) return refuse("copy-backup", GetLastError());
            if (!MoveFileExW(backup_staging.c_str(), backup.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
                return refuse("replace-backup", GetLastError());
        }

        // 3. One replace-rename; no MOVEFILE_COPY_ALLOWED, so never a copy into main.
        if (!MoveFileExW(temporary.c_str(), save.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return refuse("promote", GetLastError());
        return true;
#else
        // 1. The closed temporary must be complete; flush its cached data through the OS.
        const int temporary_file = ::open(temporary.c_str(), O_WRONLY | O_CLOEXEC);
        if (temporary_file < 0) return refuse("open-temporary", static_cast<unsigned long>(errno));

        struct stat temporary_info{};
        if (::fstat(temporary_file, &temporary_info) != 0) {
            const int size_error = errno; // Captured before the cleanup close can replace it.
            ::close(temporary_file);
            return refuse("temporary-size", static_cast<unsigned long>(size_error));
        }
        if (static_cast<std::uintmax_t>(temporary_info.st_size) != expected_size) {
            ::close(temporary_file);
            return refuse("temporary-size", static_cast<unsigned long>(EINVAL));
        }

        // The descriptor is closed exactly once, even after a failed fsync; a flush failure is
        // reported ahead of a close failure.
        const bool flushed = ::fsync(temporary_file) == 0;
        const int flush_error = flushed ? 0 : errno;
        const bool closed = ::close(temporary_file) == 0;
        const int close_error = closed ? 0 : errno;
        if (!flushed) return refuse("flush-temporary", static_cast<unsigned long>(flush_error));
        if (!closed) return refuse("close-temporary", static_cast<unsigned long>(close_error));

        // 2. Backup custody: only an expected-size main replaces the backup, by its own rename.
        //    An absent main creates no backup; any other main keeps the existing backup. A refusal
        //    here returns before promotion, so main, backup and the new temporary remain.
        bool main_is_expected_image = false;
        std::error_code status_error;
        const auto main_status = std::filesystem::status(save, status_error);
        // The file type alone decides absence; the status error is consulted only for a main that
        // is not reported as not found.
        if (main_status.type() != std::filesystem::file_type::not_found) {
            if (status_error) return refuse("inspect-main", static_cast<unsigned long>(status_error.value()));
            const bool main_is_regular = std::filesystem::is_regular_file(main_status);
            std::error_code size_error;
            const std::uintmax_t main_size = main_is_regular ? std::filesystem::file_size(save, size_error) : 0;
            if (size_error) return refuse("inspect-main-size", static_cast<unsigned long>(size_error.value()));
            main_is_expected_image = main_is_regular && main_size == expected_size;
            if (!main_is_expected_image)
                std::fputs("save backup kept: current main is not an expected-size image\n", stderr);
        }
        if (main_is_expected_image) {
            std::error_code copy_error;
            std::filesystem::copy_file(save, backup_staging, std::filesystem::copy_options::overwrite_existing, copy_error);
            if (copy_error) return refuse("copy-backup", static_cast<unsigned long>(copy_error.value()));
            if (::rename(backup_staging.c_str(), backup.c_str()) != 0)
                return refuse("replace-backup", static_cast<unsigned long>(errno));
        }

        // 3. One rename of the temporary over main; there is no copy fallback.
        if (::rename(temporary.c_str(), save.c_str()) != 0) return refuse("promote", static_cast<unsigned long>(errno));
        return true;
#endif
    } catch (...) {
        return refuse("exception", 0);
    }
}
