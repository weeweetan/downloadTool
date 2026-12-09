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

static void test_worker_error()
{
    const std::string source_directory = temporary_directory("download-error-source");
    const std::string source = source_directory + "/missing.bin";
    const std::string url = "file://" + source;
    FILE *file = std::tmpfile();
    CHECK(file != nullptr);
    ThreadData data = {curl_easy_init(), file, 0, 3, CURLE_FAILED_INIT};
    CHECK(data.curlHandle != nullptr);
    CHECK(curl_easy_setopt(data.curlHandle, CURLOPT_URL, url.c_str()) == CURLE_OK);
    CHECK(curl_easy_setopt(data.curlHandle, CURLOPT_WRITEFUNCTION, Download::writeData) == CURLE_OK);
    CHECK(curl_easy_setopt(data.curlHandle, CURLOPT_WRITEDATA, &data) == CURLE_OK);
    Download::executeThread(&data);
    CHECK(data.transferResult != CURLE_OK);
    CHECK(data.curlHandle == nullptr);
    CHECK(std::fclose(file) == 0);
    CHECK(rmdir(source_directory.c_str()) == 0);
}

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    if (std::string(argv[1]) == "non-divisible") test_non_divisible_ranges();
    else if (std::string(argv[1]) == "zero-workers") test_zero_workers();
    else if (std::string(argv[1]) == "worker-error") test_worker_error();
    else CHECK(false);
    return EXIT_SUCCESS;
}
