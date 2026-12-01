#include "HttpDownload.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <unistd.h>

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #expression); \
    std::exit(EXIT_FAILURE); \
} } while (false)

static std::string temporary_directory(const char *prefix)
{
    char pattern[64];
    CHECK(std::snprintf(pattern, sizeof pattern, "/tmp/%s-XXXXXX", prefix) > 0);
    CHECK(mkdtemp(pattern) != nullptr);
    return pattern;
}

static void remove_directory(const std::string &directory, const std::string &file)
{
    CHECK(std::remove(file.c_str()) == 0);
    CHECK(rmdir(directory.c_str()) == 0);
}

static void test_non_divisible_ranges()
{
    const std::string source_directory = temporary_directory("download-source");
    const std::string output_directory = temporary_directory("download-output");
    const std::string source = source_directory + "/payload.bin";
    const std::string output = output_directory + "/payload.bin";
    {
        std::ofstream file(source, std::ios::binary);
        CHECK(file.good());
        file << "0123456789";
    }
    {
        HttpDownload download("file://" + source, output_directory + "/", 3);
        CHECK(download.multiThreadDownload());
    }
    std::ifstream file(output, std::ios::binary);
    CHECK(file.good());
    const std::string contents((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    CHECK(contents == "0123456789");
    remove_directory(source_directory, source);
    remove_directory(output_directory, output);
}

static void test_zero_workers()
{
    const std::string source_directory = temporary_directory("download-zero-source");
    const std::string output_directory = temporary_directory("download-zero-output");
    const std::string source = source_directory + "/payload.bin";
    const std::string output = output_directory + "/payload.bin";
    {
        std::ofstream file(source, std::ios::binary);
        CHECK(file.good());
        file << "payload";
    }
    {
        HttpDownload download("file://" + source, output_directory + "/", 0);
        CHECK(!download.multiThreadDownload());
    }
    remove_directory(source_directory, source);
    remove_directory(output_directory, output);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (std::string(argv[1]) == "non-divisible") test_non_divisible_ranges();
    else if (std::string(argv[1]) == "zero-workers") test_zero_workers();
    else CHECK(false);
    return EXIT_SUCCESS;
}
