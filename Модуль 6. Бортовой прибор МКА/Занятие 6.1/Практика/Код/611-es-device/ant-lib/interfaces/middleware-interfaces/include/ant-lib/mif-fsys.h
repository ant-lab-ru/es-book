#pragma once
#include <cstdint>

typedef enum : uint8_t
{
    FSYS_MODE_R  = 0, // Read only
    FSYS_MODE_W  = 1, // Write only, data erased after open
    FSYS_MODE_A  = 2, // Write only, data added to thr end of file
    FSYS_MODE_RW = 3, // Read and write, data erased after open
    FSYS_MODE_RA = 4, // Read and write, data added to thr end of file
} fsys_mode_t;

constexpr int OPEN_FLAG_SAFE_MODE    = 0; // Default open operation. Caclulate CRC, check metadata
constexpr int OPEN_FLAG_UNSAFE_MODE  = (1 << 0); // Only essential checks. File will we opened if possible
constexpr int OPEN_FLAG_NO_CRC_CHECK = (1 << 1); // CRC will not be calulated while open. Possible only in UNSAFE_MODE
constexpr int OPEN_FLAG_SIZE_EQ_CAP  = (1 << 2);

class IFsys
{
public:
    virtual int open(const char* filename, fsys_mode_t mode, int flags) = 0;
    virtual int close(int file_id)                                      = 0;

    virtual int seek(int file_id, uint32_t offset)                  = 0;
    virtual int read(int file_id, void* buffer, uint32_t length)    = 0;
    virtual int write(int file_id, const void* data, uint32_t size) = 0;

    virtual int get_crc(const char* filename, uint32_t* crc)        = 0;
    virtual int get_size(const char* filename, uint32_t* file_size) = 0;

    virtual int add_vfile(const char* filename, void* addr, uint32_t size) = 0;
    virtual int del_vfile(const char* filename)                            = 0;

    virtual int unprotect(const char *filename) = 0;
    virtual int protect(const char *filename) = 0;
};
