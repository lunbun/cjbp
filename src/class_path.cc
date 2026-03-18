#include "cjbp/class_path.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "zip/zip.h"

namespace cjbp {

namespace {

Result ReadEntireFile(std::istream &file, std::vector<u1> &out) {
    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    out.resize(size);
    file.read(reinterpret_cast<char *>(out.data()), size);
    if (file.bad())
        return Result::kErrFilesystem;

    return Result::kOk;
}

}  // namespace

Result CompositeClassPath::LookupClass(std::string_view name, bool &out_found, std::vector<u1> &out) {
    out_found = false;
    for (auto &classPath : this->class_paths_) {
        CJBP_RET_IF_ERR(classPath->LookupClass(name, out_found, out));
        if (out_found)
            return Result::kOk;
    }
    return Result::kOk;
}



FileClassPath::FileClassPath(std::string name, std::string path) : name_(std::move(name)), path_(std::move(path)) {
    this->is_valid_ = std::filesystem::exists(path_) && std::filesystem::is_regular_file(path_);
}

Result FileClassPath::LookupClass(std::string_view name, bool &out_found, std::vector<u1> &out) {
    if (!this->is_valid_ || this->name_ != name) {
        out_found = false;
        return Result::kOk;
    }

    std::ifstream file(this->path_, std::ios::binary);
    CJBP_RET_IF_ERR(ReadEntireFile(file, out));
    out_found = true;
    return Result::kOk;
}



DirectoryClassPath::DirectoryClassPath(std::string path) : path_(std::move(path)) {
    if (!this->path_.empty() && this->path_.back() != '/')
        this->path_ += '/';
}

Result DirectoryClassPath::LookupClass(std::string_view name, bool &out_found, std::vector<u1> &out) {
    std::string path(name);
    std::replace(path.begin(), path.end(), '.', '/');
    path = this->path_ + path + ".class";
    if (!std::filesystem::exists(path) || !std::filesystem::is_regular_file(path)) {
        out_found = false;
        return Result::kOk;
    }

    std::ifstream file(path, std::ios::binary);
    CJBP_RET_IF_ERR(ReadEntireFile(file, out));
    out_found = true;
    return Result::kOk;
}



class ZipEntryStreamBuf : public std::streambuf {
public:
    ZipEntryStreamBuf(void *buf, size_t size);
    ~ZipEntryStreamBuf() noexcept override;

private:
    void *buf_;
    size_t size_;
};

class ZipEntryIStream : public std::istream {
public:
    explicit ZipEntryIStream(std::unique_ptr<ZipEntryStreamBuf> buf);
    ~ZipEntryIStream() noexcept override = default;

private:
    std::unique_ptr<ZipEntryStreamBuf> buf_;
};

ZipEntryStreamBuf::ZipEntryStreamBuf(void *buf, size_t size) : buf_(buf), size_(size) {
    this->setg(static_cast<char *>(this->buf_), static_cast<char *>(this->buf_), static_cast<char *>(this->buf_) + this->size_);
}

ZipEntryStreamBuf::~ZipEntryStreamBuf() noexcept {
    if (this->buf_ != nullptr) {
        free(this->buf_);
        this->buf_ = nullptr;
    }
}

ZipEntryIStream::ZipEntryIStream(std::unique_ptr<ZipEntryStreamBuf> buf) : std::istream(buf.get()), buf_(std::move(buf)) { }

JarClassPath::JarClassPath(std::string path) : zip_(nullptr), zip_path_(std::move(path)), needs_init_zip_(true) { }

JarClassPath::~JarClassPath() {
    if (zip_)
        zip_close(zip_);
}

Result JarClassPath::LookupClass(std::string_view name, bool &out_found, std::vector<u1> &out) {
    out_found = false;

    if (needs_init_zip_) {
        needs_init_zip_ = false;
        zip_ = zip_open(zip_path_.c_str(), 0, 'r');
    }

    if (!zip_)
        return Result::kErrFilesystem;

    std::string path(name);
    std::replace(path.begin(), path.end(), '.', '/');
    path += ".class";
    if (zip_entry_open(this->zip_, path.c_str()) < 0)
        return Result::kOk;

    size_t size = zip_entry_size(this->zip_);
    out.resize(size);

    ssize_t n_read = zip_entry_noallocread(this->zip_, out.data(), size);
    zip_entry_close(this->zip_);

    if (n_read < 0 || static_cast<size_t>(n_read) != size)
        return Result::kErrFilesystem;

    out_found = true;
    return Result::kOk;
}

}  // namespace cjbp
