#define DOCTEST_CONFIG_IMPLEMENT
#include <doctest.h>

#include "TestApp.h"

#include <cstdlib>

using namespace kerf::test;

namespace {

// tells TestApp whether the running test has failed
struct FailureListener : doctest::IReporter {
    explicit FailureListener(const doctest::ContextOptions& options)
    {
        (void) options;
    }

    void test_case_start(const doctest::TestCaseData& test) override
    {
        testRun().testCase = test.m_name;
        ++testRun().testCases;
        testRun().failed = false;
    }

    void log_assert(const doctest::AssertData& assert) override
    {
        const bool warning = assert.m_at & doctest::assertType::is_warn;
        testRun().failed = testRun().failed || (assert.m_failed && !warning);
    }

    void log_message(const doctest::MessageData& message) override
    {
        testRun().failed = testRun().failed || message.m_severity != doctest::assertType::is_warn;
    }

    void report_query(const doctest::QueryData& data) override { (void) data; }
    void test_run_start() override {}
    void test_run_end(const doctest::TestRunStats& stats) override { (void) stats; }
    void test_case_reenter(const doctest::TestCaseData& test) override { (void) test; }
    void test_case_end(const doctest::CurrentTestCaseStats& stats) override { (void) stats; }
    void test_case_exception(const doctest::TestCaseException& error) override { (void) error; }
    void subcase_start(const doctest::SubcaseSignature& subcase) override { (void) subcase; }
    void subcase_end() override {}
    void test_case_skipped(const doctest::TestCaseData& test) override { (void) test; }
};

} // namespace

REGISTER_LISTENER("failures", 1, FailureListener);

int main(int argc, char** argv)
{
    const std::string program = std::filesystem::path(argv[0]).stem().string();
    testRun().outputFolder = std::filesystem::path(KERF_TEST_OUTPUT_FOLDER) / program;
    testRun().goldenFolder = std::filesystem::path(KERF_GOLDEN_FOLDER) / program;

    // images from an earlier run would be misleading
    std::filesystem::remove_all(testRun().outputFolder);

    doctest::Context context;
    if (const char* filter = std::getenv("KERF_TEST_CASE"))
    {
        context.setOption("test-case", filter);
    }
    context.applyCommandLine(argc, argv);

    const int result = context.run();

    // close the window while OpenGL is still around
    testRun().engine.reset();

    // a filter that matches nothing is not a pass, 77 is shown as skipped
    return result == 0 && testRun().testCases == 0 ? 77 : result;
}
