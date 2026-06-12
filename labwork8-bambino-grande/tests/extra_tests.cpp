#include <processing.h>
#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

TEST(OutAdapterTest, FormatsOutputProperly) {
    std::vector<std::string> input = {"alpha", "beta", "gamma"};
    std::stringstream ss;
    AsDataFlow(input) | Out(ss, ",");
    EXPECT_EQ(ss.str(), "alpha,beta,gamma,");
}

TEST(DirAdapterTest, NonRecursiveListing) {
    fs::path tempDir = fs::temp_directory_path() / "test_dir_non_recursive";
    fs::create_directory(tempDir);

    fs::path file1 = tempDir / "file1.txt";
    fs::path file2 = tempDir / "file2.txt";
    {
        std::ofstream ofs(file1);
        ofs << "Hello";
    }
    {
        std::ofstream ofs(file2);
        ofs << "World";
    }

    auto files = AsDataFlow(Dir(tempDir, false)) | AsVector();
    std::vector<std::string> filenames;
    for (const auto& p : files) {
        filenames.push_back(p.filename().string());
    }
    EXPECT_THAT(filenames, ::testing::UnorderedElementsAre("file1.txt", "file2.txt"));

    fs::remove(file1);
    fs::remove(file2);
    fs::remove(tempDir);
}

TEST(DirAdapterTest, RecursiveListing) {
    fs::path tempDir = fs::temp_directory_path() / "test_dir_recursive";
    fs::create_directory(tempDir);
    fs::path subDir = tempDir / "subdir";
    fs::create_directory(subDir);

    fs::path file1 = tempDir / "file1.txt";
    fs::path file2 = subDir / "file2.txt";
    {
        std::ofstream ofs(file1);
        ofs << "Root";
    }
    {
        std::ofstream ofs(file2);
        ofs << "Subdir";
    }

    auto files = AsDataFlow(Dir(tempDir, true)) | AsVector();
    std::vector<std::string> filenames;
    for (const auto& p : files) {
        filenames.push_back(p.filename().string());
    }
    EXPECT_THAT(filenames, ::testing::UnorderedElementsAre("file1.txt", "file2.txt"));

    fs::remove(file1);
    fs::remove(file2);
    fs::remove(subDir);
    fs::remove(tempDir);
}

TEST(OpenFilesAdapterTest, ReadsFileContent) {
    fs::path tempDir = fs::temp_directory_path() / "test_openfiles";
    fs::create_directory(tempDir);
    fs::path testFile = tempDir / "test.txt";
    {
        std::ofstream ofs(testFile);
        ofs << "TestContent";
    }

    auto filesFlow = AsDataFlow(std::vector<fs::path>{testFile}) | OpenFiles();
    std::stringstream ss;
    for (auto& f : filesFlow) {
        ss << f.rdbuf();
    }
    EXPECT_EQ(ss.str(), "TestContent");

    fs::remove(testFile);
    fs::remove(tempDir);
}
