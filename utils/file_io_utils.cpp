/**
 * @file file_io_utils.cpp
 * @brief Implementation of industrial-strength file I/O utilities
 */

#include "file_io_utils.hpp"
#include <algorithm>
#include <cstring>
#include <memory>
#include <system_error>
#include <thread>
#include <iomanip>
#include <sstream>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#include <fileapi.h>
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#else
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#endif

namespace turbo_snail {
namespace utils {

namespace endian {

Endianness get_system_endianness() {
    const uint32_t test_value = 0x01020304;
    const uint8_t* test_ptr = reinterpret_cast<const uint8_t*>(&test_value);

    if (test_ptr[0] == 0x04) {
        return Endianness::LITTLE;
    } else {
        return Endianness::BIG;
    }
}

bool is_little_endian() {
    return get_system_endianness() == Endianness::LITTLE;
}

bool is_big_endian() {
    return get_system_endianness() == Endianness::BIG;
}

uint16_t swap16(uint16_t value) {
    return (value << 8) | (value >> 8);
}

uint32_t swap32(uint32_t value) {
    return ((value << 24) & 0xFF000000) |
           ((value << 8)  & 0x00FF0000) |
           ((value >> 8)  & 0x0000FF00) |
           ((value >> 24) & 0x000000FF);
}

uint64_t swap64(uint64_t value) {
    return ((value << 56) & 0xFF00000000000000ULL) |
           ((value << 40) & 0x00FF000000000000ULL) |
           ((value << 24) & 0x0000FF0000000000ULL) |
           ((value << 8)  & 0x000000FF00000000ULL) |
           ((value >> 8)  & 0x00000000FF000000ULL) |
           ((value >> 24) & 0x0000000000FF0000ULL) |
           ((value >> 40) & 0x000000000000FF00ULL) |
           ((value >> 56) & 0x00000000000000FFULL);
}

float swap_float(float value) {
    uint32_t int_value;
    std::memcpy(&int_value, &value, sizeof(float));
    int_value = swap32(int_value);
    std::memcpy(&value, &int_value, sizeof(float));
    return value;
}

double swap_double(double value) {
    uint64_t int_value;
    std::memcpy(&int_value, &value, sizeof(double));
    int_value = swap64(int_value);
    std::memcpy(&value, &int_value, sizeof(double));
    return value;
}

uint16_t to_little16(uint16_t value) {
    if (is_little_endian()) {
        return value;
    } else {
        return swap16(value);
    }
}

uint32_t to_little32(uint32_t value) {
    if (is_little_endian()) {
        return value;
    } else {
        return swap32(value);
    }
}

uint64_t to_little64(uint64_t value) {
    if (is_little_endian()) {
        return value;
    } else {
        return swap64(value);
    }
}

uint16_t to_big16(uint16_t value) {
    if (is_big_endian()) {
        return value;
    } else {
        return swap16(value);
    }
}

uint32_t to_big32(uint32_t value) {
    if (is_big_endian()) {
        return value;
    } else {
        return swap32(value);
    }
}

uint64_t to_big64(uint64_t value) {
    if (is_big_endian()) {
        return value;
    } else {
        return swap64(value);
    }
}

float to_little_float(float value) {
    if (is_little_endian()) {
        return value;
    } else {
        return swap_float(value);
    }
}

double to_little_double(double value) {
    if (is_little_endian()) {
        return value;
    } else {
        return swap_double(value);
    }
}

float to_big_float(float value) {
    if (is_big_endian()) {
        return value;
    } else {
        return swap_float(value);
    }
}

double to_big_double(double value) {
    if (is_big_endian()) {
        return value;
    } else {
        return swap_double(value);
    }
}

} // namespace endian

ProgressReporter::ProgressReporter() : cancelled_(false), start_time_(std::chrono::high_resolution_clock::now()) {
    current_info_.progress = 0.0;
    current_info_.elapsed_seconds = 0.0;
    current_info_.estimated_remaining = 0.0;
}

ProgressReporter::ProgressReporter(const ProgressCallback& callback)
    : callback_(callback), cancelled_(false), start_time_(std::chrono::high_resolution_clock::now()) {
    current_info_.progress = 0.0;
    current_info_.elapsed_seconds = 0.0;
    current_info_.estimated_remaining = 0.0;
}

void ProgressReporter::set_callback(const ProgressCallback& callback) {
    std::lock_guard<std::mutex> lock(mutex_);
    callback_ = callback;
}

void ProgressReporter::update_progress(double progress, const std::string& stage) {
    std::lock_guard<std::mutex> lock(mutex_);
    current_info_.progress = std::clamp(progress, 0.0, 1.0);
    current_info_.stage = stage;
    current_info_.elapsed_seconds = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now() - start_time_).count();
    current_info_.estimated_remaining = calculate_estimated_remaining(progress);
    current_info_.is_complete = (progress >= 1.0);

    notify_callback();
}

void ProgressReporter::update_bytes_progress(size_t bytes_processed, size_t total_bytes,
                                             const std::string& stage) {
    double progress = (total_bytes > 0) ? static_cast<double>(bytes_processed) / static_cast<double>(total_bytes) : 0.0;

    std::lock_guard<std::mutex> lock(mutex_);
    current_info_.progress = std::clamp(progress, 0.0, 1.0);
    current_info_.bytes_processed = bytes_processed;
    current_info_.total_bytes = total_bytes;
    current_info_.stage = stage;
    current_info_.elapsed_seconds = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now() - start_time_).count();
    current_info_.estimated_remaining = calculate_estimated_remaining(progress);
    current_info_.is_complete = (bytes_processed >= total_bytes);

    notify_callback();
}

void ProgressReporter::set_message(const std::string& message) {
    std::lock_guard<std::mutex> lock(mutex_);
    current_info_.message = message;
    notify_callback();
}

void ProgressReporter::complete() {
    std::lock_guard<std::mutex> lock(mutex_);
    current_info_.progress = 1.0;
    current_info_.is_complete = true;
    current_info_.elapsed_seconds = std::chrono::duration<double>(
        std::chrono::high_resolution_clock::now() - start_time_).count();
    current_info_.estimated_remaining = 0.0;
    notify_callback();
}

ProgressInfo ProgressReporter::get_progress_info() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return current_info_;
}

bool ProgressReporter::is_cancelled() const {
    return cancelled_.load();
}

void ProgressReporter::cancel() {
    cancelled_.store(true);
}

void ProgressReporter::notify_callback() {
    if (callback_) {
        callback_(current_info_);
    }
}

double ProgressReporter::calculate_estimated_remaining(double progress) const {
    if (progress <= 0.0 || progress >= 1.0) {
        return 0.0;
    }

    double elapsed = current_info_.elapsed_seconds;
    return elapsed * (1.0 - progress) / progress;
}

bool FileUtils::file_exists(const std::string& filename) {
    return std::filesystem::exists(filename);
}

uint64_t FileUtils::get_file_size(const std::string& filename) {
    try {
        return std::filesystem::file_size(filename);
    } catch (const std::filesystem::filesystem_error&) {
        return 0;
    }
}

bool FileUtils::is_readable(const std::string& filename) {
    std::error_code ec;
    auto permissions = std::filesystem::status(filename, ec).permissions();
    if (ec) return false;

    return (permissions & std::filesystem::perms::owner_read) != std::filesystem::perms::none;
}

bool FileUtils::is_writable(const std::string& filename) {
    std::error_code ec;
    auto permissions = std::filesystem::status(filename, ec).permissions();
    if (ec) return false;

    return (permissions & std::filesystem::perms::owner_write) != std::filesystem::perms::none;
}

FileValidationResult FileUtils::validate_file(const std::string& filename) {
    FileValidationResult result;

    std::error_code ec;
    result.exists = std::filesystem::exists(filename, ec);

    if (!result.exists) {
        result.errors.push_back("File does not exist: " + filename);
        return result;
    }

    result.readable = is_readable(filename);
    result.writable = is_writable(filename);

    try {
        result.file_size = std::filesystem::file_size(filename, ec);
        if (ec) {
            result.errors.push_back("Cannot get file size: " + ec.message());
        }
    } catch (const std::filesystem::filesystem_error& e) {
        result.errors.push_back("Filesystem error: " + std::string(e.what()));
    }

    result.format = file_format::get_format_name(file_format::detect_from_filename(filename));

    if (!result.readable) {
        result.errors.push_back("File is not readable");
    }

    result.is_valid = result.errors.empty();
    return result;
}

bool FileUtils::ensure_directory(const std::string& path) {
    try {
        return std::filesystem::create_directories(path);
    } catch (const std::filesystem::filesystem_error&) {
        return false;
    }
}

std::string FileUtils::get_file_extension(const std::string& filename) {
    std::filesystem::path path(filename);
    std::string ext = path.extension().string();

    // Convert to lowercase
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    return ext;
}

std::string FileUtils::remove_file_extension(const std::string& filename) {
    std::filesystem::path path(filename);
    return path.replace_extension().string();
}

std::string FileUtils::get_basename(const std::string& filename) {
    std::filesystem::path path(filename);
    return path.stem().string();
}

std::string FileUtils::get_directory(const std::string& filename) {
    std::filesystem::path path(filename);
    return path.parent_path().string();
}

std::string FileUtils::join_path(const std::vector<std::string>& parts) {
    if (parts.empty()) return "";

    std::filesystem::path result(parts[0]);
    for (size_t i = 1; i < parts.size(); ++i) {
        result /= parts[i];
    }
    return result.string();
}

std::string FileUtils::read_file_string(const std::string& filename, ProgressReporter* reporter) {
    if (reporter) {
        reporter->update_progress(0.0, "Validating file");
    }

    FileValidationResult validation = validate_file(filename);
    if (!validation.is_valid) {
        std::string error_msg = "File validation failed: ";
        for (const auto& error : validation.errors) {
            error_msg += error + "; ";
        }
        throw std::runtime_error(error_msg);
    }

    if (reporter) {
        reporter->update_bytes_progress(0, validation.file_size, "Reading file");
    }

    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::string content;
    content.resize(size);

    constexpr size_t buffer_size = 8192;
    size_t bytes_read = 0;

    while (bytes_read < static_cast<size_t>(size)) {
        size_t chunk_size = std::min(buffer_size, static_cast<size_t>(size) - bytes_read);
        file.read(&content[bytes_read], chunk_size);
        bytes_read += file.gcount();

        if (reporter) {
            reporter->update_bytes_progress(bytes_read, size, "Reading file");
        }
    }

    if (reporter) {
        reporter->complete();
    }

    return content;
}

std::vector<uint8_t> FileUtils::read_file_binary(const std::string& filename, ProgressReporter* reporter) {
    if (reporter) {
        reporter->update_progress(0.0, "Validating file");
    }

    FileValidationResult validation = validate_file(filename);
    if (!validation.is_valid) {
        std::string error_msg = "File validation failed: ";
        for (const auto& error : validation.errors) {
            error_msg += error + "; ";
        }
        throw std::runtime_error(error_msg);
    }

    if (reporter) {
        reporter->update_bytes_progress(0, validation.file_size, "Reading binary file");
    }

    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open file: " + filename);
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    std::vector<uint8_t> content;
    content.resize(size);

    constexpr size_t buffer_size = 8192;
    size_t bytes_read = 0;

    while (bytes_read < static_cast<size_t>(size)) {
        size_t chunk_size = std::min(buffer_size, static_cast<size_t>(size) - bytes_read);
        file.read(reinterpret_cast<char*>(&content[bytes_read]), chunk_size);
        bytes_read += file.gcount();

        if (reporter) {
            reporter->update_bytes_progress(bytes_read, size, "Reading binary file");
        }
    }

    if (reporter) {
        reporter->complete();
    }

    return content;
}

bool FileUtils::write_file_string(const std::string& filename, const std::string& content, ProgressReporter* reporter) {
    if (reporter) {
        reporter->update_progress(0.0, "Preparing to write file");
    }

    // Ensure directory exists
    std::string dir = get_directory(filename);
    if (!dir.empty() && !ensure_directory(dir)) {
        if (reporter) {
            reporter->set_message("Failed to create directory: " + dir);
        }
        return false;
    }

    if (reporter) {
        reporter->update_bytes_progress(0, content.size(), "Writing file");
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        if (reporter) {
            reporter->set_message("Cannot open file for writing: " + filename);
        }
        return false;
    }

    constexpr size_t buffer_size = 8192;
    size_t bytes_written = 0;

    while (bytes_written < content.size()) {
        size_t chunk_size = std::min(buffer_size, content.size() - bytes_written);
        file.write(&content[bytes_written], chunk_size);
        bytes_written += chunk_size;

        if (reporter) {
            reporter->update_bytes_progress(bytes_written, content.size(), "Writing file");
        }
    }

    file.close();

    if (reporter) {
        reporter->complete();
    }

    return true;
}

bool FileUtils::write_file_binary(const std::string& filename, const std::vector<uint8_t>& data, ProgressReporter* reporter) {
    if (reporter) {
        reporter->update_progress(0.0, "Preparing to write binary file");
    }

    // Ensure directory exists
    std::string dir = get_directory(filename);
    if (!dir.empty() && !ensure_directory(dir)) {
        if (reporter) {
            reporter->set_message("Failed to create directory: " + dir);
        }
        return false;
    }

    if (reporter) {
        reporter->update_bytes_progress(0, data.size(), "Writing binary file");
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        if (reporter) {
            reporter->set_message("Cannot open file for writing: " + filename);
        }
        return false;
    }

    constexpr size_t buffer_size = 8192;
    size_t bytes_written = 0;

    while (bytes_written < data.size()) {
        size_t chunk_size = std::min(buffer_size, data.size() - bytes_written);
        file.write(reinterpret_cast<const char*>(&data[bytes_written]), chunk_size);
        bytes_written += chunk_size;

        if (reporter) {
            reporter->update_bytes_progress(bytes_written, data.size(), "Writing binary file");
        }
    }

    file.close();

    if (reporter) {
        reporter->complete();
    }

    return true;
}

bool FileUtils::append_file_string(const std::string& filename, const std::string& content) {
    std::ofstream file(filename, std::ios::binary | std::ios::app);
    if (!file.is_open()) {
        return false;
    }

    file.write(content.data(), content.size());
    file.close();
    return true;
}

bool FileUtils::append_file_binary(const std::string& filename, const std::vector<uint8_t>& data) {
    std::ofstream file(filename, std::ios::binary | std::ios::app);
    if (!file.is_open()) {
        return false;
    }

    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    file.close();
    return true;
}

bool FileUtils::copy_file(const std::string& source, const std::string& destination, ProgressReporter* reporter) {
    PerformanceTimer timer;
    timer.start();

    FileValidationResult validation = validate_file(source);
    if (!validation.is_valid) {
        if (reporter) {
            reporter->set_message("Source file validation failed");
        }
        return false;
    }

    if (reporter) {
        reporter->update_bytes_progress(0, validation.file_size, "Copying file");
    }

    try {
        std::filesystem::copy_file(source, destination, std::filesystem::copy_options::overwrite_existing);

        if (reporter) {
            reporter->complete();
        }

        return true;
    } catch (const std::filesystem::filesystem_error& e) {
        if (reporter) {
            reporter->set_message("Copy failed: " + std::string(e.what()));
        }
        return false;
    }
}

bool FileUtils::move_file(const std::string& source, const std::string& destination) {
    try {
        std::filesystem::rename(source, destination);
        return true;
    } catch (const std::filesystem::filesystem_error&) {
        return false;
    }
}

bool FileUtils::delete_file(const std::string& filename) {
    try {
        return std::filesystem::remove(filename);
    } catch (const std::filesystem::filesystem_error&) {
        return false;
    }
}

std::string FileUtils::get_temp_filename(const std::string& prefix, const std::string& extension) {
    std::filesystem::path temp_dir = std::filesystem::temp_directory_path();
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 999999);

    std::string random_str = std::to_string(dis(gen));
    std::string filename = prefix + "_" + random_str;

    if (!extension.empty()) {
        filename += extension;
    }

    return (temp_dir / filename).string();
}

uint64_t FileUtils::get_available_space(const std::string& path) {
    try {
        std::filesystem::space_info space = std::filesystem::space(path);
        return space.available;
    } catch (const std::filesystem::filesystem_error&) {
        return 0;
    }
}

std::string FileUtils::format_file_size(uint64_t size) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unit_index = 0;
    double size_d = static_cast<double>(size);

    while (size_d >= 1024.0 && unit_index < 4) {
        size_d /= 1024.0;
        unit_index++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size_d << " " << units[unit_index];
    return oss.str();
}

std::string FileUtils::format_duration(double seconds) {
    if (seconds < 1.0) {
        return std::to_string(static_cast<int>(seconds * 1000)) + " ms";
    } else if (seconds < 60.0) {
        return std::to_string(static_cast<int>(seconds)) + " s";
    } else if (seconds < 3600.0) {
        int minutes = static_cast<int>(seconds) / 60;
        int secs = static_cast<int>(seconds) % 60;
        return std::to_string(minutes) + " min " + std::to_string(secs) + " s";
    } else {
        int hours = static_cast<int>(seconds) / 3600;
        int minutes = (static_cast<int>(seconds) % 3600) / 60;
        return std::to_string(hours) + " h " + std::to_string(minutes) + " min";
    }
}

// MemoryMappedFile implementation
struct MemoryMappedFile::Impl {
    uint8_t* data_ptr = nullptr;
    size_t file_size = 0;
    bool read_only = false;
    bool is_open = false;

#if defined(_WIN32) || defined(_WIN64)
    HANDLE file_handle = INVALID_HANDLE_VALUE;
    HANDLE map_handle = INVALID_HANDLE_VALUE;
#else
    int file_descriptor = -1;
#endif
};

MemoryMappedFile::MemoryMappedFile() : impl_(std::make_unique<Impl>()) {}

MemoryMappedFile::~MemoryMappedFile() {
    close();
}

bool MemoryMappedFile::open(const std::string& filename, bool read_only, ProgressReporter* reporter) {
    close();

    if (reporter) {
        reporter->update_progress(0.0, "Validating file for memory mapping");
    }

    FileValidationResult validation = validate_file(filename);
    if (!validation.is_valid) {
        if (reporter) {
            reporter->set_message("File validation failed for memory mapping");
        }
        return false;
    }

    impl_->read_only = read_only;

#if defined(_WIN32) || defined(_WIN64)
    return open_windows(filename, read_only);
#else
    return open_unix(filename, read_only);
#endif
}

void MemoryMappedFile::close() {
    if (!impl_->is_open) return;

#if defined(_WIN32) || defined(_WIN64)
    close_windows();
#else
    close_unix();
#endif

    impl_->data_ptr = nullptr;
    impl_->file_size = 0;
    impl_->is_open = false;
}

bool MemoryMappedFile::is_open() const {
    return impl_->is_open;
}

const uint8_t* MemoryMappedFile::data() const {
    return impl_->data_ptr;
}

uint8_t* MemoryMappedFile::writable_data() {
    return impl_->read_only ? nullptr : impl_->data_ptr;
}

size_t MemoryMappedFile::size() const {
    return impl_->file_size;
}

bool MemoryMappedFile::flush() {
    if (!impl_->is_open || impl_->read_only) {
        return false;
    }

#if defined(_WIN32) || defined(_WIN64)
    return FlushViewOfFile(impl_->data_ptr, impl_->file_size) != FALSE;
#else
    return msync(impl_->data_ptr, impl_->file_size, MS_SYNC) == 0;
#endif
}

#if defined(_WIN32) || defined(_WIN64)
bool MemoryMappedFile::open_windows(const std::string& filename, bool read_only) {
    DWORD access = read_only ? GENERIC_READ : (GENERIC_READ | GENERIC_WRITE);
    DWORD share_mode = read_only ? FILE_SHARE_READ : 0;
    DWORD creation = OPEN_EXISTING;
    DWORD protect = read_only ? PAGE_READONLY : PAGE_READWRITE;
    DWORD map_access = read_only ? FILE_MAP_READ : FILE_MAP_ALL_ACCESS;

    impl_->file_handle = CreateFileA(filename.c_str(), access, share_mode, nullptr, creation, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (impl_->file_handle == INVALID_HANDLE_VALUE) {
        return false;
    }

    LARGE_INTEGER file_size;
    if (!GetFileSizeEx(impl_->file_handle, &file_size)) {
        CloseHandle(impl_->file_handle);
        impl_->file_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    impl_->file_size = file_size.QuadPart;

    if (impl_->file_size == 0) {
        CloseHandle(impl_->file_handle);
        impl_->file_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    impl_->map_handle = CreateFileMappingA(impl_->file_handle, nullptr, protect, 0, 0, nullptr);
    if (impl_->map_handle == nullptr) {
        CloseHandle(impl_->file_handle);
        impl_->file_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    impl_->data_ptr = static_cast<uint8_t*>(MapViewOfFile(impl_->map_handle, map_access, 0, 0, 0));
    if (impl_->data_ptr == nullptr) {
        CloseHandle(impl_->map_handle);
        CloseHandle(impl_->file_handle);
        impl_->map_handle = INVALID_HANDLE_VALUE;
        impl_->file_handle = INVALID_HANDLE_VALUE;
        return false;
    }

    impl_->is_open = true;
    return true;
}

void MemoryMappedFile::close_windows() {
    if (impl_->data_ptr != nullptr) {
        UnmapViewOfFile(impl_->data_ptr);
    }
    if (impl_->map_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(impl_->map_handle);
    }
    if (impl_->file_handle != INVALID_HANDLE_VALUE) {
        CloseHandle(impl_->file_handle);
    }

    impl_->data_ptr = nullptr;
    impl_->map_handle = INVALID_HANDLE_VALUE;
    impl_->file_handle = INVALID_HANDLE_VALUE;
}

#else
bool MemoryMappedFile::open_unix(const std::string& filename, bool read_only) {
    int flags = read_only ? O_RDONLY : O_RDWR;
    impl_->file_descriptor = open(filename.c_str(), flags);
    if (impl_->file_descriptor == -1) {
        return false;
    }

    struct stat file_stat;
    if (fstat(impl_->file_descriptor, &file_stat) == -1) {
        close(impl_->file_descriptor);
        impl_->file_descriptor = -1;
        return false;
    }

    impl_->file_size = file_stat.st_size;

    if (impl_->file_size == 0) {
        close(impl_->file_descriptor);
        impl_->file_descriptor = -1;
        return false;
    }

    int prot = read_only ? PROT_READ : (PROT_READ | PROT_WRITE);
    int flags = MAP_SHARED;

    impl_->data_ptr = static_cast<uint8_t*>(mmap(nullptr, impl_->file_size, prot, flags, impl_->file_descriptor, 0));
    if (impl_->data_ptr == MAP_FAILED) {
        close(impl_->file_descriptor);
        impl_->file_descriptor = -1;
        impl_->data_ptr = nullptr;
        return false;
    }

    impl_->is_open = true;
    return true;
}

void MemoryMappedFile::close_unix() {
    if (impl_->data_ptr != nullptr) {
        munmap(impl_->data_ptr, impl_->file_size);
    }
    if (impl_->file_descriptor != -1) {
        close(impl_->file_descriptor);
    }

    impl_->data_ptr = nullptr;
    impl_->file_descriptor = -1;
}

#endif

// BufferedFileReader implementation
struct BufferedFileReader::Impl {
    std::ifstream file;
    size_t file_size = 0;
    size_t file_pos = 0;
    bool is_eof = false;
};

BufferedFileReader::BufferedFileReader() : impl_(std::make_unique<Impl>()), buffer_size_(BufferSize::MEDIUM) {}

BufferedFileReader::BufferedFileReader(BufferSize buffer_size) : impl_(std::make_unique<Impl>()), buffer_size_(buffer_size) {}

BufferedFileReader::~BufferedFileReader() {
    close();
}

bool BufferedFileReader::open(const std::string& filename, ProgressReporter* reporter) {
    close();

    if (reporter) {
        reporter->update_progress(0.0, "Opening file for buffered reading");
    }

    impl_->file.open(filename, std::ios::binary);
    if (!impl_->file.is_open()) {
        return false;
    }

    impl_->file.seekg(0, std::ios::end);
    impl_->file_size = impl_->file.tellg();
    impl_->file.seekg(0, std::ios::beg);

    buffer_.resize(static_cast<size_t>(buffer_size_));
    buffer_pos_ = 0;
    buffer_size_ = 0;
    impl_->file_pos = 0;
    impl_->is_eof = false;

    if (reporter) {
        reporter->complete();
    }

    return true;
}

void BufferedFileReader::close() {
    if (impl_->file.is_open()) {
        impl_->file.close();
    }

    buffer_.clear();
    buffer_pos_ = 0;
    buffer_size_ = 0;
    impl_->file_size = 0;
    impl_->file_pos = 0;
    impl_->is_eof = false;
}

bool BufferedFileReader::is_open() const {
    return impl_->file.is_open();
}

size_t BufferedFileReader::read(void* buffer, size_t size) {
    if (!impl_->file.is_open() || impl_->is_eof) {
        return 0;
    }

    uint8_t* output_buffer = static_cast<uint8_t*>(buffer);
    size_t bytes_read = 0;

    while (bytes_read < size && !impl_->is_eof) {
        if (buffer_pos_ >= buffer_size_) {
            refill_buffer();
        }

        size_t available = buffer_size_ - buffer_pos_;
        size_t needed = size - bytes_read;
        size_t chunk_size = std::min(available, needed);

        std::memcpy(output_buffer + bytes_read, &buffer_[buffer_pos_], chunk_size);
        buffer_pos_ += chunk_size;
        bytes_read += chunk_size;
        impl_->file_pos += chunk_size;
    }

    return bytes_read;
}

std::string BufferedFileReader::read_line() {
    if (!impl_->file.is_open() || impl_->is_eof) {
        return "";
    }

    std::string line;
    char c;

    while (read(&c, 1) == 1) {
        if (c == '\n') {
            break;
        } else if (c == '\r') {
            // Check for CRLF
            char next_c;
            if (read(&next_c, 1) == 1 && next_c != '\n') {
                // Put back the character if it's not part of CRLF
                impl_->file_pos--;
                buffer_pos_--;
            }
            break;
        }
        line += c;
    }

    return line;
}

bool BufferedFileReader::eof() const {
    return impl_->is_eof;
}

size_t BufferedFileReader::tell() const {
    return impl_->file_pos;
}

bool BufferedFileReader::seek(size_t position) {
    if (!impl_->file.is_open() || position > impl_->file_size) {
        return false;
    }

    impl_->file.seekg(position);
    if (impl_->file.fail()) {
        return false;
    }

    impl_->file_pos = position;
    buffer_pos_ = 0;
    buffer_size_ = 0;
    impl_->is_eof = (position >= impl_->file_size);

    return true;
}

size_t BufferedFileReader::size() const {
    return impl_->file_size;
}

void BufferedFileReader::refill_buffer() {
    if (impl_->is_eof) {
        return;
    }

    impl_->file.read(reinterpret_cast<char*>(buffer_.data()), buffer_.size());
    buffer_size_ = impl_->file.gcount();
    buffer_pos_ = 0;

    if (buffer_size_ == 0) {
        impl_->is_eof = true;
    }
}

// BufferedFileWriter implementation
struct BufferedFileWriter::Impl {
    std::ofstream file;
    size_t file_pos = 0;
};

BufferedFileWriter::BufferedFileWriter() : impl_(std::make_unique<Impl>()), buffer_size_(BufferSize::MEDIUM) {}

BufferedFileWriter::BufferedFileWriter(BufferSize buffer_size) : impl_(std::make_unique<Impl>()), buffer_size_(buffer_size) {}

BufferedFileWriter::~BufferedFileWriter() {
    close();
}

bool BufferedFileWriter::open(const std::string& filename, bool append, ProgressReporter* reporter) {
    close();

    if (reporter) {
        reporter->update_progress(0.0, "Opening file for buffered writing");
    }

    std::ios::openmode mode = std::ios::binary;
    if (append) {
        mode |= std::ios::app;
    } else {
        mode |= std::ios::out;
    }

    impl_->file.open(filename, mode);
    if (!impl_->file.is_open()) {
        return false;
    }

    buffer_.resize(static_cast<size_t>(buffer_size_));
    buffer_pos_ = 0;
    total_written_ = 0;
    impl_->file_pos = 0;

    if (append) {
        impl_->file.seekp(0, std::ios::end);
        impl_->file_pos = impl_->file.tellp();
    }

    if (reporter) {
        reporter->complete();
    }

    return true;
}

void BufferedFileWriter::close() {
    if (impl_->file.is_open()) {
        flush();
        impl_->file.close();
    }

    buffer_.clear();
    buffer_pos_ = 0;
    total_written_ = 0;
    impl_->file_pos = 0;
}

bool BufferedFileWriter::is_open() const {
    return impl_->file.is_open();
}

size_t BufferedFileWriter::write(const void* buffer, size_t size) {
    if (!impl_->file.is_open()) {
        return 0;
    }

    const uint8_t* input_buffer = static_cast<const uint8_t*>(buffer);
    size_t bytes_written = 0;

    while (bytes_written < size) {
        if (buffer_pos_ >= buffer_.size()) {
            flush_buffer();
        }

        size_t available = buffer_.size() - buffer_pos_;
        size_t needed = size - bytes_written;
        size_t chunk_size = std::min(available, needed);

        std::memcpy(&buffer_[buffer_pos_], input_buffer + bytes_written, chunk_size);
        buffer_pos_ += chunk_size;
        bytes_written += chunk_size;
    }

    total_written_ += bytes_written;
    return bytes_written;
}

size_t BufferedFileWriter::write_string(const std::string& str) {
    return write(str.data(), str.size());
}

size_t BufferedFileWriter::write_line(const std::string& line) {
    size_t bytes_written = write_string(line);
    bytes_written += write_string("\n");
    return bytes_written;
}

bool BufferedFileWriter::flush() {
    if (!impl_->file.is_open()) {
        return false;
    }

    flush_buffer();
    impl_->file.flush();
    return !impl_->file.fail();
}

size_t BufferedFileWriter::tell() const {
    return impl_->file_pos;
}

size_t BufferedFileWriter::bytes_written() const {
    return total_written_;
}

void BufferedFileWriter::flush_buffer() {
    if (buffer_pos_ > 0) {
        impl_->file.write(reinterpret_cast<const char*>(buffer_.data()), buffer_pos_);
        impl_->file_pos += buffer_pos_;
        buffer_pos_ = 0;
    }
}

// File format detection implementation
namespace file_format {

Format detect_from_filename(const std::string& filename) {
    std::string ext = FileUtils::get_file_extension(filename);

    if (ext == ".stl") {
        return Format::STL_BINARY; // Default to binary, will verify from content
    } else if (ext == ".obj") {
        return Format::OBJ;
    } else if (ext == ".ply") {
        return Format::PLY;
    } else if (ext == ".gcode" || ext == ".gco") {
        return Format::GCODE;
    } else if (ext == ".3mf") {
        return Format::THREE_MF;
    } else if (ext == ".step" || ext == ".stp") {
        return Format::STEP;
    }

    return Format::UNKNOWN;
}

Format detect_from_content(const uint8_t* data, size_t size) {
    if (size < 6) {
        return Format::UNKNOWN;
    }

    // Check for STL binary header
    if (size >= 84) {
        uint32_t triangle_count;
        std::memcpy(&triangle_count, data + 80, sizeof(uint32_t));

        // STL binary files have triangle count in little-endian format
        uint32_t expected_size = 80 + 4 + (triangle_count * 50);
        if (expected_size == size) {
            return Format::STL_BINARY;
        }
    }

    // Check for STL ASCII (starts with "solid")
    if (size >= 5 && std::strncmp(reinterpret_cast<const char*>(data), "solid", 5) == 0) {
        return Format::STL_ASCII;
    }

    // Check for OBJ format (starts with "# " or "v " or similar)
    if (size >= 2) {
        const char* text = reinterpret_cast<const char*>(data);
        if (std::strncmp(text, "# ", 2) == 0 ||
            std::strncmp(text, "v ", 2) == 0 ||
            std::strncmp(text, "vt ", 3) == 0 ||
            std::strncmp(text, "vn ", 3) == 0 ||
            std::strncmp(text, "f ", 2) == 0) {
            return Format::OBJ;
        }
    }

    // Check for G-code (starts with "; " or "G" or "M")
    if (size >= 2) {
        const char* text = reinterpret_cast<const char*>(data);
        if (std::strncmp(text, "; ", 2) == 0 ||
            text[0] == 'G' || text[0] == 'M') {
            return Format::GCODE;
        }
    }

    return Format::UNKNOWN;
}

Format detect_from_file(const std::string& filename) {
    try {
        uint64_t file_size = FileUtils::get_file_size(filename);
        if (file_size == 0) {
            return detect_from_filename(filename);
        }

        // Read first few KB for format detection
        constexpr size_t sample_size = 8192;
        size_t read_size = std::min(static_cast<size_t>(file_size), sample_size);

        std::vector<uint8_t> sample_data;
        sample_data.resize(read_size);

        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            return detect_from_filename(filename);
        }

        file.read(reinterpret_cast<char*>(sample_data.data()), read_size);
        if (file.gcount() != static_cast<std::streamsize>(read_size)) {
            return detect_from_filename(filename);
        }

        return detect_from_content(sample_data.data(), sample_data.size());
    } catch (...) {
        return detect_from_filename(filename);
    }
}

std::string get_format_name(Format format) {
    switch (format) {
        case Format::UNKNOWN: return "Unknown";
        case Format::STL_BINARY: return "STL Binary";
        case Format::STL_ASCII: return "STL ASCII";
        case Format::OBJ: return "OBJ";
        case Format::PLY: return "PLY";
        case Format::GCODE: return "G-code";
        case Format::THREE_MF: return "3MF";
        case Format::STEP: return "STEP";
        default: return "Unknown";
    }
}

bool is_binary_format(Format format) {
    switch (format) {
        case Format::STL_BINARY:
        case Format::PLY: // Can be binary or ASCII
            return true;
        default:
            return false;
    }
}

bool is_ascii_format(Format format) {
    switch (format) {
        case Format::STL_ASCII:
        case Format::OBJ:
        case Format::GCODE:
            return true;
        default:
            return false;
    }
}

} // namespace file_format

// File operations implementation
namespace file_ops {

BatchResult process_batch(const std::vector<std::string>& filenames,
                         std::function<bool(const std::string&)> operation,
                         ProgressReporter* reporter) {
    BatchResult result;
    result.total_files = filenames.size();

    if (filenames.empty()) {
        return result;
    }

    PerformanceTimer timer;
    timer.start();

    for (size_t i = 0; i < filenames.size(); ++i) {
        const std::string& filename = filenames[i];

        if (reporter) {
            reporter->update_progress(static_cast<double>(i) / static_cast<double>(filenames.size()),
                                     "Processing batch files");
            reporter->set_message("Processing: " + FileUtils::get_basename(filename));
        }

        try {
            bool success = operation(filename);
            if (success) {
                result.successful_files++;
            } else {
                result.failed_files++;
                result.failed_filenames.push_back(filename);
                result.errors.push_back("Operation failed: " + filename);
            }
        } catch (const std::exception& e) {
            result.failed_files++;
            result.failed_filenames.push_back(filename);
            result.errors.push_back("Exception: " + std::string(e.what()) + " - " + filename);
        }
    }

    result.total_time = timer.elapsed_seconds();

    if (result.total_files > 0) {
        result.throughput_mbps = static_cast<double>(result.successful_files) / result.total_time;
    }

    if (reporter) {
        reporter->complete();
    }

    return result;
}

std::vector<std::string> find_files(const std::string& directory, const std::string& pattern, bool recursive) {
    std::vector<std::string> result;

    try {
        if (recursive) {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(directory)) {
                if (entry.is_regular_file()) {
                    std::string filename = entry.path().filename().string();
                    if (std::filesystem::path(pattern).filename().string() == "*" ||
                        filename.find(pattern) != std::string::npos) {
                        result.push_back(entry.path().string());
                    }
                }
            }
        } else {
            for (const auto& entry : std::filesystem::directory_iterator(directory)) {
                if (entry.is_regular_file()) {
                    std::string filename = entry.path().filename().string();
                    if (std::filesystem::path(pattern).filename().string() == "*" ||
                        filename.find(pattern) != std::string::npos) {
                        result.push_back(entry.path().string());
                    }
                }
            }
        }
    } catch (const std::filesystem::filesystem_error&) {
        // Ignore filesystem errors
    }

    return result;
}

uint64_t calculate_total_size(const std::vector<std::string>& filenames) {
    uint64_t total = 0;

    for (const auto& filename : filenames) {
        total += FileUtils::get_file_size(filename);
    }

    return total;
}

bool check_available_space(const std::vector<std::string>& filenames, const std::string& directory) {
    uint64_t total_size = calculate_total_size(filenames);
    uint64_t available = FileUtils::get_available_space(directory);

    return available >= total_size;
}

} // namespace file_ops

} // namespace utils
} // namespace turbo_snail