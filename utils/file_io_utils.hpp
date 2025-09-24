/**
 * @file file_io_utils.hpp
 * @brief Industrial-strength file I/O utilities with endian handling and progress reporting
 *
 * Features:
 * - Cross-platform endian conversion utilities
 * - Memory-mapped file handling with proper cleanup
 * - Progress reporting with callback support
 * - File validation and error handling
 * - Thread-safe operations for large file processing
 * - Buffer management for efficient I/O
 * - File format detection utilities
 */

#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <chrono>

#include "logging.hpp"
#include "performance_timer.hpp"

namespace turbo_snail {
namespace utils {

/**
 * @brief Endianness detection and conversion utilities
 */
namespace endian {
    /**
     * @brief System endianness enum
     */
    enum class Endianness {
        LITTLE,
        BIG
    };

    /**
     * @brief Get system endianness
     * @return System endianness
     */
    Endianness get_system_endianness();

    /**
     * @brief Check if system is little endian
     * @return true if little endian
     */
    bool is_little_endian();

    /**
     * @brief Check if system is big endian
     * @return true if big endian
     */
    bool is_big_endian();

    /**
     * @brief Swap bytes for 16-bit value
     * @param value Value to swap
     * @return Byte-swapped value
     */
    uint16_t swap16(uint16_t value);

    /**
     * @brief Swap bytes for 32-bit value
     * @param value Value to swap
     * @return Byte-swapped value
     */
    uint32_t swap32(uint32_t value);

    /**
     * @brief Swap bytes for 64-bit value
     * @param value Value to swap
     * @return Byte-swapped value
     */
    uint64_t swap64(uint64_t value);

    /**
     * @brief Convert float between endianness
     * @param value Value to convert
     * @return Converted value
     */
    float swap_float(float value);

    /**
     * @brief Convert double between endianness
     * @param value Value to convert
     * @return Converted value
     */
    double swap_double(double value);

    /**
     * @brief Convert 16-bit value to little endian
     * @param value Value to convert
     * @return Little endian value
     */
    uint16_t to_little16(uint16_t value);

    /**
     * @brief Convert 32-bit value to little endian
     * @param value Value to convert
     * @return Little endian value
     */
    uint32_t to_little32(uint32_t value);

    /**
     * @brief Convert 64-bit value to little endian
     * @param value Value to convert
     * @return Little endian value
     */
    uint64_t to_little64(uint64_t value);

    /**
     * @brief Convert 16-bit value to big endian
     * @param value Value to convert
     * @return Big endian value
     */
    uint16_t to_big16(uint16_t value);

    /**
     * @brief Convert 32-bit value to big endian
     * @param value Value to convert
     * @return Big endian value
     */
    uint32_t to_big32(uint32_t value);

    /**
     * @brief Convert 64-bit value to big endian
     * @param value Value to convert
     * @return Big endian value
     */
    uint64_t to_big64(uint64_t value);

    /**
     * @brief Convert float to little endian
     * @param value Value to convert
     * @return Little endian value
     */
    float to_little_float(float value);

    /**
     * @brief Convert double to little endian
     * @param value Value to convert
     * @return Little endian value
     */
    double to_little_double(double value);

    /**
     * @brief Convert float to big endian
     * @param value Value to convert
     * @return Big endian value
     */
    float to_big_float(float value);

    /**
     * @brief Convert double to big endian
     * @param value Value to convert
     * @return Big endian value
     */
    double to_big_double(double value);
}

/**
 * @brief Progress reporting utilities
 */
struct ProgressInfo {
    double progress = 0.0;          // Progress from 0.0 to 1.0
    size_t bytes_processed = 0;      // Bytes processed so far
    size_t total_bytes = 0;          // Total bytes to process
    std::string stage;              // Current processing stage
    std::string message;            // Additional information
    double elapsed_seconds = 0.0;   // Time elapsed since start
    double estimated_remaining = 0.0; // Estimated time remaining
    bool is_complete = false;       // Whether operation is complete
};

/**
 * @brief Progress callback function type
 */
using ProgressCallback = std::function<void(const ProgressInfo&)>;

/**
 * @brief Progress reporter for long-running operations
 */
class ProgressReporter {
public:
    ProgressReporter();
    explicit ProgressReporter(const ProgressCallback& callback);

    /**
     * @brief Set progress callback
     * @param callback Progress callback function
     */
    void set_callback(const ProgressCallback& callback);

    /**
     * @brief Update progress
     * @param progress Progress from 0.0 to 1.0
     * @param stage Current processing stage
     */
    void update_progress(double progress, const std::string& stage = "");

    /**
     * @brief Update progress with byte information
     * @param bytes_processed Bytes processed so far
     * @param total_bytes Total bytes to process
     * @param stage Current processing stage
     */
    void update_bytes_progress(size_t bytes_processed, size_t total_bytes,
                               const std::string& stage = "");

    /**
     * @brief Set custom message
     * @param message Progress message
     */
    void set_message(const std::string& message);

    /**
     * @brief Mark operation as complete
     */
    void complete();

    /**
     * @brief Get current progress info
     * @return Current progress information
     */
    ProgressInfo get_progress_info() const;

    /**
     * @brief Check if operation was cancelled
     * @return true if cancelled
     */
    bool is_cancelled() const;

    /**
     * @brief Cancel the operation
     */
    void cancel();

private:
    ProgressCallback callback_;
    std::atomic<bool> cancelled_;
    std::chrono::high_resolution_clock::time_point start_time_;
    mutable std::mutex mutex_;
    ProgressInfo current_info_;

    void notify_callback();
    double calculate_estimated_remaining(double progress) const;
};

/**
 * @brief File I/O statistics
 */
struct FileIOStats {
    size_t bytes_read = 0;
    size_t bytes_written = 0;
    size_t files_processed = 0;
    double read_time = 0.0;
    double write_time = 0.0;
    double total_time = 0.0;
    double throughput_mbps = 0.0; // Megabytes per second
    std::vector<std::string> warnings;
    std::vector<std::string> errors;
};

/**
 * @brief File validation result
 */
struct FileValidationResult {
    bool is_valid = false;
    bool exists = false;
    bool readable = false;
    bool writable = false;
    uint64_t file_size = 0;
    std::string format;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
};

/**
 * @brief File I/O utilities with advanced features
 */
class FileUtils {
public:
    /**
     * @brief Check if file exists
     * @param filename File path
     * @return true if file exists
     */
    static bool file_exists(const std::string& filename);

    /**
     * @brief Get file size
     * @param filename File path
     * @return File size in bytes, 0 if file doesn't exist
     */
    static uint64_t get_file_size(const std::string& filename);

    /**
     * @brief Check if file is readable
     * @param filename File path
     * @return true if file is readable
     */
    static bool is_readable(const std::string& filename);

    /**
     * @brief Check if file is writable
     * @param filename File path
     * @return true if file is writable
     */
    static bool is_writable(const std::string& filename);

    /**
     * @brief Validate file for reading
     * @param filename File path
     * @return Validation result
     */
    static FileValidationResult validate_file(const std::string& filename);

    /**
     * @brief Create directory if it doesn't exist
     * @param path Directory path
     * @return true if directory exists or was created
     */
    static bool ensure_directory(const std::string& path);

    /**
     * @brief Get file extension
     * @param filename File path
     * @return File extension (lowercase, with dot)
     */
    static std::string get_file_extension(const std::string& filename);

    /**
     * @brief Remove file extension
     * @param filename File path
     * @return Filename without extension
     */
    static std::string remove_file_extension(const std::string& filename);

    /**
     * @brief Get file basename (without path and extension)
     * @param filename File path
     * @return File basename
     */
    static std::string get_basename(const std::string& filename);

    /**
     * @brief Get directory path from filename
     * @param filename File path
     * @return Directory path
     */
    static std::string get_directory(const std::string& filename);

    /**
     * @brief Join path components
     * @param parts Path components
     * @return Joined path
     */
    static std::string join_path(const std::vector<std::string>& parts);

    /**
     * @brief Read entire file into string
     * @param filename File path
     * @param reporter Progress reporter (optional)
     * @return File contents as string
     */
    static std::string read_file_string(const std::string& filename,
                                      ProgressReporter* reporter = nullptr);

    /**
     * @brief Read entire file into binary buffer
     * @param filename File path
     * @param reporter Progress reporter (optional)
     * @return File contents as vector of bytes
     */
    static std::vector<uint8_t> read_file_binary(const std::string& filename,
                                                ProgressReporter* reporter = nullptr);

    /**
     * @brief Write string to file
     * @param filename File path
     * @param content String content
     * @param reporter Progress reporter (optional)
     * @return true if successful
     */
    static bool write_file_string(const std::string& filename,
                                 const std::string& content,
                                 ProgressReporter* reporter = nullptr);

    /**
     * @brief Write binary data to file
     * @param filename File path
     * @param data Binary data
     * @param reporter Progress reporter (optional)
     * @return true if successful
     */
    static bool write_file_binary(const std::string& filename,
                                 const std::vector<uint8_t>& data,
                                 ProgressReporter* reporter = nullptr);

    /**
     * @brief Append string to file
     * @param filename File path
     * @param content String content
     * @return true if successful
     */
    static bool append_file_string(const std::string& filename,
                                  const std::string& content);

    /**
     * @brief Append binary data to file
     * @param filename File path
     * @param data Binary data
     * @return true if successful
     */
    static bool append_file_binary(const std::string& filename,
                                  const std::vector<uint8_t>& data);

    /**
     * @brief Copy file with progress reporting
     * @param source Source file path
     * @param destination Destination file path
     * @param reporter Progress reporter (optional)
     * @return true if successful
     */
    static bool copy_file(const std::string& source, const std::string& destination,
                         ProgressReporter* reporter = nullptr);

    /**
     * @brief Move file
     * @param source Source file path
     * @param destination Destination file path
     * @return true if successful
     */
    static bool move_file(const std::string& source, const std::string& destination);

    /**
     * @brief Delete file
     * @param filename File path
     * @return true if successful
     */
    static bool delete_file(const std::string& filename);

    /**
     * @brief Get temporary filename
     * @param prefix Filename prefix
     * @param extension File extension
     * @return Temporary filename
     */
    static std::string get_temp_filename(const std::string& prefix = "tmp",
                                        const std::string& extension = "");

    /**
     * @brief Get available disk space
     * @param path Path to check
     * @return Available space in bytes
     */
    static uint64_t get_available_space(const std::string& path);

    /**
     * @brief Format file size for display
     * @param size Size in bytes
     * @return Formatted size string
     */
    static std::string format_file_size(uint64_t size);

    /**
     * @brief Format duration for display
     * @param seconds Duration in seconds
     * @return Formatted duration string
     */
    static std::string format_duration(double seconds);
};

/**
 * @brief Memory-mapped file wrapper with automatic cleanup
 */
class MemoryMappedFile {
public:
    MemoryMappedFile();
    ~MemoryMappedFile();

    /**
     * @brief Open file for memory mapping
     * @param filename File path
     * @param read_only True for read-only mapping
     * @param reporter Progress reporter (optional)
     * @return true if successful
     */
    bool open(const std::string& filename, bool read_only = true,
              ProgressReporter* reporter = nullptr);

    /**
     * @brief Close memory mapping
     */
    void close();

    /**
     * @brief Check if file is mapped
     * @return true if mapped
     */
    bool is_open() const;

    /**
     * @brief Get mapped data pointer
     * @return Pointer to mapped data
     */
    const uint8_t* data() const;

    /**
     * @brief Get writable data pointer
     * @return Pointer to writable data (nullptr if read-only)
     */
    uint8_t* writable_data();

    /**
     * @brief Get mapped file size
     * @return File size in bytes
     */
    size_t size() const;

    /**
     * @brief Flush changes to disk
     * @return true if successful
     */
    bool flush();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    // Platform-specific implementation
    bool open_windows(const std::string& filename, bool read_only);
    bool open_unix(const std::string& filename, bool read_only);
    void close_windows();
    void close_unix();
};

/**
 * @brief Buffered file reader for efficient sequential access
 */
class BufferedFileReader {
public:
    /**
     * @brief Buffer size enum
     */
    enum class BufferSize {
        SMALL = 4096,      // 4KB
        MEDIUM = 65536,   // 64KB
        LARGE = 1048576,  // 1MB
        HUGE = 8388608    // 8MB
    };

    BufferedFileReader();
    explicit BufferedFileReader(BufferSize buffer_size);
    ~BufferedFileReader();

    /**
     * @brief Open file for reading
     * @param filename File path
     * @param reporter Progress reporter (optional)
     * @return true if successful
     */
    bool open(const std::string& filename, ProgressReporter* reporter = nullptr);

    /**
     * @brief Close file
     */
    void close();

    /**
     * @brief Check if file is open
     * @return true if open
     */
    bool is_open() const;

    /**
     * @brief Read data from file
     * @param buffer Destination buffer
     * @param size Number of bytes to read
     * @return Number of bytes actually read
     */
    size_t read(void* buffer, size_t size);

    /**
     * @brief Read line from file
     * @return Line as string, empty if EOF
     */
    std::string read_line();

    /**
     * @brief Check if end of file reached
     * @return true if EOF
     */
    bool eof() const;

    /**
     * @brief Get current file position
     * @return File position in bytes
     */
    size_t tell() const;

    /**
     * @brief Seek to position
     * @param position Position to seek to
     * @return true if successful
     */
    bool seek(size_t position);

    /**
     * @brief Get file size
     * @return File size in bytes
     */
    size_t size() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    BufferSize buffer_size_;
    std::vector<uint8_t> buffer_;
    size_t buffer_pos_;
    size_t buffer_size_;
};

/**
 * @brief Buffered file writer for efficient sequential access
 */
class BufferedFileWriter {
public:
    /**
     * @brief Buffer size enum
     */
    enum class BufferSize {
        SMALL = 4096,      // 4KB
        MEDIUM = 65536,   // 64KB
        LARGE = 1048576,  // 1MB
        HUGE = 8388608    // 8MB
    };

    BufferedFileWriter();
    explicit BufferedFileWriter(BufferSize buffer_size);
    ~BufferedFileWriter();

    /**
     * @brief Open file for writing
     * @param filename File path
     * @param append True to append, false to overwrite
     * @param reporter Progress reporter (optional)
     * @return true if successful
     */
    bool open(const std::string& filename, bool append = false,
              ProgressReporter* reporter = nullptr);

    /**
     * @brief Close file and flush buffer
     */
    void close();

    /**
     * @brief Check if file is open
     * @return true if open
     */
    bool is_open() const;

    /**
     * @brief Write data to file
     * @param buffer Source buffer
     * @param size Number of bytes to write
     * @return Number of bytes actually written
     */
    size_t write(const void* buffer, size_t size);

    /**
     * @brief Write string to file
     * @param str String to write
     * @return Number of bytes written
     */
    size_t write_string(const std::string& str);

    /**
     * @brief Write line to file
     * @param line Line to write
     * @return Number of bytes written
     */
    size_t write_line(const std::string& line);

    /**
     * @brief Flush buffer to file
     * @return true if successful
     */
    bool flush();

    /**
     * @brief Get current file position
     * @return File position in bytes
     */
    size_t tell() const;

    /**
     * @brief Get bytes written
     * @return Bytes written so far
     */
    size_t bytes_written() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    BufferSize buffer_size_;
    std::vector<uint8_t> buffer_;
    size_t buffer_pos_;
    size_t total_written_;
};

/**
 * @brief File format detection utilities
 */
namespace file_format {
    /**
     * @brief Known file formats
     */
    enum class Format {
        UNKNOWN,
        STL_BINARY,
        STL_ASCII,
        OBJ,
        PLY,
        GCODE,
        THREE_MF,
        STEP
    };

    /**
     * @brief Detect file format from filename
     * @param filename File path
     * @return Detected format
     */
    Format detect_from_filename(const std::string& filename);

    /**
     * @brief Detect file format from content
     * @param data File content as bytes
     * @param size Size of content
     * @return Detected format
     */
    Format detect_from_content(const uint8_t* data, size_t size);

    /**
     * @brief Detect file format from file
     * @param filename File path
     * @return Detected format
     */
    Format detect_from_file(const std::string& filename);

    /**
     * @brief Get format name as string
     * @param format File format
     * @return Format name
     */
    std::string get_format_name(Format format);

    /**
     * @brief Check if format supports binary representation
     * @param format File format
     * @return true if binary format
     */
    bool is_binary_format(Format format);

    /**
     * @brief Check if format supports ASCII representation
     * @param format File format
     * @return true if ASCII format
     */
    bool is_ascii_format(Format format);
}

/**
 * @brief File I/O operation utilities
 */
namespace file_ops {
    /**
     * @brief Batch file operation result
     */
    struct BatchResult {
        size_t total_files = 0;
        size_t successful_files = 0;
        size_t failed_files = 0;
        double total_time = 0.0;
        std::vector<std::string> failed_filenames;
        std::vector<std::string> errors;
    };

    /**
     * @brief Process multiple files with progress reporting
     * @param filenames List of filenames
     * @param operation Operation to perform on each file
     * @param reporter Progress reporter (optional)
     * @return Batch operation result
     */
    BatchResult process_batch(const std::vector<std::string>& filenames,
                             std::function<bool(const std::string&)> operation,
                             ProgressReporter* reporter = nullptr);

    /**
     * @brief Find files matching pattern
     * @param directory Directory to search
     * @param pattern File pattern (e.g., "*.stl")
     * @param recursive Search recursively
     * @return List of matching files
     */
    std::vector<std::string> find_files(const std::string& directory,
                                       const std::string& pattern,
                                       bool recursive = false);

    /**
     * @brief Calculate total size of files
     * @param filenames List of filenames
     * @return Total size in bytes
     */
    uint64_t calculate_total_size(const std::vector<std::string>& filenames);

    /**
     * @brief Check available space for files
     * @param filenames List of filenames to write
     * @param directory Target directory
     * @return true if sufficient space available
     */
    bool check_available_space(const std::vector<std::string>& filenames,
                              const std::string& directory);
}

} // namespace utils
} // namespace turbo_snail